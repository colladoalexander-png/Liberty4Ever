/**
 * @file        rex/kernel/xboxkrnl/yield_stats.h
 * @brief       Liberty4Ever: per-thread counts of guest yields and spinlock spins
 *
 * The Android thermal log prints them every 5 s ("yields/spins-5s=") to show
 * which guest threads burn CPU waiting.
 */
#pragma once

#include <cstddef>
#include <string>

#include <rex/platform.h>

namespace rex::kernel::xboxkrnl {

/**
 * Returns the busiest threads since the previous call, as "name=yields/spins"
 * separated by spaces, most active first; empty when no thread yielded.
 */
REX_KERNEL_API std::string TakeYieldCountSummary(size_t max_threads);

}  // namespace rex::kernel::xboxkrnl
