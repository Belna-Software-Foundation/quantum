/**
 * @file System/Kernel/Memory/Memory.cpp
 * @brief Implements the kernel's memory management: the global instances, and
 *        the function that brings them up.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Debug.hpp>
#include <Memory/Heap.hpp>
#include <Memory/Memory.hpp>

namespace Kernel {
  PageAllocator KernelPageAllocator;
  PageCache KernelPageCache;
  VirtualMemory KernelVirtualMemory;

  void InitializeMemory(const BootMemoryMap& map) {
    KernelPageAllocator.Initialize(map);
    KernelPageCache.Initialize(KernelPageAllocator);
    KernelHeap.Initialize(KernelPageCache);
    Arch::MappingArea::Initialize(KernelPageAllocator);
    KernelVirtualMemory.Initialize(KernelPageCache);

    if constexpr (IsDebugBuild) {
      KernelPageAllocator.Verify();
      KernelPageCache.Verify();
      KernelHeap.Verify();
      KernelVirtualMemory.Verify();
    }
  }
}
