/**
 * @file System/Kernel/Testing/Host/Boot/Multiboot2InformationTests.cpp
 * @brief Implements tests for @ref Kernel::Multiboot2Information.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <cstring>
#include <string>
#include <vector>

#include <Boot/Multiboot2Information.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  using RegionType = BootMemoryMap::RegionType;

  /**
   * @brief The memory map type of memory free for the kernel to use.
   */
  constexpr UInt32 Available = 1;

  /**
   * @brief A memory map type of memory the kernel must not use.
   */
  constexpr UInt32 AcpiReclaimable = 3;

  /**
   * @brief One memory map entry, as the bootloader writes it.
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
       * @brief What the region is.
       */
      UInt32 Type;

      /**
       * @brief Unused.
       */
      UInt32 Reserved;
  };

  /**
   * @brief Builds a Multiboot2 boot information structure in memory, the way
   *        a bootloader lays it out.
   */
  class InformationBuilder {
    public:
      /**
       * @brief Starts a structure with just its header.
       */
      InformationBuilder() {
        Append32(0);
        Append32(0);
      }

      /**
       * @brief Appends a tag with no content but its header.
       * @param type The tag's type.
       * @param length
       *   The tag's size to record, header included; may be too small to be
       *   valid.
       */
      void AddTag(UInt32 type, UInt32 length) {
        Append32(type);
        Append32(length);

        Bytes.resize(Bytes.size() + (length > 8 ? length - 8 : 0), 0);

        Pad();
      }

      /**
       * @brief Appends a memory map tag.
       * @param entries The regions.
       * @param entryLength
       *   The size to record for each entry. Longer entries are padded with
       *   zeros; shorter ones are cut off.
       */
      void AddMemoryMap(
        const std::vector<MemoryMapEntry>& entries,
        UInt32 entryLength = sizeof(MemoryMapEntry)
      ) {
        Append32(6);
        Append32(16 + entryLength * static_cast<UInt32>(entries.size()));
        Append32(entryLength);
        Append32(0);

        for (const MemoryMapEntry& entry : entries) {
          Size offset = Bytes.size();

          Bytes.resize(offset + entryLength, 0);
          std::memcpy(
            Bytes.data() + offset,
            &entry,
            entryLength < sizeof(entry) ? entryLength : sizeof(entry)
          );
        }

        Pad();
      }

      /**
       * @brief Appends the tag of a module.
       * @param start The physical address of its first byte.
       * @param end One past the physical address of its last byte.
       * @param name Its name.
       */
      void AddModule(UInt32 start, UInt32 end, const std::string& name) {
        Append32(3);
        Append32(static_cast<UInt32>(16 + name.size() + 1));
        Append32(start);
        Append32(end);

        Bytes.insert(Bytes.end(), name.begin(), name.end());
        Bytes.push_back(0);

        Pad();
      }

      /**
       * @brief Appends the tag of the kernel's options.
       * @param options The options.
       */
      void AddOptions(const std::string& options) {
        Append32(1);
        Append32(static_cast<UInt32>(8 + options.size() + 1));

        Bytes.insert(Bytes.end(), options.begin(), options.end());
        Bytes.push_back(0);

        Pad();
      }

      /**
       * @brief Ends the structure and returns its bytes.
       * @return The structure, 8-byte aligned.
       */
      const UInt8* Finish() {
        AddTag(0, 8);

        UInt32 length = static_cast<UInt32>(Bytes.size());

        std::memcpy(Bytes.data(), &length, sizeof(length));

        Aligned.assign((Bytes.size() + 7) / 8, 0);
        std::memcpy(Aligned.data(), Bytes.data(), Bytes.size());

        return reinterpret_cast<const UInt8*>(Aligned.data());
      }

    private:
      /**
       * @brief The structure so far.
       */
      std::vector<UInt8> Bytes;

      /**
       * @brief The finished structure, in 8-byte aligned storage.
       */
      std::vector<UInt64> Aligned;

      /**
       * @brief Appends a 32-bit value.
       * @param value The value.
       */
      void Append32(UInt32 value) {
        Size offset = Bytes.size();

        Bytes.resize(offset + sizeof(value));
        std::memcpy(Bytes.data() + offset, &value, sizeof(value));
      }

      /**
       * @brief Pads the structure to the next 8-byte boundary.
       */
      void Pad() {
        Bytes.resize((Bytes.size() + 7) & ~Size(7), 0);
      }
  };
}

TEST(Multiboot2InformationReportsItsSize) {
  InformationBuilder builder;

  builder.AddTag(1, 12);

  Multiboot2Information information(builder.Finish());

  Expect(information.GetSize() == 8 + 16 + 8);
}

