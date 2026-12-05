/**
 * @file System/Kernel/Memory/MemoryManager.cpp
 * @brief Brings up the kernel's physical memory management and gives access
 *        to it.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Debug.hpp>
#include <Memory/Heap.hpp>
#include <Memory/MemoryManager.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The kernel's page allocator.
     * @details No constructor runs for globals in the kernel, so this must be
     *          constant initialized (the linker script fails the link
     *          otherwise).
     */
    PageAllocator KPageAllocator;

    /**
     * @brief The kernel's page cache.
     * @details Constant initialized, like `KPageAllocator`.
     */
    PageCache KPageCache;

    /**
     * @brief The kernel's mapping area.
     * @details Constant initialized, like `KPageAllocator`.
     */
    KernelVirtualMemory KVirtualMemory;
  }

  void InitializeMemoryManager(const BootMemoryMap& map) {
    KPageAllocator.Initialize(map);
    KPageCache.Initialize(KPageAllocator);
    GetKernelHeap().Initialize(KPageCache);
    Arch::KernelMappings::Initialize(KPageAllocator);
    KVirtualMemory.Initialize(KPageCache);

    if constexpr (IsDebugBuild) {
      KPageAllocator.Verify();
      KPageCache.Verify();
      GetKernelHeap().Verify();
      KVirtualMemory.Verify();
    }
  }

  PageAllocator& GetPageAllocator() {
    return KPageAllocator;
  }

  PageCache& GetPageCache() {
    return KPageCache;
  }

  KernelVirtualMemory& GetKernelVirtualMemory() {
    return KVirtualMemory;
  }
}
