/**
 * @file System/Kernel/Testing/Host/FileSystems/MemoryFile.hpp
 * @brief Implements a file for tests, whose contents are in memory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <cstring>
#include <utility>
#include <vector>

#include <FileSystems/INode.hpp>
#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief A file whose contents are in memory, and which is in no folder.
   */
  class MemoryFile final : public INode {
    public:
      /**
       * @brief Creates the file.
       * @param bytes Its contents.
       */
      explicit MemoryFile(std::vector<UInt8> bytes) : Bytes(std::move(bytes)) {}

      [[nodiscard]] NodeType GetType() const override {
        return NodeType::File;
      }

      [[nodiscard]] StringView GetName() const override {
        return "Test";
      }

      [[nodiscard]] UInt64 GetSize() const override {
        return Bytes.size();
      }

      [[nodiscard]] Result<Size> Read(
        UInt64 offset,
        void* destination,
        Size size
      ) override {
        if (offset >= Bytes.size()) {
          return Result<Size>::Success(0);
        } else {
          Size start = static_cast<Size>(offset);
          Size left = Bytes.size() - start;
          Size count = size < left ? size : left;

          std::memcpy(destination, Bytes.data() + start, count);

          return Result<Size>::Success(count);
        }
      }

      [[nodiscard]] Result<INode*> FindChild(StringView) override {
        return Result<INode*>::Failure(Error::NotFound);
      }

      [[nodiscard]] Result<INode*> GetChild(Size) override {
        return Result<INode*>::Failure(Error::NotFound);
      }

      /**
       * @brief The contents.
       */
      std::vector<UInt8> Bytes;
  };
}
