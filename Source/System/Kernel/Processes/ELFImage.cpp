/**
 * @file System/Kernel/Processes/ELFImage.cpp
 * @brief Implements the reader for program files, which are in the ELF format.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Processes/ELFImage.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The start of the file.
     */
    struct FileHeader {
        /**
         * @brief Always @ref Signature.
         */
        UInt32 Signature;

        /**
         * @brief The size of addresses in the file; see @ref Class32Bit.
         */
        UInt8 Class;

        /**
         * @brief The order of the bytes in numbers; see @ref LittleEndian.
         */
        UInt8 ByteOrder;

        /**
         * @brief The version of the format, always 1.
         */
        UInt8 FormatVersion;

        /**
         * @brief What the system must provide. Not used.
         */
        UInt8 Interface[9];

        /**
         * @brief What kind of file it is; see @ref PositionIndependentType.
         */
        UInt16 Type;

        /**
         * @brief The processor the program is for.
         */
        UInt16 Machine;

        /**
         * @brief The version of the format again.
         */
        UInt32 Version;

        /**
         * @brief The address of the first instruction.
         */
        UInt32 EntryPoint;

        /**
         * @brief Where the list of segments is in the file.
         */
        UInt32 SegmentsOffset;

        /**
         * @brief Where the list of sections is, which only tools need.
         */
        UInt32 SectionsOffset;

        /**
         * @brief Flags for the processor. Not used.
         */
        UInt32 Flags;

        /**
         * @brief The size of this header.
         */
        UInt16 HeaderSize;

        /**
         * @brief The size of each entry in the list of segments.
         */
        UInt16 SegmentEntrySize;

        /**
         * @brief The number of entries in the list of segments.
         */
        UInt16 SegmentEntryCount;

        /**
         * @brief More about the sections.
         */
        UInt16 Sections[3];
    };

    static_assert(sizeof(FileHeader) == 52);

    /**
     * @brief An entry in the list of segments.
     */
    struct SegmentEntry {
        /**
         * @brief What the entry is about; see @ref LoadedSegment.
         */
        UInt32 Type;

        /**
         * @brief Where the contents start in the file.
         */
        UInt32 Offset;

        /**
         * @brief Where the segment starts in memory.
         */
        UInt32 Address;

        /**
         * @brief A physical address, which means nothing for a program.
         */
        UInt32 PhysicalAddress;

        /**
         * @brief The number of bytes in the file.
         */
        UInt32 FileSize;

        /**
         * @brief The number of bytes in memory.
         */
        UInt32 MemorySize;

        /**
         * @brief What the program may do with it; see @ref WritableFlag.
         */
        UInt32 Flags;

        /**
         * @brief How the address must be aligned. Not used, since segments
         *        keep their distances and the first page is aligned.
         */
        UInt32 Alignment;
    };

    static_assert(sizeof(SegmentEntry) == 32);

    /**
     * @brief What every ELF file starts with: the byte `0x7F`, then `ELF`.
     */
    constexpr UInt32 Signature = 0x464C'457F;

    /**
     * @brief The class of files with 32-bit addresses.
     */
    constexpr UInt8 Class32Bit = 1;

    /**
     * @brief The byte order with the lowest byte first.
     */
    constexpr UInt8 LittleEndian = 1;

    /**
     * @brief The only version of the format.
     */
    constexpr UInt8 CurrentVersion = 1;

    /**
     * @brief The type of a file that works at any address.
     */
    constexpr UInt16 PositionIndependentType = 3;

    /**
     * @brief The type of an entry about a part that has to be in memory.
     */
    constexpr UInt32 LoadedSegment = 1;

    /**
     * @brief The type of an entry with the name of another program, which has
     *        to load this one.
     */
    constexpr UInt32 InterpreterSegment = 3;

    /**
     * @brief The type of an entry about data that each thread has a copy of.
     */
    constexpr UInt32 ThreadLocalSegment = 7;

    /**
     * @brief The flag of a segment that the program may write to.
     */
    constexpr UInt32 WritableFlag = 1 << 1;

    /**
     * @brief How many bytes of a segment are copied at a time. They are on the
     *        thread's kernel stack.
     */
    constexpr Size CopySize = 1024;
  }

  Result<void> ELFImage::ReadHeaders() {
    FileHeader header;
    Result<void> read = ReadPart(0, &header, sizeof(header));

    if (!read) {
      return read;
    } else if (header.Signature != Signature) {
      return Result<void>::Failure(Error::InvalidArgument);
    } else if (
      header.Class != Class32Bit ||
      header.ByteOrder != LittleEndian ||
      header.FormatVersion != CurrentVersion ||
      header.Type != PositionIndependentType ||
      header.Machine != Arch::ELFMachine ||
      header.SegmentEntrySize != sizeof(SegmentEntry)
    ) {
      return Result<void>::Failure(Error::NotSupported);
    } else {
      EntryPoint = header.EntryPoint;

      for (Size index = 0; index < header.SegmentEntryCount; ++index) {
        SegmentEntry entry;

        read = ReadPart(
          UInt64(header.SegmentsOffset) + index * sizeof(entry),
          &entry,
          sizeof(entry)
        );

        if (!read) {
          return read;
        } else if (
          entry.Type == InterpreterSegment ||
          entry.Type == ThreadLocalSegment
        ) {
          return Result<void>::Failure(Error::NotSupported);
        } else if (entry.Type == LoadedSegment && entry.MemorySize > 0) {
          Result<void> added = AddSegment(
            {
              .Offset = entry.Offset,
              .FileSize = entry.FileSize,
              .Address = entry.Address,
              .MemorySize = entry.MemorySize,
              .IsWritable = (entry.Flags & WritableFlag) != 0
            }
          );

          if (!added) {
            return added;
          }
        }
      }

      // The entry point is not checked: a wrong one only makes the program
      // fault.
      return SegmentCount > 0
        ? Result<void>::Success()
        : Result<void>::Failure(Error::InvalidArgument);
    }
  }

  Result<VirtualAddress> ELFImage::LoadInto(UserAddressSpace& memory) {
    if (SegmentCount == 0) {
      return Result<VirtualAddress>::Failure(Error::InvalidArgument);
    } else {
      UInt32 start = Segments[0].GetPageStart();
      UInt64 size = Segments[SegmentCount - 1].GetEnd() - start;

      // One allocation for all segments keeps their distances.
      Result<VirtualAddress> image = size > ~UInt32(0)
        ? Result<VirtualAddress>::Failure(Error::OutOfMemory)
        : memory.Allocate(static_cast<Size>(size));

      if (!image) {
        return image;
      } else {
        for (Size index = 0; index < SegmentCount; ++index) {
          const Segment& segment = Segments[index];
          Result<void> loaded = LoadSegment(
            memory,
            image.GetValue() + (segment.Address - start),
            segment
          );

          if (!loaded) {
            return Result<VirtualAddress>::Failure(loaded.GetError());
          }
        }

        return Result<VirtualAddress>::Success(
          image.GetValue() + (EntryPoint - start)
        );
      }
    }
  }

  Result<void> ELFImage::ReadPart(
    UInt64 offset,
    void* destination,
    Size size
  ) {
    Result<Size> read = File.Read(offset, destination, size);

    if (!read) {
      return Result<void>::Failure(read.GetError());
    } else {
      return read.GetValue() == size
        ? Result<void>::Success()
        : Result<void>::Failure(Error::InvalidArgument);
    }
  }

  Result<void> ELFImage::AddSegment(const Segment& segment) {
    bool isAfterOthers =
      SegmentCount == 0 ||
      Segments[SegmentCount - 1].GetEnd() <= segment.GetPageStart();

    if (
      SegmentCount == MaximumSegments ||
      segment.FileSize > segment.MemorySize ||
      segment.GetEnd() > ~UInt32(0) ||
      !isAfterOthers
    ) {
      return Result<void>::Failure(Error::InvalidArgument);
    } else {
      Segments[SegmentCount] = segment;
      ++SegmentCount;

      return Result<void>::Success();
    }
  }

  Result<void> ELFImage::LoadSegment(
    UserAddressSpace& memory,
    VirtualAddress address,
    const Segment& segment
  ) {
    UInt8 bytes[CopySize];
    Size done = 0;

    while (done < segment.FileSize) {
      Size left = segment.FileSize - done;
      Size count = left < CopySize ? left : CopySize;
      Result<void> read =
        ReadPart(UInt64(segment.Offset) + done, bytes, count);
      Result<void> copied = read
        ? memory.CopyTo(address + done, bytes, count)
        : read;

      if (!copied) {
        return copied;
      } else {
        done += count;
      }
    }

    VirtualAddress start = address.AlignDown(PageSize);
    Size size = Size(address - start) + segment.MemorySize;

    return segment.IsWritable
      ? Result<void>::Success()
      : memory.MakeReadOnly(start, GetPageCount(size));
  }
}
