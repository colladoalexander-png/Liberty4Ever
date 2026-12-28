/**
 * @file        audio/handoff_trace016.cpp
 * @brief       Liberty4Ever: the 0.9 audio handoff trace, off on ReXGlue 0.16
 *
 * On 0.9 the audio system could record a timed trace of how audio passed
 * between the game, the XMA decoder and the output (a diagnostic, off unless
 * asked for). 0.16's audio system has no such recorder, so the trace stays
 * off: Enabled() is false and the game hooks' calls do nothing.
 */
#include <rex09/audio/handoff_trace.h>

namespace rex09::audio::handoff {

std::atomic<bool> enabled{false};

Signal Inspect(const float* const* planar, const float* interleaved, uint32_t frames,
               uint32_t channels) noexcept {
  (void)planar;
  (void)interleaved;
  (void)frames;
  (void)channels;
  return {};
}

uint64_t Record(const char* point, uint64_t id, std::initializer_list<uint64_t> values,
                const char* text, const Signal* signal) noexcept {
  (void)point;
  (void)id;
  (void)values;
  (void)text;
  (void)signal;
  return 0;
}

void Initialize() {}
void Shutdown() {}

void Loading(uint32_t pc, uint32_t lr, bool active, uint32_t state, uint64_t flags) noexcept {
  (void)pc;
  (void)lr;
  (void)active;
  (void)state;
  (void)flags;
}

}  // namespace rex09::audio::handoff
