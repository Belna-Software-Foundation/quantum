/**
 * @file System/Kernel/Memory/Memory.hpp
 * @brief Declares the kernel's memory management: the global instances, and the
 *        function that brings them up.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/BootMemoryMap.hpp>
#include <Memory/PageAllocator.hpp>
#include <Memory/PageCache.hpp>
#include <Memory/VirtualMemory.hpp>

namespace Kernel {
  /**
   * @brief The kernel's page allocator.
   * @details Not usable until @ref InitializeMemory has run.
   */
  extern PageAllocator KernelPageAllocator;

  /**
   * @brief The kernel's page cache, in front of @ref KernelPageAllocator.
   * @details Not usable until @ref InitializeMemory has run.
   */
  extern PageCache KernelPageCache;

  /**
   * @brief The kernel's virtual memory, which manages the mapping area.
   * @details Not usable until @ref InitializeMemory has run, except for
   *          @ref VirtualMemory::DescribeAddress.
   */
  extern VirtualMemory KernelVirtualMemory;

  /**
   * @brief
   *   Brings up memory management: the page allocator, the page cache in front
   *   of it, the kernel heap, and the kernel's mapping area.
   * @details
   *   Call once, after the direct map is in place, with every region the kernel
   *   must not hand out (its own image, boot information) marked reserved in
   *   `map`. Debug builds then check everything it set up.
   * @param map The boot memory map.
   */
  void InitializeMemory(const BootMemoryMap& map);
}
