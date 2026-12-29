/**
 * @file System/Kernel/Boot/Multiboot2Information.hpp
 * @brief Declares the reader for the boot information a Multiboot2 bootloader
 *        passes to the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Memory/BootMemoryMap.hpp>

namespace Kernel {
  /**
   * @brief Reads the boot information structure a Multiboot2 bootloader
   *        passes to the kernel.
   * @details The structure is a size, then a list of tags. Only the tags the
   *          kernel uses so far are read: the memory map.
   */
  class Multiboot2Information {
    public:
      /**
       * @brief The value a Multiboot2 bootloader leaves in `EAX` when it
       *        enters the kernel.
       */
      static constexpr UInt32 BootloaderMagic = 0x36D7'6289;

      /**
       * @brief Reads the structure at `start`.
       * @param start The structure's first byte; 8-byte aligned, as the
       *              bootloader places it.
       */
      explicit Multiboot2Information(const void* start)
        : Start(static_cast<const UInt8*>(start)) {}

      /**
       * @brief Returns the size of the whole structure.
       * @return Its size in bytes, tags included.
       */
      [[nodiscard]] Size GetSize() const;

      /**
       * @brief Adds every region of the bootloader's memory map to `map`.
       * @details
       *   Regions the bootloader calls available become
       *   @ref BootMemoryMap::RegionType::Usable; all others become
       *   @ref BootMemoryMap::RegionType::Reserved. Panics if there is no
       *   memory map or a tag is malformed.
       * @param map The map to add the regions to.
       */
      void ReadMemoryMap(BootMemoryMap& map) const;

    private:
      /**
       * @brief The structure's first byte.
       */
      const UInt8* Start;
  };
}
