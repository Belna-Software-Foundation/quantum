/**
 * @file System/Kernel/Testing/Host/Processes/ProgramBuilder.hpp
 * @brief Implements a builder for program files in memory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <vector>

#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief Builds an ELF file with a program in memory, the way a linker
   *        writes it.
   * @details The numbers are written byte by byte at the offsets from the ELF
   *          specification, so the tests don't rely on the kernel's own
   *          description of the format.
   */
  class ProgramBuilder {
    public:
      /**
       * @brief The size of the header at the start of the file.
       */
      static constexpr Size HeaderSize = 52;

      /**
       * @brief The size of an entry in the list of segments, which follows the
       *        header.
       */
      static constexpr Size EntrySize = 32;

      /**
       * @brief An entry in the list of segments.
       */
      struct Segment {
          /**
           * @brief Where it starts in memory.
           */
          UInt32 Address = 0;

          /**
           * @brief Its contents in the file.
           */
          std::vector<UInt8> Content;

          /**
           * @brief The number of bytes in memory.
           */
          UInt32 MemorySize = 0;

          /**
           * @brief What the program may do: 1 to run it, 2 to write to it and 4
           *        to read it, added up.
           */
          UInt32 Flags = 5;

          /**
           * @brief The type; 1 for one that is loaded.
           */
          UInt32 Type = 1;
      };

      /**
       * @brief The segments.
       */
      std::vector<Segment> Segments;

      /**
       * @brief The address of the first instruction.
       */
      UInt32 EntryPoint = 0;

      /**
       * @brief Builds the file.
       * @return Its contents.
       */
      [[nodiscard]] std::vector<UInt8> Build() const {
        std::vector<UInt8> file = {
          0x7F, 'E', 'L', 'F', 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0
        };

        file.resize(HeaderSize + Segments.size() * EntrySize, 0);

        Put(file, 16, 3, 2);
        Put(file, 18, 3, 2);
        Put(file, 20, 1, 4);
        Put(file, 24, EntryPoint, 4);
        Put(file, 28, HeaderSize, 4);
        Put(file, 40, HeaderSize, 2);
        Put(file, 42, EntrySize, 2);
        Put(file, 44, static_cast<UInt32>(Segments.size()), 2);

        for (Size index = 0; index < Segments.size(); ++index) {
          const Segment& segment = Segments[index];
          Size entry = HeaderSize + index * EntrySize;

          Put(file, entry, segment.Type, 4);
          Put(file, entry + 4, static_cast<UInt32>(file.size()), 4);
          Put(file, entry + 8, segment.Address, 4);
          Put(file, entry + 16, static_cast<UInt32>(segment.Content.size()), 4);
          Put(file, entry + 20, segment.MemorySize, 4);
          Put(file, entry + 24, segment.Flags, 4);

          file.insert(
            file.end(),
            segment.Content.begin(),
            segment.Content.end()
          );
        }

        return file;
      }

      /**
       * @brief Writes a number to a file.
       * @param file The file's contents.
       * @param offset Where to write it.
       * @param value The number.
       * @param size Its size in bytes.
       */
      static void Put(
        std::vector<UInt8>& file,
        Size offset,
        UInt32 value,
        Size size
      ) {
        for (Size index = 0; index < size; ++index) {
          file[offset + index] = static_cast<UInt8>(value >> (8 * index));
        }
      }
  };
}
