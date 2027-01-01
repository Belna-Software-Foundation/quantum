/**
 * @file System/Kernel/Boot/Multiboot2Information.cpp
 * @brief Implements the reader for the boot information a Multiboot2 bootloader
 *        passes to the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Boot/Multiboot2Information.hpp>
#include <Panic.hpp>
#include <Utility.hpp>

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
     * @brief The start of a module's tag. The module's name follows it, as
     *        null-terminated text.
     */
    struct ModuleTag {
        /**
         * @brief @ref ModuleTagType.
         */
        UInt32 Type;

        /**
         * @brief The tag's size in bytes, name included.
         */
        UInt32 Length;

        /**
         * @brief The physical address of the module's first byte.
         */
        UInt32 Start;

        /**
         * @brief One past the physical address of its last byte.
         */
        UInt32 End;
    };

    /**
     * @brief The type of the tag that ends the list.
     */
    constexpr UInt32 EndTagType = 0;

    /**
     * @brief The type of the tag with the kernel's options, as null-terminated
     *        text.
     */
    constexpr UInt32 OptionsTagType = 1;

    /**
     * @brief The type of a module's tag. There is one for each module.
     */
    constexpr UInt32 ModuleTagType = 3;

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
     * @brief Returns the null-terminated text at the end of a tag.
     * @param tag The tag's first byte.
     * @param offset Where in the tag the text starts, not past the tag's end.
     * @return The text, up to the end of the tag if no null character ends it.
     */
    StringView GetText(const UInt8* tag, Size offset) {
      StringView text(
        reinterpret_cast<const char*>(tag + offset),
        ReadAt<TagHeader>(tag).Length - offset
      );

      return text.GetFirst(text.Find('\0'));
    }

    /**
     * @brief Returns where the tag after a tag starts.
     * @param tag The tag's first byte.
     * @return The end of the tag, with its padding.
     */
    const UInt8* GetTagEnd(const UInt8* tag) {
      Size length = ReadAt<TagHeader>(tag).Length;

      return tag + ((length + TagAlignment - 1) & ~(TagAlignment - 1));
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

  StringView Multiboot2Information::GetOptions() const {
    const UInt8* tag = FindTag(OptionsTagType, nullptr);

    return tag == nullptr ? StringView() : GetText(tag, sizeof(TagHeader));
  }

  void Multiboot2Information::ReadMemoryMap(BootMemoryMap& map) const {
    const UInt8* tag = FindTag(MemoryMapTagType, nullptr);

    if (tag == nullptr) {
      Panic("Multiboot2Information: the bootloader passed no memory map");
    } else {
      ReadMemoryMapTag(tag, ReadAt<TagHeader>(tag).Length, map);
    }
  }

  Result<Multiboot2Information::Module> Multiboot2Information::FindModule(
    StringView name
  ) const {
    const UInt8* tag = FindTag(ModuleTagType, nullptr);

    while (tag != nullptr) {
      if (ReadAt<TagHeader>(tag).Length < sizeof(ModuleTag)) {
        Panic("Multiboot2Information: a module's tag is too short");
      } else {
        ModuleTag header = ReadAt<ModuleTag>(tag);

        if (header.End < header.Start) {
          Panic("Multiboot2Information: a module ends before it starts");
        } else if (GetText(tag, sizeof(ModuleTag)) == name) {
          return Result<Module>::Success(
            {
              .Start = PhysicalAddress(header.Start),
              .Length = header.End - header.Start
            }
          );
        } else {
          tag = FindTag(ModuleTagType, tag);
        }
      }
    }

    return Result<Module>::Failure(Error::NotFound);
  }

  const UInt8* Multiboot2Information::FindTag(
    UInt32 type,
    const UInt8* previous
  ) const {
    const UInt8* tag = previous == nullptr
      ? Start + sizeof(InformationHeader)
      : GetTagEnd(previous);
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
      } else if (header.Type == type) {
        return tag;
      } else {
        tag = GetTagEnd(tag);
      }
    }

    return nullptr;
  }
}
