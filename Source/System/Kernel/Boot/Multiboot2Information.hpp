/**
 * @file System/Kernel/Boot/Multiboot2Information.hpp
 * @brief Declares the reader for the boot information a Multiboot2 bootloader
 *        passes to the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/BootMemoryMap.hpp>
#include <Memory/Types.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Reads the boot information structure a Multiboot2 bootloader
   *        passes to the kernel.
   * @details
   *   The structure is a size, then a list of tags. Only the tags the kernel
   *   uses so far are read: the kernel's options, the memory map and the
   *   modules.
   */
  class Multiboot2Information {
    public:
      /**
       * @brief The value a Multiboot2 bootloader leaves in `EAX` when it
       *        enters the kernel.
       */
      static constexpr UInt32 BootloaderMagic = 0x36D7'6289;

      /**
       * @brief A file that the bootloader loaded together with the kernel.
       */
      struct Module {
          /**
           * @brief The physical address of the first byte.
           */
          PhysicalAddress Start;

          /**
           * @brief The size in bytes.
           */
          Size Length = 0;
      };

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
       * @brief Returns what the bootloader's configuration has after the name
       *        of the kernel's file.
       * @details Panics if a tag is malformed. See @ref BootOptions for what
       *          the kernel makes of it.
       * @return The text, which is part of the structure. Empty if there is
       *         none.
       */
      [[nodiscard]] StringView GetOptions() const;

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

      /**
       * @brief Finds a module by the name it has in the bootloader's
       *        configuration.
       * @details Its memory is not reserved in the memory map. Panics if a tag
       *          is malformed.
       * @param name The name.
       * @return The module, or @ref Error::NotFound if there is none with that
       *         name.
       */
      [[nodiscard]] Result<Module> FindModule(StringView name) const;

    private:
      /**
       * @brief The structure's first byte.
       */
      const UInt8* Start;

      /**
       * @brief Finds the next tag of a type.
       * @details Panics if a tag on the way is malformed.
       * @param type The type.
       * @param previous The tag to start after, or `nullptr` to start with the
       *                 first one.
       * @return The tag's first byte, or `nullptr` if there are no more.
       */
      [[nodiscard]] const UInt8* FindTag(
        UInt32 type,
        const UInt8* previous
      ) const;
  };
}
