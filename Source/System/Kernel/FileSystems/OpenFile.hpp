/**
 * @file System/Kernel/FileSystems/OpenFile.hpp
 * @brief Declares the kernel object that lets a program read a file.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <FileSystems/INode.hpp>
#include <Processes/KernelObject.hpp>
#include <Result.hpp>
#include <Sync/Mutex.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A file that is being read from start to end.
   * @details Each one has its own position in the file, so the same file can be
   *          open several times. Created by @ref FileTree::Open.
   */
  class OpenFile final : public KernelObject {
    public:
      /**
       * @brief Starts at the beginning of a file.
       * @param file The file.
       */
      explicit OpenFile(INode& file) : File(file) {}

      /**
       * @brief Reads the next bytes of the file.
       * @param destination Where to store them.
       * @param size The most bytes to read.
       * @return How many bytes were read, 0 at the end of the file, or an error
       *         from @ref INode::Read.
       */
      [[nodiscard]] Result<Size> Read(void* destination, Size size) override;

    protected:
      void Destroy() override;

    private:
      /**
       * @brief The file.
       */
      INode& File;

      /**
       * @brief Where the next bytes are read from.
       */
      UInt64 Position = 0;

      /**
       * @brief Guards @ref Position. Held while reading, which can take long.
       */
      Mutex PositionLock;
  };
}
