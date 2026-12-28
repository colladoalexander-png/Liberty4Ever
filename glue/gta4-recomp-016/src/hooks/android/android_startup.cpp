/**
 * @file        android_startup.cpp
 * @brief       Liberty4Ever: the 0.9 app's Android start-up services, on ReXGlue 0.16
 *
 * Moved from gta4-recomp/src/gta4_app.cpp (the REX_PLATFORM_ANDROID block
 * before GTA4App::OnPostSetup), renamed rex09 by the port tool's rules: GPU
 * turbo (kgsl power control), the thermal log, hot-thread pinning and the
 * live settings watcher (files/live_cvars.txt). Started from the app with
 * liberty::StartAndroidServices.
 */
#include <rex09/platform.h>  // REX_PLATFORM_ANDROID
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <cctype>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <sched.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <android/log.h>

#include <rex/kernel/xboxkrnl/yield_stats.h>
#include <rex09/cvar.h>
#include <rex09/logging.h>

#include "android/android_power_policy.h"

#if REX_PLATFORM_ANDROID
// Off by default: on the Adreno 650 handheld it made the pinned threads faster
// but not the frame rate (the GPU and the recorder bound it).
REXCVAR_DEFINE_BOOL(android_pin_hot_threads, false, "GTA IV/Performance",
                    "Keep the busiest threads (renderer stages, game logic) on the big CPU cores");

REXCVAR_DEFINE_BOOL(android_gpu_turbo, false, "GTA IV/Performance",
                    "Keep the Adreno GPU at its highest clock (kgsl power control off, as "
                    "libadrenotools' adrenotools_set_turbo does): more heat and battery use");

REXCVAR_DEFINE_BOOL(android_thermal_log, true, "GTA IV/Performance",
                    "Log the GPU thermal level, clocks and temperature and the CPU clock limits "
                    "every 5 seconds");

