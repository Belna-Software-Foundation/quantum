/**
 * @file System/Kernel/Memory/MemoryZone.hpp
 * @brief Defines the physical memory zones and their boundaries.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Memory/Types.hpp>

namespace Kernel {
  /**
   * @brief A range of physical memory, split by address.
   * @details Physical memory is split into zones by address. An allocation
   *          names the highest zone it accepts and may fall back to lower ones.
   */
  enum class MemoryZone : UInt8 {
    /**
     * @brief Below 16 MiB, where ISA DMA controllers can reach.
     */
    DMA,

    /**
     * @brief Direct-mapped: the kernel can reach it at any time.
     */
    Normal,

    /**
     * @brief Above the direct map: the kernel must map it temporarily to
     *        touch it.
     */
    HighMem,
  };

  /**
   * @brief The number of @ref MemoryZone values.
   */
  inline constexpr UInt32 MemoryZoneCount = 3;

  /**
   * @brief The first frame above the @ref MemoryZone::DMA zone (16 MiB).
   */
  inline constexpr PageFrameNumber DMAZoneEnd {
    (16 * 1024 * 1024) >> PageShift
  };
}
