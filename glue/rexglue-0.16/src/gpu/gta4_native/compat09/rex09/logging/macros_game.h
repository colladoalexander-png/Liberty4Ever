/**
 * @file        rex/logging/macros.h
 * @brief       Logging macros - parameterized, per-subsystem aliases, category definition
 *
 * @copyright   Copyright (c) 2026 Tom Clay <tomc@tctechstuff.com>
 *              All rights reserved.
 *
 * @license     BSD 3-Clause License
 *              See LICENSE file in the project root for full license text.
 */

#pragma once
// Liberty4Ever: generated from macros.h for the game hooks (LIBERTY_REX09_NO_GLOBAL_NAMES):
// the same macros with a REX09 prefix, so they never collide with 0.16's REXLOG_*.

#include <rex09/diagnostics/policy.h>
#include <rex09/logging/api.h>

/* Implementation macro - do not call directly. Uses raw pointer for zero
   ref-count overhead and gates on should_log() to skip format evaluation. */
#define REX09_LOG_IMPL(cat, lvl, ...)                                                              \
  do {                                                                                           \
    if (!::rex09::diagnostics::IsEnabled(::rex09::diagnostics::Category::kLogging))                  \
      break;                                                                                     \
    auto* rex_log_ptr_ = ::rex09::GetLoggerRaw(cat);                                               \
    if (rex_log_ptr_ && rex_log_ptr_->should_log(lvl))                                           \
      rex_log_ptr_->log(spdlog::source_loc{__FILE__, __LINE__, __FUNCTION__}, lvl, __VA_ARGS__); \
  } while (0)

#define REX09_LOG_NOISY_IMPL(cat, lvl, ...) \
  do {                                    \
    if (!::rex09::diagnostics::IsEnabled(::rex09::diagnostics::Category::kLogging)) \
      break;                              \
    if (!REXCVAR_GET(log_noisy))          \
      break;                              \
    REX09_LOG_IMPL(cat, lvl, __VA_ARGS__);  \
  } while (0)

/* --- Parameterized Macros (Primary API) --------------------------------- */

/** @{ */
#define REX09LOG_CAT_TRACE(cat, ...) REX09_LOG_IMPL(cat, spdlog::level::trace, __VA_ARGS__)
#define REX09LOG_CAT_DEBUG(cat, ...) REX09_LOG_IMPL(cat, spdlog::level::debug, __VA_ARGS__)
#define REX09LOG_CAT_INFO(cat, ...) REX09_LOG_IMPL(cat, spdlog::level::info, __VA_ARGS__)
#define REX09LOG_CAT_WARN(cat, ...) REX09_LOG_IMPL(cat, spdlog::level::warn, __VA_ARGS__)
#define REX09LOG_CAT_ERROR(cat, ...) REX09_LOG_IMPL(cat, spdlog::level::err, __VA_ARGS__)
#define REX09LOG_CAT_CRITICAL(cat, ...) REX09_LOG_IMPL(cat, spdlog::level::critical, __VA_ARGS__)
/** @} */

/* --- Noisy Parameterized Macros (cvar-gated) ------------------------------ */

#define REX09LOG_CAT_NOISY_TRACE(cat, ...) REX09_LOG_NOISY_IMPL(cat, spdlog::level::trace, __VA_ARGS__)
#define REX09LOG_CAT_NOISY_DEBUG(cat, ...) REX09_LOG_NOISY_IMPL(cat, spdlog::level::debug, __VA_ARGS__)

/* --- Per-Subsystem Alias Macros - Core Category -------------------------- */

/** @{ */
#define REX09LOG_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::core(), __VA_ARGS__)
#define REX09LOG_DEBUG(...) REX09LOG_CAT_DEBUG(::rex09::log::core(), __VA_ARGS__)
#define REX09LOG_INFO(...) REX09LOG_CAT_INFO(::rex09::log::core(), __VA_ARGS__)
#define REX09LOG_WARN(...) REX09LOG_CAT_WARN(::rex09::log::core(), __VA_ARGS__)
#define REX09LOG_ERROR(...) REX09LOG_CAT_ERROR(::rex09::log::core(), __VA_ARGS__)
#define REX09LOG_CRITICAL(...) REX09LOG_CAT_CRITICAL(::rex09::log::core(), __VA_ARGS__)
/** @} */

/* --- Per-Subsystem Alias Macros ------------------------------------------ */

