/**
 * @file System/Kernel/Memory/BootMemoryMap.hpp
 * @brief Declares and implements the physical memory map handed from boot code
 *        to the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Panic.hpp>

namespace Kernel {
  /**
   * @brief
   *   Physical memory as the boot loader describes it, plus anything else boot
   *   code must keep.
   * @details
   *   The kernel image and boot modules are added as @ref RegionType::Reserved.
   *   Regions may be unaligned, overlap, leave holes, or lie beyond what the
   *   processor can address; where they overlap, @ref RegionType::Reserved
   *   wins.
   */
  struct BootMemoryMap {
      /**
       * @brief Whether a region may be handed out.
       */
      enum class RegionType : UInt8 {
        /**
         * @brief Free RAM the kernel may use.
         */
        Usable,

        /**
         * @brief Memory that must never be handed out.
         */
        Reserved,
      };

      /**
       * @brief One physical address range and its type.
       */
      struct Region {
          /**
           * @brief The region's first physical byte.
           * @details 64-bit even on 32-bit machines: firmware reports memory
           *          above 4 GiB.
           */
          UInt64 Base;

          /**
           * @brief The region's size in bytes.
           * @details 64-bit even on 32-bit machines: firmware reports memory
           *          above 4 GiB.
           */
          UInt64 Length;

          /**
           * @brief Whether the region is usable or reserved.
           */
          RegionType Type;
      };

      /**
       * @brief The capacity of @ref Regions.
       */
      static constexpr Size MaximumRegions = 128;

      /**
       * @brief The regions, in the order they were added.
       */
      Region Regions[MaximumRegions];

      /**
       * @brief How many entries of @ref Regions are in use.
       */
      Size RegionCount = 0;

      /**
       * @brief Appends a region to the map.
       * @details Panics if the map already holds @ref MaximumRegions regions.
       * @param base The region's first physical byte.
       * @param length The region's size in bytes.
       * @param type Whether the region is usable or reserved.
       */
      void Add(UInt64 base, UInt64 length, RegionType type) {
        if (RegionCount == MaximumRegions) {
          Panic("BootMemoryMap: too many regions");
        } else {
          Regions[RegionCount++] = Region {
            base,
            length,
            type
          };
        }
      }
  };
}
