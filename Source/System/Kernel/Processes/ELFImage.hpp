/**
 * @file System/Kernel/Processes/ELFImage.hpp
 * @brief Declares the reader for program files, which are in the ELF format.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <FileSystems/INode.hpp>
#include <Memory/Types.hpp>
#include <Memory/UserAddressSpace.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A program in a file, in the ELF format that linkers write.
   * @details
   *   Such a file has a list of segments: parts of the file that have to be in
   *   memory, at certain distances from each other. This class reads the list
   *   and copies the segments.
   *
   *   The program must work at any address, since the kernel chooses where it
   *   goes. It adjusts the addresses in its own data itself when it starts, so
   *   nothing here has to (a "static position-independent executable"). It
   *   can't need other files, such as shared libraries.
   *
   *   Nothing in the file is trusted: whatever it says, the worst outcome is
   *   an error, or a program that faults.
   */
  class ELFImage {
    public:
      /**
       * @brief The most segments a program can have.
       */
      static constexpr Size MaximumSegments = 16;

      /**
       * @brief Creates the reader, without reading anything.
       * @param file The file, which must exist for as long as this object.
       */
      explicit ELFImage(INode& file) : File(file) {}

      /**
       * @brief Reads what the file says about its segments, and checks it.
       * @details Call once, before @ref LoadInto.
       * @return
       *   Success; @ref Error::InvalidArgument if the file is not a program or
       *   is damaged, @ref Error::NotSupported if it is a program that can't
       *   run here: for another processor, for a fixed address or in need of
       *   other files. Other errors are those of @ref INode::Read.
       */
      [[nodiscard]] Result<void> ReadHeaders();

      /**
       * @brief Copies the program to an address space.
       * @details The program can't write to its code and its constant data
       *          there. After an error, some memory may stay allocated until
       *          the address space is destroyed.
       * @param memory The address space.
       * @return
       *   The address of the first instruction; @ref Error::OutOfMemory if
       *   there is not enough memory, @ref Error::InvalidArgument if the file
       *   ends too early.
       */
      [[nodiscard]] Result<VirtualAddress> LoadInto(
        UserAddressSpace& memory
      );

    private:
      /**
       * @brief A part of the program that has to be in memory.
       */
      struct Segment {
          /**
           * @brief Where its contents start in the file.
           */
          UInt32 Offset = 0;

          /**
           * @brief The number of bytes in the file.
           */
          UInt32 FileSize = 0;

          /**
           * @brief Where it starts in memory, if the program were at address 0.
           */
          UInt32 Address = 0;

          /**
           * @brief The number of bytes in memory. Those that are not in the
           *        file are 0.
           */
          UInt32 MemorySize = 0;

          /**
           * @brief Whether the program may write to it.
           */
          bool IsWritable = false;

          /**
           * @brief Returns the address of its first page.
           * @return @ref Address, rounded down.
           */
          [[nodiscard]] UInt32 GetPageStart() const {
            return Address & ~static_cast<UInt32>(PageSize - 1);
          }

          /**
           * @brief Returns where it ends in memory.
           * @return One past the address of its last byte.
           */
          [[nodiscard]] UInt64 GetEnd() const {
            return UInt64(Address) + MemorySize;
          }
      };

      /**
       * @brief The file.
       */
      INode& File;

      /**
       * @brief The segments, by address. No two are on the same page.
       */
      Segment Segments[MaximumSegments];

      /**
       * @brief The number of segments.
       */
      Size SegmentCount = 0;

      /**
       * @brief The address of the first instruction, if the program were at
       *        address 0.
       */
      UInt32 EntryPoint = 0;

      /**
       * @brief Reads a part of the file that must be there.
       * @param offset Where it starts.
       * @param destination Where to store it.
       * @param size The number of bytes.
       * @return Success, @ref Error::InvalidArgument if the file ends before
       *         that, or an error from @ref INode::Read.
       */
      [[nodiscard]] Result<void> ReadPart(
        UInt64 offset,
        void* destination,
        Size size
      );

      /**
       * @brief Checks a segment, and puts it after the others.
       * @param segment The segment.
       * @return Success, or @ref Error::InvalidArgument if it does not make
       *         sense there, or there are too many.
       */
      [[nodiscard]] Result<void> AddSegment(const Segment& segment);

      /**
       * @brief Copies a segment to memory that is allocated and still writable.
       * @param memory The address space.
       * @param address Where the segment starts.
       * @param segment The segment.
       * @return Success, or an error as for @ref LoadInto.
       */
      [[nodiscard]] Result<void> LoadSegment(
        UserAddressSpace& memory,
        VirtualAddress address,
        const Segment& segment
      );
  };
}