/** @{ CPU */
#define REX09CPU_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::cpu(), __VA_ARGS__)
#define REX09CPU_DEBUG(...) REX09LOG_CAT_DEBUG(::rex09::log::cpu(), __VA_ARGS__)
#define REX09CPU_INFO(...) REX09LOG_CAT_INFO(::rex09::log::cpu(), __VA_ARGS__)
#define REX09CPU_WARN(...) REX09LOG_CAT_WARN(::rex09::log::cpu(), __VA_ARGS__)
#define REX09CPU_ERROR(...) REX09LOG_CAT_ERROR(::rex09::log::cpu(), __VA_ARGS__)
#define REX09CPU_CRITICAL(...) REX09LOG_CAT_CRITICAL(::rex09::log::cpu(), __VA_ARGS__)
/** @} */

/** @{ APU */
#define REX09APU_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::apu(), __VA_ARGS__)
#define REX09APU_DEBUG(...) REX09LOG_CAT_DEBUG(::rex09::log::apu(), __VA_ARGS__)
#define REX09APU_INFO(...) REX09LOG_CAT_INFO(::rex09::log::apu(), __VA_ARGS__)
#define REX09APU_WARN(...) REX09LOG_CAT_WARN(::rex09::log::apu(), __VA_ARGS__)
#define REX09APU_ERROR(...) REX09LOG_CAT_ERROR(::rex09::log::apu(), __VA_ARGS__)
#define REX09APU_CRITICAL(...) REX09LOG_CAT_CRITICAL(::rex09::log::apu(), __VA_ARGS__)
/** @} */

/** @{ GPU */
#define REX09GPU_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::gpu(), __VA_ARGS__)
#define REX09GPU_DEBUG(...) REX09LOG_CAT_DEBUG(::rex09::log::gpu(), __VA_ARGS__)
#define REX09GPU_INFO(...) REX09LOG_CAT_INFO(::rex09::log::gpu(), __VA_ARGS__)
#define REX09GPU_WARN(...) REX09LOG_CAT_WARN(::rex09::log::gpu(), __VA_ARGS__)
#define REX09GPU_ERROR(...) REX09LOG_CAT_ERROR(::rex09::log::gpu(), __VA_ARGS__)
#define REX09GPU_CRITICAL(...) REX09LOG_CAT_CRITICAL(::rex09::log::gpu(), __VA_ARGS__)
/** @} */

/** @{ Kernel */
#define REX09KRNL_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::krnl(), __VA_ARGS__)
#define REX09KRNL_DEBUG(...) REX09LOG_CAT_DEBUG(::rex09::log::krnl(), __VA_ARGS__)
#define REX09KRNL_INFO(...) REX09LOG_CAT_INFO(::rex09::log::krnl(), __VA_ARGS__)
#define REX09KRNL_WARN(...) REX09LOG_CAT_WARN(::rex09::log::krnl(), __VA_ARGS__)
#define REX09KRNL_ERROR(...) REX09LOG_CAT_ERROR(::rex09::log::krnl(), __VA_ARGS__)
#define REX09KRNL_CRITICAL(...) REX09LOG_CAT_CRITICAL(::rex09::log::krnl(), __VA_ARGS__)
/** @} */

/** @{ System */
#define REX09SYS_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::sys(), __VA_ARGS__)
#define REX09SYS_DEBUG(...) REX09LOG_CAT_DEBUG(::rex09::log::sys(), __VA_ARGS__)
#define REX09SYS_INFO(...) REX09LOG_CAT_INFO(::rex09::log::sys(), __VA_ARGS__)
#define REX09SYS_WARN(...) REX09LOG_CAT_WARN(::rex09::log::sys(), __VA_ARGS__)
#define REX09SYS_ERROR(...) REX09LOG_CAT_ERROR(::rex09::log::sys(), __VA_ARGS__)
#define REX09SYS_CRITICAL(...) REX09LOG_CAT_CRITICAL(::rex09::log::sys(), __VA_ARGS__)
/** @} */

/** @{ Filesystem */
#define REX09FS_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::fs(), __VA_ARGS__)
#define REX09FS_DEBUG(...) REX09LOG_CAT_DEBUG(::rex09::log::fs(), __VA_ARGS__)
#define REX09FS_INFO(...) REX09LOG_CAT_INFO(::rex09::log::fs(), __VA_ARGS__)
#define REX09FS_WARN(...) REX09LOG_CAT_WARN(::rex09::log::fs(), __VA_ARGS__)
#define REX09FS_ERROR(...) REX09LOG_CAT_ERROR(::rex09::log::fs(), __VA_ARGS__)
#define REX09FS_CRITICAL(...) REX09LOG_CAT_CRITICAL(::rex09::log::fs(), __VA_ARGS__)
/** @} */

