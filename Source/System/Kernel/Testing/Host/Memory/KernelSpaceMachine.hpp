/**
 * @file System/Kernel/Testing/Host/Memory/KernelSpaceMachine.hpp
 * @brief Implements a fake machine with a @ref Kernel::KernelAddressSpace.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>
#include <Memory/KernelAddressSpace.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>

namespace Kernel::Testing {
  /**
   * @brief A fake machine with the page allocator, page cache and kernel
   *        address space set up, as the kernel brings them up.
   */
  struct KernelSpaceMachine {
      /**
       * @brief The machine's page allocator.
       */
      PageAllocator Allocator;

      /**
       * @brief The page cache in front of @ref Allocator.
       */
      PageCache Cache;

      /**
       * @brief The kernel address space under test.
       */
      KernelAddressSpace Space;

      /**
       * @brief Sets up a PC with the given RAM.
       * @param memoryBytes The total RAM of the machine, in bytes.
       * @param directMapBytes Where the direct map ends, in bytes; RAM above
       *                       it is HighMem. 0 puts all of RAM in the direct
       *                       map.
       */
      explicit KernelSpaceMachine(
        UInt64 memoryBytes,
        UInt64 directMapBytes = 0
      ) {
        BootMemoryMap map = PersonalComputer(memoryBytes);

        if (directMapBytes != 0) {
          SetFakeDirectMapEnd(PageFrameNumber(directMapBytes >> PageShift));
        }

        Allocator.Initialize(map);
        Cache.Initialize(Allocator);
        Arch::KernelPageTable.Initialize(Allocator);
        Space.Initialize(Cache);
      }

      /**
       * @brief Gives back every page kept for reuse and counts the free pages.
       * @return The pages free in the allocator.
       */
      Size FreePages() {
        Space.GetRecordCache().Reclaim();
        Cache.DrainAll();

        return GetTotalFreePages(Allocator);
      }

      /**
       * @brief Returns the frame a mapped address maps to.
       * @param memory The address.
       * @return Its frame.
       */
      PageFrameNumber FrameOf(const void* memory) const {
        return PageFrameNumber::Containing(
          Arch::KernelPageTable.Translate(VirtualAddress::FromPointer(memory))
            .GetValue()
        );
      }

      /**
       * @brief Checks every layer's bookkeeping.
       */
      void Verify() {
        Space.Verify();
        Space.GetRecordCache().Verify();
        Cache.Verify();
        Allocator.Verify();
      }
  };
}