TEST(Multiboot2InformationReadsTheMemoryMap) {
  InformationBuilder builder;

  builder.AddMemoryMap(
    {
      {0, 0x9'F000, Available, 0},
      {0x9'F000, 0x1000, 2, 0},
      {0x10'0000, 0x7EE'0000, Available, 0},
      {0x7FE'0000, 0x2'0000, AcpiReclaimable, 0}
    }
  );

  Multiboot2Information information(builder.Finish());
  BootMemoryMap map;

  information.ReadMemoryMap(map);

  Expect(map.RegionCount == 4);
  Expect(map.Regions[0].Base == 0);
  Expect(map.Regions[0].Length == 0x9'F000);
  Expect(map.Regions[0].Type == RegionType::Usable);
  Expect(map.Regions[1].Type == RegionType::Reserved);
  Expect(map.Regions[2].Base == 0x10'0000);
  Expect(map.Regions[2].Length == 0x7EE'0000);
  Expect(map.Regions[2].Type == RegionType::Usable);
  Expect(map.Regions[3].Type == RegionType::Reserved);
}

TEST(Multiboot2InformationKeepsRegionsAbove4GiB) {
  InformationBuilder builder;

  builder.AddMemoryMap({{0x1'0000'0000, 0x4000'0000, Available, 0}});

  Multiboot2Information information(builder.Finish());
  BootMemoryMap map;

  information.ReadMemoryMap(map);

  Expect(map.RegionCount == 1);
  Expect(map.Regions[0].Base == 0x1'0000'0000);
}

TEST(Multiboot2InformationSkipsOtherTags) {
  InformationBuilder builder;

  // Odd lengths, so the next tag starts after padding.
  builder.AddTag(1, 13);
  builder.AddTag(2, 21);
  builder.AddMemoryMap({{0x10'0000, 0x10'0000, Available, 0}});

  Multiboot2Information information(builder.Finish());
  BootMemoryMap map;

  information.ReadMemoryMap(map);

  Expect(map.RegionCount == 1);
  Expect(map.Regions[0].Base == 0x10'0000);
}

TEST(Multiboot2InformationHonorsLongerEntries) {
  InformationBuilder builder;

  builder.AddMemoryMap(
    {
      {0x10'0000, 0x1000, Available, 0},
      {0x20'0000, 0x2000, Available, 0}
    },
    sizeof(MemoryMapEntry) + 8
  );

  Multiboot2Information information(builder.Finish());
  BootMemoryMap map;

  information.ReadMemoryMap(map);

  Expect(map.RegionCount == 2);
  Expect(map.Regions[1].Base == 0x20'0000);
  Expect(map.Regions[1].Length == 0x2000);
}

TEST(Multiboot2InformationPanicsWithoutAMemoryMap) {
  InformationBuilder builder;

  builder.AddTag(1, 16);

  Multiboot2Information information(builder.Finish());
  BootMemoryMap map;

  ExpectPanic(information.ReadMemoryMap(map));
}

TEST(Multiboot2InformationPanicsOnMalformedTags) {
  InformationBuilder tooShort;
  InformationBuilder shortEntries;

  tooShort.AddTag(1, 4);
  shortEntries.AddMemoryMap({{0, 0x1000, Available, 0}}, 16);

  Multiboot2Information tooShortInformation(tooShort.Finish());
  Multiboot2Information shortEntriesInformation(shortEntries.Finish());
  BootMemoryMap map;

  ExpectPanic(tooShortInformation.ReadMemoryMap(map));
  ExpectPanic(shortEntriesInformation.ReadMemoryMap(map));
}

TEST(Multiboot2InformationReturnsTheOptions) {
  InformationBuilder none;
  InformationBuilder empty;
  InformationBuilder some;

  // A tag with no room for even the null character.
  empty.AddTag(1, 8);
  some.AddMemoryMap({{0x10'0000, 0x10'0000, Available, 0}});
  some.AddOptions("FirstProgram=/Programs/Hello");

  Expect(Multiboot2Information(none.Finish()).GetOptions().IsEmpty());
  Expect(Multiboot2Information(empty.Finish()).GetOptions().IsEmpty());
  Expect(
    Multiboot2Information(some.Finish()).GetOptions() ==
    "FirstProgram=/Programs/Hello"
  );
}

TEST(Multiboot2InformationFindsModulesByName) {
  InformationBuilder builder;

  builder.AddModule(0x10'0000, 0x10'0800, "Other");
  builder.AddMemoryMap({{0x10'0000, 0x10'0000, Available, 0}});
  builder.AddModule(0x20'0000, 0x20'1234, "Files");
  builder.AddModule(0x30'0000, 0x30'0000, "Files and more");

  Multiboot2Information information(builder.Finish());
  Result<Multiboot2Information::Module> files =
    information.FindModule("Files");
  Result<Multiboot2Information::Module> empty =
    information.FindModule("Files and more");

  Assert(files.HasValue());
  Assert(empty.HasValue());
  Expect(files.GetValue().Start == PhysicalAddress(0x20'0000));
  Expect(files.GetValue().Length == 0x1234);
  Expect(empty.GetValue().Length == 0);
  Expect(information.FindModule("File").GetError() == Error::NotFound);
  Expect(information.FindModule("").GetError() == Error::NotFound);
}

TEST(Multiboot2InformationPanicsOnMalformedModules) {
  InformationBuilder tooShort;
  InformationBuilder backwards;

  tooShort.AddTag(3, 12);
  backwards.AddModule(0x2000, 0x1000, "Files");

  Multiboot2Information tooShortInformation(tooShort.Finish());
  Multiboot2Information backwardsInformation(backwards.Finish());

  ExpectPanic(static_cast<void>(tooShortInformation.FindModule("Files")));
  ExpectPanic(static_cast<void>(backwardsInformation.FindModule("Files")));
}