/* --- Noisy Aliases - Per-Subsystem ---------------------------------------- */

#define REX09LOG_NOISY_TRACE(...) REX09LOG_CAT_NOISY_TRACE(::rex09::log::core(), __VA_ARGS__)
#define REX09LOG_NOISY_DEBUG(...) REX09LOG_CAT_NOISY_DEBUG(::rex09::log::core(), __VA_ARGS__)
#define REX09CPU_NOISY_TRACE(...) REX09LOG_CAT_NOISY_TRACE(::rex09::log::cpu(), __VA_ARGS__)
#define REX09CPU_NOISY_DEBUG(...) REX09LOG_CAT_NOISY_DEBUG(::rex09::log::cpu(), __VA_ARGS__)
#define REX09APU_NOISY_TRACE(...) REX09LOG_CAT_NOISY_TRACE(::rex09::log::apu(), __VA_ARGS__)
#define REX09APU_NOISY_DEBUG(...) REX09LOG_CAT_NOISY_DEBUG(::rex09::log::apu(), __VA_ARGS__)
#define REX09GPU_NOISY_TRACE(...) REX09LOG_CAT_NOISY_TRACE(::rex09::log::gpu(), __VA_ARGS__)
#define REX09GPU_NOISY_DEBUG(...) REX09LOG_CAT_NOISY_DEBUG(::rex09::log::gpu(), __VA_ARGS__)
#define REX09KRNL_NOISY_TRACE(...) REX09LOG_CAT_NOISY_TRACE(::rex09::log::krnl(), __VA_ARGS__)
#define REX09KRNL_NOISY_DEBUG(...) REX09LOG_CAT_NOISY_DEBUG(::rex09::log::krnl(), __VA_ARGS__)
#define REX09SYS_NOISY_TRACE(...) REX09LOG_CAT_NOISY_TRACE(::rex09::log::sys(), __VA_ARGS__)
#define REX09SYS_NOISY_DEBUG(...) REX09LOG_CAT_NOISY_DEBUG(::rex09::log::sys(), __VA_ARGS__)
#define REX09FS_NOISY_TRACE(...) REX09LOG_CAT_NOISY_TRACE(::rex09::log::fs(), __VA_ARGS__)
#define REX09FS_NOISY_DEBUG(...) REX09LOG_CAT_NOISY_DEBUG(::rex09::log::fs(), __VA_ARGS__)

/* --- Custom Category Definition ----------------------------------------- */

/**
 * Define a custom log category with Meyers singleton, guaranteed to
 * initialize on first use regardless of static init order.
 *
 * Usage (in a header):
 *   REX09LOG_DEFINE_CATEGORY(codegen)
 *   #define REX09CODEGEN_TRACE(...) REX09LOG_CAT_TRACE(::rex09::log::codegen(), __VA_ARGS__)
 *   // ... etc for DEBUG, INFO, WARN, ERROR, CRITICAL
 *
 * Expands to an inline function rex09::log::codegen() returning LogCategoryId.
 */
#define REX09LOG_DEFINE_CATEGORY(name)                                          \
  namespace rex09::log {                                                        \
  inline ::rex09::LogCategoryId name() {                                        \
    static const ::rex09::LogCategoryId id = ::rex09::RegisterLogCategory(#name); \
    return id;                                                                \
  }                                                                           \
  }

// For dynamic parents (defined via REX09LOG_DEFINE_CATEGORY)
#define REX09LOG_DEFINE_SUBCATEGORY(child, parent)                     \
  namespace rex09::log {                                               \
  inline ::rex09::LogCategoryId parent##_##child() {                   \
    static const ::rex09::LogCategoryId id =                           \
        ::rex09::RegisterLogSubcategory(#child, ::rex09::log::parent()); \
    return id;                                                       \
  }                                                                  \
  }

/* --- Built-in SDK Categories ---------------------------------------------- */

REX09LOG_DEFINE_CATEGORY(core)
REX09LOG_DEFINE_CATEGORY(cpu)
REX09LOG_DEFINE_CATEGORY(apu)
REX09LOG_DEFINE_CATEGORY(gpu)
REX09LOG_DEFINE_CATEGORY(krnl)
REX09LOG_DEFINE_CATEGORY(sys)
REX09LOG_DEFINE_CATEGORY(fs)
