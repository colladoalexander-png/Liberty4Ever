#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <optional>
namespace gta4::android_power {
struct ThermalPressure { bool hot=false,cool=false; };
// The phone's own GPU clock limit. Samsung's governor caps an Adreno GPU at its
// lowest levels within two minutes, at GPU temperatures near 57 C and while
// Android's thermal status still reads none or light (December 28 reports, S24
// Ultra), so status and headroom report the throttling late. A ceiling below
// `ratio` of the highest one seen this run, for two samples in a row, counts
// as hot; any ceiling back above it ends that. 0 or a missing reading never
// counts.
class GpuClockCap {
 public:
  bool Update(long max_hz, double ratio) {
    if (max_hz <= 0 || !(ratio > 0)) { below_ = 0; return false; }
    peak_ = std::max(peak_, max_hz);
    below_ = double(max_hz) < ratio * double(peak_) ? std::min(below_ + 1, 2) : 0;
    return below_ >= 2;
  }
  long peak() const { return peak_; }
 private:
  long peak_ = 0;
  int below_ = 0;
};
inline ThermalPressure ClassifyThermals(double headroom,int status,double gpu_c,
                                        double hot_c,double cool_c) noexcept {
  const bool prediction=std::isfinite(headroom)&&headroom>=0;
  const bool severity=status>=0;
  if(prediction||severity){
    // A severe current reading must not be overruled by a cooler prediction.
    return {(prediction&&headroom>=.95)||(severity&&status>=3),
            (!prediction||headroom<=.75)&&(!severity||status<=1)};
  }
  return std::isfinite(gpu_c)?ThermalPressure{gpu_c>=hot_c,gpu_c<=cool_c}:ThermalPressure{};
}
// Earlier than ClassifyThermals' "hot": lowering the frame cap is what keeps a
// phone from reaching throttling, so it acts at Android's moderate status or
// when throttling is forecast within 10 s, not once throttling has begun.
inline bool WarmForFrameCap(double headroom,int status) noexcept {
  return (std::isfinite(headroom)&&headroom>=.88)||status>=2;
}
inline std::atomic<bool> thermal_pressure{false};
inline int64_t FrameBudgetNanoseconds(uint32_t cap) { return 1'000'000'000ll / std::clamp(cap ? cap : 60u, 10u, 240u); }
inline int64_t HintTargetNanoseconds(uint32_t cap, double ms) {
  return std::isfinite(ms) && ms > 0 ? int64_t(std::clamp(ms,1.0,100.0)*1e6) : FrameBudgetNanoseconds(cap)*9/10;
}
class ThermalRecoveryHold {
  std::optional<uint64_t> cool_since_;
 public:
  bool Update(uint64_t now,bool hot,bool cool){if(hot||!cool){cool_since_.reset();return false;}if(!cool_since_)cool_since_=now;return now>=*cool_since_&&now-*cool_since_>=10000;}
};
class ThermalDrawDistance {
 public:
  bool lowered() const { return saved_.has_value(); }
  std::optional<double> saved() const { return saved_; }
  std::optional<double> Update(double current, bool enabled, bool hot, bool cool) {
    if (!std::isfinite(current) || current <= 0) return {};
    if (saved_ && std::abs(current-applied_) > 0.00001) { saved_.reset(); manual_override_ = true; }
    if (!enabled || cool) { manual_override_ = false; auto restore = saved_; saved_.reset(); return restore; }
    if (!saved_ && !manual_override_ && hot) {
      const double value = std::min(current, std::max(0.5,current*0.7));
      if (value < current) { saved_ = current; applied_ = value; return value; }
    }
    return {};
  }
 private:
  std::optional<double> saved_;
  double applied_ = 0;
  bool manual_override_ = false;
};
// Caps the frame rate while the device is warm and restores the player's cap
// once it has cooled. GTA IV falls to 30 FPS when a 60 FPS frame misses its
// budget, so a hot phone at a 60 cap burns full power for 30 FPS anyway.
class ThermalFrameCap {
 public:
  bool lowered() const { return saved_.has_value(); }
  std::optional<uint32_t> saved() const { return saved_; }
  std::optional<uint32_t> Update(uint32_t current, uint32_t warm_cap, bool enabled, bool warm, bool cool) {
    if (saved_ && current != applied_) { saved_.reset(); manual_override_ = true; }
    if (!enabled || warm_cap == 0 || cool) { manual_override_ = false; auto restore = saved_; saved_.reset(); return restore; }
    if (!saved_ && !manual_override_ && warm && (current == 0 || current > warm_cap)) {
      saved_ = current; applied_ = warm_cap; return warm_cap;
    }
    return {};
  }
 private:
  std::optional<uint32_t> saved_;
  uint32_t applied_ = 0;
  bool manual_override_ = false;
};
}
