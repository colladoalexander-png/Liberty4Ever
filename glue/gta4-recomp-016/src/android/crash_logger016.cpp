/**
 * @file        android/crash_logger016.cpp
 * @brief       Liberty4Ever: writes native crashes to logcat with a backtrace
 *
 * The first ReXGlue 0.16 APK stopped with SIGABRT on a native thread right
 * after the libraries loaded, and Android gave no tombstone to the app's
 * crash report. This handler, installed when libmain loads, writes the signal,
 * the thread and a backtrace (library, nearest exported symbol, offset in the
 * library) to logcat under "LibertyCrash", which the launcher's debug log
 * captures. It then hands the signal to the handler that was there before
 * (Android's crash dumper, or the runtime's fault handler), so nothing else
 * changes. Uncaught C++ exceptions are logged with their message first.
 */
#include <android/log.h>
#include <dlfcn.h>
#include <signal.h>
#include <sys/prctl.h>
#include <unistd.h>
#include <unwind.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <typeinfo>

#include <cxxabi.h>

namespace {

constexpr const char* kTag = "LibertyCrash";
constexpr int kSignals[] = {SIGABRT, SIGSEGV, SIGBUS, SIGILL, SIGTRAP, SIGFPE};
constexpr size_t kSignalCount = sizeof(kSignals) / sizeof(kSignals[0]);
struct sigaction g_previous[kSignalCount];
std::atomic<int> g_logging{0};
std::terminate_handler g_previous_terminate = nullptr;

struct BacktraceState {
  int frame = 0;
};

const char* Basename(const char* path) {
  if (!path) return "?";
  const char* slash = std::strrchr(path, '/');
  return slash ? slash + 1 : path;
}

_Unwind_Reason_Code LogFrame(_Unwind_Context* context, void* argument) {
  auto* state = static_cast<BacktraceState*>(argument);
  const uintptr_t pc = _Unwind_GetIP(context);
  if (pc == 0) return _URC_END_OF_STACK;
  Dl_info info{};
  if (dladdr(reinterpret_cast<void*>(pc), &info) && info.dli_fbase) {
    const uintptr_t offset = pc - reinterpret_cast<uintptr_t>(info.dli_fbase);
    if (info.dli_sname && info.dli_saddr) {
      int status = 0;
      char* demangled = abi::__cxa_demangle(info.dli_sname, nullptr, nullptr, &status);
      __android_log_print(ANDROID_LOG_FATAL, kTag, "  #%02d %s+0x%zx (%s+0x%zx)", state->frame,
                          Basename(info.dli_fname), size_t(offset),
                          status == 0 && demangled ? demangled : info.dli_sname,
                          size_t(pc - reinterpret_cast<uintptr_t>(info.dli_saddr)));
      free(demangled);
    } else {
      __android_log_print(ANDROID_LOG_FATAL, kTag, "  #%02d %s+0x%zx", state->frame,
                          Basename(info.dli_fname), size_t(offset));
    }
  } else {
    __android_log_print(ANDROID_LOG_FATAL, kTag, "  #%02d pc 0x%zx", state->frame, size_t(pc));
  }
  return ++state->frame < 48 ? _URC_NO_REASON : _URC_END_OF_STACK;
}

void LogBacktrace() {
  BacktraceState state;
  _Unwind_Backtrace(&LogFrame, &state);
}

void HandleSignal(int signal, siginfo_t* info, void* context) {
  if (g_logging.fetch_add(1) == 0) {
    char name[17] = {};
    prctl(PR_GET_NAME, name, 0, 0, 0);
    __android_log_print(ANDROID_LOG_FATAL, kTag, "signal %d (%s) code %d addr %p in tid %d (%s)",
                        signal, strsignal(signal), info ? info->si_code : 0,
                        info ? info->si_addr : nullptr, gettid(), name);
    LogBacktrace();
  }
  // Hand over to the handler that was there before (normally the crash dumper).
  for (size_t i = 0; i < kSignalCount; ++i) {
    if (kSignals[i] != signal) continue;
    const struct sigaction& previous = g_previous[i];
    if (previous.sa_flags & SA_SIGINFO) {
      if (previous.sa_sigaction) {
        previous.sa_sigaction(signal, info, context);
        return;
      }
    } else if (previous.sa_handler != SIG_DFL && previous.sa_handler != SIG_IGN &&
               previous.sa_handler) {
      previous.sa_handler(signal);
      return;
    }
  }
  struct sigaction fallback {};
  fallback.sa_handler = SIG_DFL;
  sigaction(signal, &fallback, nullptr);
  raise(signal);
}

[[noreturn]] void HandleTerminate() {
  char name[17] = {};
  prctl(PR_GET_NAME, name, 0, 0, 0);
  const char* type = "unknown";
  const char* what = "";
  if (std::type_info* thrown = abi::__cxa_current_exception_type()) {
    type = thrown->name();
    try {
      std::rethrow_exception(std::current_exception());
    } catch (const std::exception& error) {
      what = error.what();
    } catch (...) {
    }
  }
  __android_log_print(ANDROID_LOG_FATAL, kTag, "std::terminate in tid %d (%s): exception %s: %s",
                      gettid(), name, type, what);
  if (g_previous_terminate) g_previous_terminate();
  abort();
}

__attribute__((constructor)) void InstallCrashLogger() {
  for (size_t i = 0; i < kSignalCount; ++i) {
    struct sigaction action {};
    action.sa_sigaction = &HandleSignal;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART;
    sigemptyset(&action.sa_mask);
    sigaction(kSignals[i], &action, &g_previous[i]);
  }
  g_previous_terminate = std::set_terminate(&HandleTerminate);
  __android_log_print(ANDROID_LOG_INFO, kTag, "native crash logger installed");
}

}  // namespace
