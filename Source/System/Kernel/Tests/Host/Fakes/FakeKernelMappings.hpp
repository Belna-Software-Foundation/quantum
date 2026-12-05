/**
 * @file System/Kernel/Tests/Host/Fakes/FakeKernelMappings.hpp
 * @brief Test controls for the host fake of `KernelMappings`.
 * @details The fake mapping area is a reserved range of the test process's
 *          address space. Mapping a page maps the matching page of the fake
 *          physical memory file there, so writes through a mapping show up in
 *          the arena, as they would in the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Testing {
  /** @brief The size of the fake mapping area, in bytes. */
  inline constexpr Size FakeMappingAreaSize = 64 * 1024 * 1024;

  /** @brief Unmaps every page of the fake mapping area. */
  void ResetFakeKernelMappings();

  /**
   * @brief Counts the mapped pages of the fake mapping area.
   * @return The number of mapped pages.
   */
  [[nodiscard]] Size GetFakeMappedPageCount();
}
