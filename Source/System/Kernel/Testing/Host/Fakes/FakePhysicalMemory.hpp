/**
 * @file System/Kernel/Testing/Host/Fakes/FakePhysicalMemory.hpp
 * @brief Declares the test controls for the host fake of physical memory.
 * @details
 *   Fake physical memory is one large shared memory file, mapped as the arena:
 *   physical address N is arena byte N. The real page table code can then build
 *   and walk tables in it unmodified, and the fake arch mapping area can map
 *   its frames a second time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright
 *   Copyright 2026 Belna Software Foundation.
 *   Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Memory/Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief Size of the arena, in bytes.
   */
  inline constexpr Size FakePhysicalMemorySize = 256 * 1024 * 1024;

  /**
   * @brief Zero-fills the arena and puts the whole arena back in the direct
   *        map, as if the machine had been reset.
   */
  void ResetFakePhysicalMemory();

  /**
   * @brief Returns the file that backs fake physical memory.
   * @details Offset N of the file is physical address N.
   * @return The file descriptor.
   */
  [[nodiscard]] int GetFakePhysicalMemoryFile();

  /**
   * @brief Ends the fake direct map at frame @p end.
   * @details
   *   Frames from @p end on are HighMem and
   *   @ref Kernel::Arch::x86::PhysicalMemory::ToVirtual panics for them, as it
   *   would in the kernel. Lasts until the next @ref ResetFakePhysicalMemory.
   * @param end The first frame outside the direct map.
   */
  void SetFakeDirectMapEnd(PageFrameNumber end);
}
