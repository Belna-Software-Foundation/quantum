/**
 * @file System/Kernel/Boot/Multiboot2Information.cpp
 * @brief Implements the reader for the boot information a Multiboot2 bootloader
 *        passes to the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Base/Utility.hpp>
#include <Boot/Multiboot2Information.hpp>
#include <Panic.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The header before the first tag: total size, then reserved.
     */
    struct InformationHeader {
        /**
         * @brief The size of the whole structure, in bytes.
         */
        UInt32 Length;

        /**
         * @brief Unused.
         */
        UInt32 Reserved;
    };

    /**
     * @brief The header of every tag.
     */
    struct TagHeader {
        /**
         * @brief What the tag holds.
         */
        UInt32 Type;

        /**
         * @brief The tag's size in bytes, header included, not padding.
         */
        UInt32 Length;
    };

    /**
     * @brief The header of the memory map tag.
     */
    struct MemoryMapTag {
        /**
         * @brief @ref MemoryMapTagType.
         */
        UInt32 Type;

        /**
         * @brief The tag's size in bytes, entries included.
         */
        UInt32 Length;

        /**
         * @brief The size of each entry, which may grow in later versions.
         */
        UInt32 EntryLength;

        /**
         * @brief The entry format's version (`0`).
         */
        UInt32 EntryVersion;
    };

    /**
     * @brief One region of the memory map.
     */
    struct MemoryMapEntry {
        /**
         * @brief The region's first byte.
         */
        UInt64 Base;

        /**
         * @brief The region's size in bytes.
         */
        UInt64 Length;

        /**
         * @brief What the region is; @ref AvailableMemoryType if usable.
         */
        UInt32 Type;

        /**
         * @brief Unused.
         */
        UInt32 Reserved;
    };

    /**
     * @brief The type of the tag that ends the list.
     */
    constexpr UInt32 EndTagType = 0;

    /**
     * @brief The type of the memory map tag.
     */
    constexpr UInt32 MemoryMapTagType = 6;

    /**
     * @brief The memory map type of memory free for the kernel to use.
     */
    constexpr UInt32 AvailableMemoryType = 1;

    /**
     * @brief Every tag starts on a multiple of this.
     */
    constexpr Size TagAlignment = 8;

    /**
     * @brief Reads a structure from boot information bytes.
     * @details Copies it out, so the bytes need not be aligned for it.
     * @tparam ValueType The structure to read.
     * @param bytes Its first byte.
     * @return A copy of the structure.
     */
    template<typename ValueType>
    ValueType ReadAt(const UInt8* bytes) {
      ValueType value;

      CopyMemory(&value, bytes, sizeof(ValueType));

      return value;
    }

    /**
     * @brief Adds every entry of a memory map tag to `map`.
     * @param tag The tag's first byte.
     * @param length The tag's size in bytes.
     * @param map The map to add the regions to.
     */
    void ReadMemoryMapTag(const UInt8* tag, Size length, BootMemoryMap& map) {
      MemoryMapTag header = ReadAt<MemoryMapTag>(tag);

      if (header.EntryLength < sizeof(MemoryMapEntry)) {
        Panic("Multiboot2Information: memory map entries are too short");
      } else {
        for (
          Size offset = sizeof(MemoryMapTag);
          offset + header.EntryLength <= length;
          offset += header.EntryLength
        ) {
          MemoryMapEntry entry = ReadAt<MemoryMapEntry>(tag + offset);
          BootMemoryMap::RegionType type = entry.Type == AvailableMemoryType
            ? BootMemoryMap::RegionType::Usable
            : BootMemoryMap::RegionType::Reserved;

          map.Add(entry.Base, entry.Length, type);
        }
      }
    }
  }

  Size Multiboot2Information::GetSize() const {
    return ReadAt<InformationHeader>(Start).Length;
  }

  void Multiboot2Information::ReadMemoryMap(BootMemoryMap& map) const {
    const UInt8* tag = Start + sizeof(InformationHeader);
    const UInt8* end = Start + GetSize();

    while (tag + sizeof(TagHeader) <= end) {
      TagHeader header = ReadAt<TagHeader>(tag);

      if (header.Type == EndTagType) {
        break;
      } else if (
        header.Length < sizeof(TagHeader) ||
        header.Length > Size(end - tag)
      ) {
        Panic("Multiboot2Information: a tag is malformed");
      } else if (header.Type == MemoryMapTagType) {
        ReadMemoryMapTag(tag, header.Length, map);

        return;
      } else {
        tag += (header.Length + TagAlignment - 1) & ~(TagAlignment - 1);
      }
    }

    Panic("Multiboot2Information: the bootloader passed no memory map");
  }
}
