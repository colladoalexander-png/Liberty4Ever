// sub_8296E480(owner r3, out r4) copies the world matrix of the object at
// owner+56 into out, following object->[4]->[12] to a type check and a
// skeleton query; with no object it writes an identity matrix instead. The
// title frees such objects on another thread while this one still holds the
// owner, a race the console's timing hid: the faster renderer exposes it as
// a crash on an unmapped page inside this function. When the object's
// pointer chain no longer leads to mapped memory, take the title's own
// no-object path rather than fault.
//
// Liberty4Ever on ReXGlue 0.16: ported from gta4-recomp/src/android/
// android_stale_object_guard.cpp. The readable test asks the 0.16 address
// space of the calling guest thread (TryTranslateVirtual with the read bit)
// instead of the 0.9 heaps; the 0.9 per-thread page cache keyed on the heap's
// access epoch is not kept, 0.16 has no such epoch.
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

#include <rex/kernel/heap.h>
#include <rex/kernel/thread_state.h>

#include "gta4_init.h"
#include "gta4_settings016.h"

namespace {

std::atomic<uint64_t> g_stale_objects{0};

// The same logcat line as on 0.9 (tag LibertyRecomp, warn).
__attribute__((format(printf, 1, 2))) void LogWarn(const char* format, ...) {
  va_list args;
  va_start(args, format);
#if defined(__ANDROID__)
  __android_log_vprint(ANDROID_LOG_WARN, "LibertyRecomp", format, args);
#else
  std::vfprintf(stderr, format, args);
  std::fputc('\n', stderr);
#endif
  va_end(args);
}

bool PageReadable(uint32_t address) {
  rex::kernel::ThreadState* thread = rex::kernel::ThreadState::Get();
  const rex::kernel::GuestAddressSpace* space = thread ? thread->GetAddressSpace() : nullptr;
  return space && space->TryTranslateVirtual<const uint8_t*>(address) != nullptr;
}

bool Readable(uint32_t address, uint32_t bytes) {
  if (!address || !bytes || uint64_t(address) + bytes > uint64_t(UINT32_MAX) + 1) return false;
  const uint32_t end = uint32_t(uint64_t(address) + bytes - 1);
  if (!PageReadable(address)) return false;
  return (end >> 12) == (address >> 12) || PageReadable(end);
}

}  // namespace

// Both copy routines share one layout: owner+object_offset -> object (matrix
// at +16, link at +4), link+12 -> typed object (type byte at +4), owner+
// table_offset read for the skeleton query. Returns false (after writing the
// title's no-object identity) when that chain no longer leads to mapped
// memory; true when the original should run.
static bool GuardedMatrixCopy(PPCContext& ctx, uint8_t* base, uint32_t object_offset,
                       uint32_t table_offset, const char* name) {
  if (!liberty::Gta4Settings::Get().stale_object_guard.Get()) return true;
  const uint32_t owner = ctx.r3.u32;
  const uint32_t out = ctx.r4.u32;
  bool valid = Readable(owner + object_offset, 4) && Readable(owner + table_offset, 4) &&
               Readable(out, 64);
  const uint32_t object = valid ? REX_LOAD_U32(owner + object_offset) : 0;
  if (valid && object) {
    valid = Readable(object, 80);
    const uint32_t link = valid ? REX_LOAD_U32(object + 4) : 0;
    valid = valid && Readable(link + 12, 4);
    const uint32_t typed = valid ? REX_LOAD_U32(link + 12) : 0;
    valid = valid && Readable(typed + 4, 1);
  }
  if (valid) return true;
  const uint64_t count = g_stale_objects.fetch_add(1, std::memory_order_relaxed) + 1;
  if (count <= 8 || !(count % 1024)) {
    LogWarn("stale-object-guard: #%llu %s owner=%08X object=%08X out=%08X",
                        static_cast<unsigned long long>(count), name, owner, object, out);
  }
  if (Readable(out, 64)) {
    // The title's no-object path: identity rotation, zero translation, with
    // its 1.0/0.0 constants read from the same addresses (lis -32256).
    const uint32_t one = REX_LOAD_U32(0x82000000u + 3400);
    const uint32_t zero = REX_LOAD_U32(0x82000000u + 2612);
    const uint32_t layout[9][2] = {{0, one},  {4, zero},  {8, zero},  {16, zero}, {20, one},
                                   {24, zero}, {32, zero}, {36, zero}, {40, one}};
    for (const auto& [offset, bits] : layout) REX_STORE_U32(out + offset, bits);
    for (uint32_t offset = 48; offset < 64; offset += 4) REX_STORE_U32(out + offset, 0);
  }
  return false;
}

// sub_8297CE78 walks an object's child table (object+48+648+i*4) and reads the
// child's words at +100 and +108 straight away: the same freed-object race, a
// crash with the game standing still (2026-10-09). The edit that
// tools/apply_generated_patches.py makes in the generated code asks here and,
// for a child that no longer leads to mapped memory, takes the title's
// empty-table path.
extern "C" bool GTA4_StaleChildGuard(uint32_t child) {
  if (!liberty::Gta4Settings::Get().stale_object_guard.Get() || Readable(child + 100, 12)) return true;
  const uint64_t count = g_stale_objects.fetch_add(1, std::memory_order_relaxed) + 1;
  if (count <= 8 || !(count % 1024)) {
    LogWarn("stale-object-guard: #%llu sub_8297CE78 child=%08X",
                        static_cast<unsigned long long>(count), child);
  }
  return false;
}

extern "C" void sub_8296E480(PPCContext& ctx, uint8_t* base) {
  if (GuardedMatrixCopy(ctx, base, 56, 112, "sub_8296E480")) __imp__sub_8296E480(ctx, base);
}

// Same routine for the object at owner+52 (table at owner+104).
extern "C" void sub_8296E310(PPCContext& ctx, uint8_t* base) {
  if (GuardedMatrixCopy(ctx, base, 52, 104, "sub_8296E310")) __imp__sub_8296E310(ctx, base);
}

// sub_82477EF0 walks the title's global entity list every frame and calls
// sub_82477E30 for each entity's children (entity+652+i*4), the table
// sub_8297CE78 reads. A collision left small integers in it (child=00000B32,
// then 00000002, 2026-10-10): sub_8297CE78's guard took its empty path, and
// sub_82477E30 then faulted reading the child's +52. A child that does not
// lead to mapped memory is skipped; the next frame walks the table again.
extern "C" void sub_82477E30(PPCContext& ctx, uint8_t* base) {
  const uint32_t child = ctx.r3.u32;
  if (!liberty::Gta4Settings::Get().stale_object_guard.Get() || Readable(child + 52, 8)) {
    __imp__sub_82477E30(ctx, base);
    return;
  }
  const uint64_t count = g_stale_objects.fetch_add(1, std::memory_order_relaxed) + 1;
  if (count <= 8 || !(count % 1024)) {
    LogWarn("stale-object-guard: #%llu sub_82477E30 child=%08X",
                        static_cast<unsigned long long>(count), child);
  }
}
