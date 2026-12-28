/**
 * @file        logging.h
 * @brief       Logging subsystem umbrella header
 *
 * @copyright   Copyright (c) 2026 Tom Clay <tomc@tctechstuff.com>
 *              All rights reserved.
 *
 * @license     BSD 3-Clause License
 *              See LICENSE file in the project root for full license text.
 */

#pragma once

// Category types, constants, configuration, deprecated enum compat
#include <rex09/logging/types.h>

// Function declarations, CVAR declarations
#include <rex09/logging/api.h>

// Logging macros (parameterized, per-subsystem aliases, category definition)
#include <rex09/logging/macros.h>

// Fatal error and assertion macros
#include <rex09/logging/assert.h>

// Formatting helpers (ptr, hex, boolean)
#include <rex09/logging/format.h>
