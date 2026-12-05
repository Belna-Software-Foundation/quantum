/**
 * @file System/Kernel/Memory/MemoryManager.hpp
 * @brief Brings up the kernel's physical memory management and gives access
 *        to it.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/BootMemoryMap.hpp>
#include <Memory/PageAllocator.hpp>
#include <Memory/PageCache.hpp>

namespace Kernel {
  /**
   * @brief Brings up physical memory management: the page allocator, the
   *        page cache in front of it, and the kernel heap.
   * @details Call once, after the direct map is in place, with every region
   *          the kernel must not hand out (its own image, boot information)
   *          marked reserved in `map`. Debug builds then check the allocator.
   * @param map The boot memory map.
   */
  void InitializeMemoryManager(const BootMemoryMap& map);

  /**
   * @brief Returns the kernel's page allocator.
   * @return The allocator `InitializeMemoryManager()` set up.
   */
  [[nodiscard]] PageAllocator& GetPageAllocator();

  /**
   * @brief Returns the kernel's page cache.
   * @return The cache `InitializeMemoryManager()` set up.
   */
  [[nodiscard]] PageCache& GetPageCache();
}