namespace {

// kgsl power control (KGSL_PROP_PWRCTRL through IOCTL_KGSL_SETPROPERTY): 0
// pins the GPU at its highest power level, 1 gives scaling back to the
// governor. The setting is device-wide and outlives the process, so the game
// applies its own value at start (turbo off included) and restores scaling
// when it shuts down normally. Without root it works on kgsl devices only.
void ApplyGpuTurbo(bool turbo) {
  struct KgslSetProperty {
    unsigned int type;
    void* value;
    size_t size;
  };
  constexpr unsigned int kKgslPropPowerControl = 0xE;
  uint32_t enable = turbo ? 0u : 1u;
  KgslSetProperty property{kKgslPropPowerControl, &enable, sizeof(enable)};
  const int fd = open("/dev/kgsl-3d0", O_RDWR | O_CLOEXEC);
  if (fd < 0) return;
  const int result = ioctl(fd, _IOW(0x09, 0x32, KgslSetProperty), &property);
  close(fd);
  REX09LOG_INFO("gpu-turbo: {} ({})",turbo?"on":"off",result==0?"applied":"refused");
}

// Handhelds throttle the GPU on junction temperature, and the frame rate then
// follows its clock ceiling, not the scene (seen in skate3-android). Logging
// the kgsl and cpufreq state shows whether a slower session is the device
// heating up rather than the game.
void StartThermalLog() {
  std::thread([] {
    bool turbo = REXCVAR_GET(android_gpu_turbo)&&!gta4::android_power::thermal_pressure.load(std::memory_order_relaxed);
    ApplyGpuTurbo(turbo);
    const auto read = [](const char* path) {
      std::ifstream file(path);
      std::string value;
      std::getline(file, value);
      return value.empty() ? std::string("?") : value;
    };
    for (;;) {
      std::this_thread::sleep_for(std::chrono::seconds(5));
      const bool requested=REXCVAR_GET(android_gpu_turbo)&&!gta4::android_power::thermal_pressure.load(std::memory_order_relaxed);
      if (requested != turbo) {
        turbo = requested;
        ApplyGpuTurbo(turbo);
      }
      if (!REXCVAR_GET(android_thermal_log)) continue;
      const std::string kgsl = "/sys/class/kgsl/kgsl-3d0/";
      std::string cpu_limits;
      for (int cpu : {0, 4, 7}) {
        cpu_limits += read(("/sys/devices/system/cpu/cpu" + std::to_string(cpu) +
                            "/cpufreq/scaling_max_freq").c_str());
        cpu_limits += cpu == 7 ? "" : "/";
      }
      // Guest threads spinning on yields (pinyon-shift found a title loop that
      // gave up after 1000 of them, which return at once on the host).
      const std::string yields = ::rex::kernel::xboxkrnl::TakeYieldCountSummary(4);
      __android_log_print(ANDROID_LOG_WARN, "LibertyRecomp",
                          "thermal: gpu-level=%s gpu-max=%s gpu-clk=%s gpu-busy=%s gpu-temp=%s "
                          "cpu-max-khz=%s yields/spins-5s=%s",
                          read((kgsl + "thermal_pwrlevel").c_str()).c_str(),
                          read((kgsl + "max_gpuclk").c_str()).c_str(),
                          read((kgsl + "gpuclk").c_str()).c_str(),
                          read((kgsl + "gpu_busy_percentage").c_str()).c_str(),
                          read((kgsl + "temp").c_str()).c_str(), cpu_limits.c_str(),
                          yields.empty() ? "none" : yields.c_str());
    }
  }).detach();
}

// The scheduler often places the renderer's pipeline stages and the game
// threads on the little cores for a while, and the slowest stage holds up the
// others. Once a second the busiest threads (at most one per big core) are
// limited to the big cores; the rest keep every core.
void StartHotThreadPinning() {
  std::thread([] {
    cpu_set_t all{},big{};
    if(sched_getaffinity(0,sizeof(all),&all)!=0)return;
    std::vector<std::pair<int,uint64_t>> capacities;
    for(int cpu=0;cpu<CPU_SETSIZE;++cpu) {
      if(!CPU_ISSET(cpu,&all))continue;
      uint64_t capacity=0;
      std::ifstream capacity_file("/sys/devices/system/cpu/cpu"+std::to_string(cpu)+"/cpu_capacity");capacity_file>>capacity;
      if(!capacity) {std::ifstream frequency_file("/sys/devices/system/cpu/cpu"+std::to_string(cpu)+"/cpufreq/cpuinfo_max_freq");frequency_file>>capacity;}
      if(capacity)capacities.emplace_back(cpu,capacity);
    }
    if(capacities.size()<3)return;
    const auto slowest=std::min_element(capacities.begin(),capacities.end(),[](auto a,auto b){return a.second<b.second;})->second;
    size_t big_count=0;
    for(const auto& [cpu,capacity]:capacities)if(capacity>slowest){CPU_SET(cpu,&big);++big_count;}
    if (!big_count) return;  // No big.LITTLE.

    // CPU ticks (100 Hz) per second a thread needs to be pinned, or to stay.
    constexpr uint64_t kPinTicks = 30, kKeepTicks = 20;
    std::unordered_map<pid_t, uint64_t> last_ticks;
    std::unordered_set<pid_t> pinned;
    const auto set_affinity = [](pid_t tid, const cpu_set_t& set) {
      sched_setaffinity(tid, sizeof(set), &set);
    };
    for (;;) {
      std::this_thread::sleep_for(std::chrono::seconds(1));
      if (!REXCVAR_GET(android_pin_hot_threads)) {
        for (pid_t tid : pinned) set_affinity(tid, all);
        pinned.clear();
        last_ticks.clear();
        continue;
      }
      std::vector<std::pair<uint64_t, pid_t>> busy;
      std::unordered_map<pid_t, uint64_t> ticks;
      if (DIR* tasks = opendir("/proc/self/task")) {
        while (const dirent* entry = readdir(tasks)) {
          if (!std::isdigit(static_cast<unsigned char>(entry->d_name[0]))) continue;
          const pid_t tid = pid_t(std::atoi(entry->d_name));
          std::ifstream stat_file(std::string("/proc/self/task/") + entry->d_name + "/stat");
          std::string stat((std::istreambuf_iterator<char>(stat_file)), {});
          const size_t name_end = stat.rfind(')');
          if (name_end == std::string::npos) continue;
          // Fields after the name start at 3 (state); utime is 14, stime 15.
          std::istringstream fields(stat.substr(name_end + 2));
          std::string field;
          uint64_t utime = 0, stime = 0;
          for (int index = 3; index <= 15 && fields >> field; ++index) {
            if (index == 14) utime = std::strtoull(field.c_str(), nullptr, 10);
            if (index == 15) stime = std::strtoull(field.c_str(), nullptr, 10);
          }
          ticks[tid] = utime + stime;
          const auto last = last_ticks.find(tid);
          if (last != last_ticks.end()) busy.emplace_back(utime + stime - last->second, tid);
        }
        closedir(tasks);
      }
      last_ticks = std::move(ticks);
      std::sort(busy.begin(), busy.end(), std::greater<>());
      std::unordered_set<pid_t> hot;
      for (const auto& [delta, tid] : busy) {
        if (hot.size() == big_count) break;
        if (delta >= kPinTicks || (delta >= kKeepTicks && pinned.contains(tid))) hot.insert(tid);
      }
      for (pid_t tid : pinned)
        if (!hot.contains(tid) && last_ticks.contains(tid)) set_affinity(tid, all);
      for (pid_t tid : hot)
        if (!pinned.contains(tid)) set_affinity(tid, big);
      pinned = std::move(hot);
    }
  }).detach();
}

// Tuning without a relaunch: files/live_cvars.txt is re-read whenever it
// changes, one --name=value per line. Settings the title latches at startup
// still need a restart; per-frame ones (draw distance, density) apply live.
void StartLiveCvarWatcher(std::filesystem::path path) {
  std::thread([path = std::move(path)] {
    std::filesystem::file_time_type applied{};
    for (;;) {
      std::this_thread::sleep_for(std::chrono::seconds(1));
      std::error_code error;
      const auto stamp = std::filesystem::last_write_time(path, error);
      if (error || stamp == applied) {
        continue;
      }
      applied = stamp;
      std::ifstream file(path);
      std::string line;
      while (std::getline(file, line)) {
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const size_t start = line.find_first_not_of('-');
        const size_t equals = line.find('=');
        if (start == std::string::npos || equals == std::string::npos || equals <= start) continue;
        const std::string name = line.substr(start, equals - start);
        const std::string value = line.substr(equals + 1);
        if (name == "gta4_profile_start") {
          // Arms one native-renderer profile capture from inside gameplay
          // (see gta4_profile_native_autostart).
          using StartFn = int (*)();
          void* plugin = dlopen("librexgpu-xenos-gta4-native.so", RTLD_NOW | RTLD_NOLOAD);
          auto start_fn =
              plugin ? reinterpret_cast<StartFn>(dlsym(plugin, "rex_gta4_native_profile_start"))
                     : nullptr;
          const bool started = start_fn && start_fn();
          __android_log_print(ANDROID_LOG_WARN, "LibertyRecomp", "live profile capture %s",
                              started ? "armed" : "unavailable");
          continue;
        }
        const bool ok = rex09::cvar::SetFlagByName(name, value);
        __android_log_print(ok ? ANDROID_LOG_WARN : ANDROID_LOG_ERROR, "LibertyRecomp",
                            "live-cvar %s=%s %s", name.c_str(), value.c_str(),
                            ok ? "applied" : "rejected");
      }
    }
  }).detach();
}

}  // namespace
#endif

namespace liberty {

void StartAndroidServices(const std::filesystem::path& live_settings_file) {
#if REX_PLATFORM_ANDROID
  StartLiveCvarWatcher(live_settings_file);
  StartHotThreadPinning();
  StartThermalLog();
#else
  (void)live_settings_file;
#endif
}

}  // namespace liberty
