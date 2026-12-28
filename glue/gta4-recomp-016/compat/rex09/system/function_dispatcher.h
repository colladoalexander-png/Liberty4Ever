/**
 * @file        rex09/system/function_dispatcher.h
 * @brief       Liberty4Ever: the 0.9 function dispatcher calls the game makes, on ReXGlue 0.16
 *
 * The game asked 0.9's dispatcher for a guest address that runs a native
 * function (a thunk the game can store as a handler). 0.16's title runtime
 * does the same with TitleRuntime::AllocateThunk; the app hands the title to
 * the runtime facade when it launches.
 */
#pragma once

#include <cstdint>

#include <rex/ppc/context.h>

namespace rex09::system {

class FunctionDispatcher {
 public:
  /** A guest address that runs func; 0 when no title runs or the pool is full. */
  uint32_t AllocateThunk(::PPCFunc* func, uint32_t caller_address);
  /** The recompiled (or hooked) function at a guest address; null when there is none. */
  ::PPCFunc* GetFunction(uint32_t guest_address);
};

}  // namespace rex09::system
