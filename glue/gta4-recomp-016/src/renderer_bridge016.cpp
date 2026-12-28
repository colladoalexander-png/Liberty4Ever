/**
 * @file        renderer_bridge016.cpp
 * @brief       Liberty4Ever: the game's calls into the gta4-native renderer on ReXGlue 0.16
 */
#include "renderer_bridge016.h"

#include <dlfcn.h>

#include <atomic>
#include <mutex>

#include <rex/logging/log_category.h>
#include <rex/memory/mapped_ptr.h>

namespace liberty::renderer {
namespace {

using TranslateFn = uint8_t* (*)(uint32_t);
using AbiFn = uint32_t (*)(uint32_t);
using SubmitFn = bool (*)(uint32_t, uint32_t, const void*, size_t);
using ExecuteFn = bool (*)(uint32_t, uint32_t, const void*, size_t, void*, size_t);
using StorageFn = void (*)(const char*, uint32_t, bool);
using SetTranslationFn = void (*)(TranslateFn, TranslateFn);
using OutputTransformFn = bool (*)(void*, size_t);
using CreateTextureFn = void* (*)(uint32_t, uint32_t, const uint8_t*);
using DestroyTextureFn = void (*)(void*);

constexpr const char* kModule = "librexgpu-xenos-gta4-native.so";

struct Entries {
  AbiFn abi = nullptr;
  SubmitFn submit = nullptr;
  ExecuteFn execute = nullptr;
  StorageFn storage = nullptr;
  SetTranslationFn set_translation = nullptr;
  OutputTransformFn output_transform = nullptr;
  CreateTextureFn create_texture = nullptr;
  DestroyTextureFn destroy_texture = nullptr;
};

std::mutex g_mutex;
std::atomic<const Entries*> g_entries{nullptr};

// Looks the entry points up once the module is loaded (the graphics module
// loads it when the app starts its drivers); never loads it itself.
const Entries* Resolve() {
  if (const Entries* entries = g_entries.load(std::memory_order_acquire)) {
    return entries;
  }
  std::lock_guard lock(g_mutex);
  if (const Entries* entries = g_entries.load(std::memory_order_relaxed)) {
    return entries;
  }
  void* module = dlopen(kModule, RTLD_NOW | RTLD_NOLOAD);
  if (!module) {
    return nullptr;
  }
  static Entries entries;
  entries.abi = reinterpret_cast<AbiFn>(dlsym(module, "liberty_gta4_native_title_command_abi"));
  entries.submit =
      reinterpret_cast<SubmitFn>(dlsym(module, "liberty_gta4_native_submit_title_command"));
  entries.execute =
      reinterpret_cast<ExecuteFn>(dlsym(module, "liberty_gta4_native_execute_title_command"));
  entries.storage =
      reinterpret_cast<StorageFn>(dlsym(module, "liberty_gta4_native_initialize_shader_storage"));
  entries.set_translation = reinterpret_cast<SetTranslationFn>(
      dlsym(module, "liberty_gta4_native_set_guest_translation"));
  entries.output_transform = reinterpret_cast<OutputTransformFn>(
      dlsym(module, "liberty_gta4_native_guest_output_transform"));
  entries.create_texture = reinterpret_cast<CreateTextureFn>(
      dlsym(module, "liberty_gta4_native_create_overlay_texture"));
  entries.destroy_texture = reinterpret_cast<DestroyTextureFn>(
      dlsym(module, "liberty_gta4_native_destroy_overlay_texture"));
  // The module stays loaded for the life of the app; this reference keeps it so.
  if (!entries.abi || !entries.submit || !entries.execute || !entries.storage ||
      !entries.set_translation || !entries.output_transform || !entries.create_texture ||
      !entries.destroy_texture) {
    REXLOG_ERROR("renderer bridge: {} lacks an entry point", kModule);
    return nullptr;
  }
  g_entries.store(&entries, std::memory_order_release);
  return &entries;
}

uint8_t* g_virtual_membase = nullptr;

uint8_t* TranslateVirtual(uint32_t address) {
  return rex::memory::GuestPtr<uint8_t*>(g_virtual_membase, address);
}

// The 0xA0000000 view maps physical memory 1:1 (64 KB pages, no host offset).
uint8_t* TranslatePhysical(uint32_t address) {
  return rex::memory::GuestPtr<uint8_t*>(g_virtual_membase, 0xA0000000u | (address & 0x1FFFFFFFu));
}

}  // namespace

uint32_t GetTitleCommandAbi(uint32_t title_id) {
  const Entries* entries = Resolve();
  return entries ? entries->abi(title_id) : 0;
}

bool SubmitTitleCommand(uint32_t title_id, uint32_t abi_version, const void* command,
                        size_t command_size) {
  const Entries* entries = Resolve();
  return entries && entries->submit(title_id, abi_version, command, command_size);
}

bool ExecuteTitleCommand(uint32_t title_id, uint32_t abi_version, const void* command,
                         size_t command_size, void* result, size_t result_size) {
  const Entries* entries = Resolve();
  return entries &&
         entries->execute(title_id, abi_version, command, command_size, result, result_size);
}

void InitializeShaderStorage(const std::filesystem::path& cache_root, uint32_t title_id,
                             bool blocking) {
  if (const Entries* entries = Resolve()) {
    entries->storage(cache_root.string().c_str(), title_id, blocking);
  }
}

bool AttachGuestMemory(uint8_t* virtual_membase) {
  const Entries* entries = Resolve();
  if (!entries) {
    REXLOG_ERROR("renderer bridge: {} is not loaded, the renderer cannot read guest memory",
                 kModule);
    return false;
  }
  g_virtual_membase = virtual_membase;
  entries->set_translation(&TranslateVirtual, &TranslatePhysical);
  return true;
}



bool GetGuestOutputTransform(rex09::ui::GuestOutputTransform& out) {
  const Entries* entries = Resolve();
  return entries && entries->output_transform(&out, sizeof(out));
}

std::unique_ptr<OverlayTexture> OverlayTexture::Create(uint32_t width, uint32_t height,
                                                       const uint8_t* rgba) {
  const Entries* entries = Resolve();
  void* handle = entries ? entries->create_texture(width, height, rgba) : nullptr;
  if (!handle) {
    return nullptr;
  }
  return std::unique_ptr<OverlayTexture>(new OverlayTexture(handle, width, height));
}

OverlayTexture::~OverlayTexture() {
  if (const Entries* entries = Resolve()) {
    entries->destroy_texture(handle_);
  }
}

}  // namespace liberty::renderer
