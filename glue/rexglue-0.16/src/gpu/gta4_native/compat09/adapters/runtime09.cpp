/**
 * @file        adapters/runtime09.cpp
 * @brief       Liberty4Ever: the 0.9 runtime functions shared by the renderer and the game
 *
 * Part of liberty-runtime09 with the 0.9 settings registry (src/core/cvar.cpp):
 * one copy in the process, used by the gta4-native driver and by the game
 * (libmain), so both see the same settings and log categories. Includes only
 * rex09 headers. Logging goes to logcat under the "LibertyRecomp" tag (the
 * in-app reports read it, as with 0.9); time, folders and thread names use
 * the platform directly, as the 0.9 POSIX implementations did.
 */
#include <dlfcn.h>
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <time.h>

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <spdlog/sinks/base_sink.h>
#include <spdlog/spdlog.h>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

#include <rex09/chrono/clock.h>
#include <rex09/filesystem.h>
#include <rex09/logging/api.h>
#include <rex09/thread.h>


namespace {

class Bridge016Sink final : public spdlog::sinks::base_sink<std::mutex> {
 protected:
  void sink_it_(const spdlog::details::log_msg& msg) override {
    const std::string category(msg.logger_name.data(), msg.logger_name.size());
    const std::string text(msg.payload.data(), msg.payload.size());
#if defined(__ANDROID__)
    static constexpr int kPriority[] = {ANDROID_LOG_VERBOSE, ANDROID_LOG_DEBUG, ANDROID_LOG_INFO,
                                        ANDROID_LOG_WARN,    ANDROID_LOG_ERROR, ANDROID_LOG_FATAL};
    const int level = std::min(static_cast<int>(msg.level), 5);
    __android_log_print(kPriority[level], "LibertyRecomp", "[%s] %s", category.c_str(), text.c_str());
#else
    // Off Android (developer builds only), standard error.
    std::fprintf(stderr, "[%s] %s\n", category.c_str(), text.c_str());
#endif
  }
  void flush_() override {}
};

struct Registry {
  std::mutex mutex;
  std::shared_ptr<Bridge016Sink> sink = std::make_shared<Bridge016Sink>();
  std::vector<std::shared_ptr<spdlog::logger>> loggers;  // index = category id
  std::vector<std::string> names;

  std::shared_ptr<spdlog::logger> Make(const char* name) {
    auto logger = std::make_shared<spdlog::logger>(name, sink);
    logger->set_level(spdlog::level::info);
    return logger;
  }
  Registry() {
    loggers.push_back(Make("rex"));
    names.emplace_back("rex");
  }
};

Registry& GetRegistry() {
  static Registry registry;
  return registry;
}

}  // namespace

namespace rex09 {

LogCategoryId RegisterLogCategory(const char* name) {
  auto& registry = GetRegistry();
  std::lock_guard lock(registry.mutex);
  for (size_t i = 0; i < registry.names.size(); ++i) {
    if (registry.names[i] == name) return LogCategoryId(static_cast<uint16_t>(i));
  }
  registry.loggers.push_back(registry.Make(name));
  registry.names.emplace_back(name);
  return LogCategoryId(static_cast<uint16_t>(registry.loggers.size() - 1));
}

spdlog::logger* GetLoggerRaw(LogCategoryId category) {
  auto& registry = GetRegistry();
  std::lock_guard lock(registry.mutex);
  const size_t index = category.id < registry.loggers.size() ? category.id : 0;
  return registry.loggers[index].get();
}

std::shared_ptr<spdlog::logger> GetLogger(LogCategoryId category) {
  auto& registry = GetRegistry();
  std::lock_guard lock(registry.mutex);
  const size_t index = category.id < registry.loggers.size() ? category.id : 0;
  return registry.loggers[index];
}

std::shared_ptr<spdlog::logger> GetLogger() {
  auto& registry = GetRegistry();
  std::lock_guard lock(registry.mutex);
  return registry.loggers[0];
}

namespace chrono {
// Same clock and units as the 0.9 POSIX implementation (nanoseconds).
uint64_t Clock::QueryHostTickFrequency() {
  return 1000000000ull;
}
uint64_t Clock::QueryHostTickCount() {
  timespec time{};
  clock_gettime(CLOCK_MONOTONIC_RAW, &time);
  return static_cast<uint64_t>(time.tv_sec) * 1000000000ull + static_cast<uint64_t>(time.tv_nsec);
}
}  // namespace chrono

namespace filesystem {
std::filesystem::path GetExecutableFolder() {
  // The runtime and its renderer are shared libraries unpacked side by side;
  // report the folder of the library holding this code (as 0.9 did on Android).
  Dl_info info{};
  if (dladdr(reinterpret_cast<const void*>(&GetExecutableFolder), &info) && info.dli_fname) {
    return std::filesystem::path(info.dli_fname).parent_path();
  }
  return std::filesystem::current_path();
}
std::filesystem::path GetUserFolder() {
  if (const char* xdg = std::getenv("XDG_DATA_HOME")) return xdg;
  if (const char* home = std::getenv("HOME")) return std::filesystem::path(home) / ".local" / "share";
  return std::filesystem::current_path();
}
std::filesystem::path GetResourcesFolder() {
  if (const char* resources = std::getenv("REX_RESOURCES_DIR"); resources && *resources) {
    return resources;
  }
  return GetExecutableFolder().parent_path() / "Resources";
}
}  // namespace filesystem

namespace thread {
void set_current_thread_name(const std::string_view name) {
  // Linux limits thread names to 15 characters.
  const std::string truncated(name.substr(0, 15));
  pthread_setname_np(pthread_self(), truncated.c_str());
}

uint32_t current_thread_system_id() {
  return static_cast<uint32_t>(syscall(SYS_gettid));
}
}  // namespace thread

}  // namespace rex09
