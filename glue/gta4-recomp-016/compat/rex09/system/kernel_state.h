/**
 * @file        rex09/system/kernel_state.h
 * @brief       Liberty4Ever: the 0.9 kernel state as the game hooks see it, on ReXGlue 0.16
 *
 * The hooks use REX_KERNEL_STATE()->memory() (and, in later files, the XAM
 * services). Both come from the rex09/runtime.h facade; XAM accessors are
 * added there when the hooks that use them move over.
 */
#pragma once

#include <rex09/runtime.h>
