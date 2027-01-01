/**
 * @file System/Kernel/FileSystems/IFileSystem.hpp
 * @brief Defines the interface of something that files and folders come from.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <FileSystems/INode.hpp>

namespace Kernel {
  /**
   * @brief Something that files and folders come from, such as a disk.
   * @details
   *   Pass one to @ref FileTree::Mount to make its files part of the tree. A
   *   file system is never destroyed through this interface, so its destructor
   *   is protected rather than virtual.
   */
  class IFileSystem {
    public:
      /**
       * @brief Returns the folder that everything else is in.
       * @return The folder, which exists for as long as the file system does.
       */
      [[nodiscard]] virtual INode& GetRoot() = 0;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~IFileSystem() = default;
  };
}
