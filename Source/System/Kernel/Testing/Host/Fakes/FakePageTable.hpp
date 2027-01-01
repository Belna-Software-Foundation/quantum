/**
 * @file System/Kernel/Testing/Host/Fakes/FakePageTable.hpp
 * @brief Declares the test controls for the host fake of the arch page tables.
 * @details
 *   The fake has one page table, the kernel's. Its range, the fake mapping
 *   area, is a reserved range of the test process's address space. Mapping a
 *   page maps the matching page of the fake physical memory file there, so
 *   writes through a mapping show up in the arena, as they would in the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright
 *   Copyright 2026 Belna Software Foundation.
 *   Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief The size of the fake mapping area, in bytes.
   */
  inline constexpr Size FakeMappingAreaSize = 64 * 1024 * 1024;

  /**
   * @brief The size of the area each fake user address space has, in bytes.
   */
  inline constexpr Size FakeUserAreaSize = 64 * 1024 * 1024;

  /**
   * @brief Unmaps every page of the fake mapping area.
   */
  void ResetFakeMappingArea();

  /**
   * @brief Counts the mapped pages of the fake mapping area.
   * @return The number of mapped pages.
   */
  [[nodiscard]] Size GetFakeMappedPageCount();
}
