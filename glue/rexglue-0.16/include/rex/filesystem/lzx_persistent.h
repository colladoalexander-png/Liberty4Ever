/**
 * @file        rex/filesystem/lzx_persistent.h
 * @brief       Liberty4Ever: streaming LZX decoder with Xbox XMem framing
 *
 * GTA IV decompresses its resources with its own streaming LZX decoder; the
 * port replaces it with this native one (gta4_lzx_hooks.cpp). Carried over
 * from the 0.9-based port (include/rex/system/lzx.h). It needs the reviewed
 * libmspack patch cmake/dependency-patches/libmspack-xmem-block-padding.patch.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace rex::lzx {

// libmspack's LZX state is deliberately hidden from SDK consumers. One
// instance represents one retail streaming decoder and retains its window,
// repeated offsets, and Huffman tables across DecodeFrame calls.
// This persistent API follows Xbox XMem framing, including unpadded odd raw
// blocks. The separate one-shot lzx_decompress API retains standard LZX padding.
enum class DecodeStatus : uint8_t {
  kSuccess,
  kInvalidArgument,
  kOutOfMemory,
  kDataError,
  kPoisoned,
};

struct DecodeFrameResult {
  DecodeStatus status = DecodeStatus::kInvalidArgument;
  size_t bytes_written = 0;
  size_t bytes_consumed = 0;

  explicit operator bool() const { return status == DecodeStatus::kSuccess; }
};

class PersistentDecoder {
 public:
  static std::unique_ptr<PersistentDecoder> Create(uint32_t window_size);

  ~PersistentDecoder();
  PersistentDecoder(PersistentDecoder&&) noexcept;
  PersistentDecoder& operator=(PersistentDecoder&&) noexcept;

  PersistentDecoder(const PersistentDecoder&) = delete;
  PersistentDecoder& operator=(const PersistentDecoder&) = delete;

  // input is the complete readable region for this frame. Callers wrapping
  // APIs with documented look-ahead bytes must include those actual bytes in
  // the span; the decoder never invents padding between frames.
  DecodeFrameResult DecodeFrame(std::span<const uint8_t> input,
                                std::span<uint8_t> output);
  bool Reset();
  bool poisoned() const;
  uint64_t total_output_bytes() const;
  uint32_t window_size() const;

 private:
  struct Impl;

  explicit PersistentDecoder(std::unique_ptr<Impl> impl);
  std::unique_ptr<Impl> impl_;
};

}  // namespace rex::lzx
