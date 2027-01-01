/**
 * @file System/Kernel/Testing/Host/FileSystems/ArchiveBuilder.hpp
 * @brief Implements a builder for `tar` archives in memory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief Builds a `tar` archive in memory, the way `tar` lays it out.
   */
  class ArchiveBuilder {
    public:
      /**
       * @brief Where the size of the contents is in a header.
       */
      static constexpr Size SizeOffset = 124;

      /**
       * @brief Appends a file.
       * @param path Its path.
       * @param content Its contents.
       * @param prefix The start of a long path, which `ustar` keeps apart.
       */
      void AddFile(
        const std::string& path,
        const std::string& content,
        const std::string& prefix = ""
      ) {
        AddHeader(path, prefix, '0', content.size());

        Bytes.insert(Bytes.end(), content.begin(), content.end());
        Bytes.resize((Bytes.size() + 511) / 512 * 512, 0);
      }

      /**
       * @brief Appends a folder.
       * @param path Its path.
       */
      void AddFolder(const std::string& path) {
        AddHeader(path, "", '5', 0);
      }

      /**
       * @brief Appends a header.
       * @param path The path.
       * @param prefix The start of a long path.
       * @param type The type.
       * @param size The size of the contents.
       */
      void AddHeader(
        const std::string& path,
        const std::string& prefix,
        char type,
        Size size
      ) {
        LastHeader = Bytes.size();
        Bytes.resize(LastHeader + 512, 0);

        char* header = reinterpret_cast<char*>(Bytes.data() + LastHeader);

        std::memcpy(header, path.data(), path.size());
        std::snprintf(header + 100, 8, "%07o", 0644u);
        std::snprintf(
          header + SizeOffset,
          12,
          "%011llo",
          static_cast<unsigned long long>(size)
        );
        header[156] = type;
        std::memcpy(header + 257, IsGNU ? "ustar  " : "ustar\00000", 8);
        std::memcpy(header + 345, prefix.data(), prefix.size());

        UpdateChecksum();
      }

      /**
       * @brief Writes the checksum of the last header, after a change to it.
       */
      void UpdateChecksum() {
        char* header = reinterpret_cast<char*>(Bytes.data() + LastHeader);
        unsigned int sum = 0;

        std::memset(header + 148, ' ', 8);

        for (Size index = 0; index < 512; ++index) {
          sum += Bytes[LastHeader + index];
        }

        std::snprintf(header + 148, 8, "%06o", sum);
      }

      /**
       * @brief Appends the end of the archive.
       */
      void Finish() {
        Bytes.resize(Bytes.size() + 1024, 0);
      }

      /**
       * @brief The archive so far.
       */
      std::vector<UInt8> Bytes;

      /**
       * @brief Where the last header is in @ref Bytes.
       */
      Size LastHeader = 0;

      /**
       * @brief Whether to write GNU `tar`'s format instead of `ustar`.
       */
      bool IsGNU = false;
  };
}
