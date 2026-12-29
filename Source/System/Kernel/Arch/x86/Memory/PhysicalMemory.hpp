/**
 * @file System/Kernel/Arch/x86/Memory/PhysicalMemory.hpp
 * @brief Declares the kernel's direct map of physical memory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The direct map: physical memory below @ref GetDirectMapEnd is also
   *        mapped at a fixed virtual offset, so the kernel can reach those
   *        frames without mapping them.
   * @details Frames above it are HighMem.
   */
  class PhysicalMemory {
    public:
      /**
       * @brief
       *   Replaces the boot page tables with the kernel's own, which map the
       *   whole direct map.
       * @details
       *   Maps every frame below @ref GetDirectMapEnd, whether or not memory
       *   exists there, and drops the boot identity map of low memory. Until
       *   this runs, only the first 16 MiB are mapped. Call once, first thing
       *   in @ref Main.
       */
      static void InitializeDirectMap();

      /**
       * @brief Converts a physical address to its corresponding virtual
       *        address in the kernel's direct map region.
       * @details Only valid below @ref GetDirectMapEnd.
       * @param address The physical address to convert.
       * @return The virtual address corresponding to the given physical
       *         address.
       */
      [[nodiscard]] static VirtualAddress ToVirtual(PhysicalAddress address);

      /**
       * @brief Converts a virtual address in the kernel's direct map region
       *        to its corresponding physical address.
       * @details Only valid for addresses inside the direct map.
       * @param address The virtual address to convert.
       * @return The physical address corresponding to the given virtual
       *         address.
       */
      [[nodiscard]] static PhysicalAddress ToPhysical(VirtualAddress address);

      /**
       * @brief Returns the end of the kernel's direct map region in terms of
       *        page frame numbers.
       * @details The first frame past the direct map.
       * @return The page frame number corresponding to the end of the direct
       *         map region.
       */
      [[nodiscard]] static PageFrameNumber GetDirectMapEnd();

      /**
       * @brief Returns the end of the addressable physical memory in terms of
       *        page frame numbers.
       * @details The first frame the processor cannot address at all.
       * @return The page frame number corresponding to the end of the
       *         addressable physical memory.
       */
      [[nodiscard]] static PageFrameNumber GetAddressableEnd();
  };
}
