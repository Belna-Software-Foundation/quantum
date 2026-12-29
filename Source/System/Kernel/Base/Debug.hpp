/**
 * @file System/Kernel/Base/Debug.hpp
 * @brief Defines the compile-time switch for debug-only kernel checks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief `true` in debug builds (`QUANTUM_DEBUG` defined).
   * @details Debug builds add checks too slow for release: poisoned free
   *          memory, double-free detection and allocator statistics. Use it
   *          with `if constexpr`, so both paths keep compiling.
   */
#if defined(QUANTUM_DEBUG)
  inline constexpr bool IsDebugBuild = true;
#else
  inline constexpr bool IsDebugBuild = false;
#endif
}
