/**
 * @file System/Kernel/Tests/Host/Fakes/FakePhysicalMemory.hpp
 * @brief Test controls for the host fake of physical memory.
 * @details Fake physical memory is one large anonymous mapping, the arena:
 *          physical address N is arena byte N. The real page table code can
 *          then build and walk tables in it unmodified.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>
#include <Types.hpp>

namespace Testing {
  /** @brief Size of the arena, in bytes. */
  inline constexpr Size FakePhysicalMemorySize = 256 * 1024 * 1024;

  /**
   * @brief Zero-fills the arena and puts the whole arena back in the direct
   *        map, as if the machine had been reset.
   */
  void ResetFakePhysicalMemory();

  /**
   * @brief Ends the fake direct map at frame `end`.
   * @details Frames from `end` on are HighMem and `ToVirtual` panics for
   *          them, as it would in the kernel. Lasts until the next
   *          `ResetFakePhysicalMemory()`.
   * @param end The first frame outside the direct map.
   */
  void SetFakeDirectMapEnd(Kernel::PageFrameNumber end);
}
