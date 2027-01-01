/**
 * @file System/Kernel/FileSystems/OpenFolder.hpp
 * @brief Declares the kernel object that lets a program open what is in a
 *        folder.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <FileSystems/FileTree.hpp>
#include <FileSystems/INode.hpp>
#include <Processes/KernelObject.hpp>
#include <Reference.hpp>
#include <Result.hpp>
#include <StringView.hpp>

namespace Kernel {
  /**
   * @brief A folder that a program can open files and folders in.
   * @details A program with a handle to one can reach what is in the folder and
   *          below it, and nothing else in the @ref FileTree. Created by
   *          @ref FileTree::Open.
   */
  class OpenFolder final : public KernelObject {
    public:
      /**
       * @brief Creates the object.
       * @param tree The tree the folder is in, which must outlive the object.
       * @param folder The folder.
       */
      OpenFolder(const FileTree& tree, INode& folder)
        : Tree(tree), Folder(folder) {}

      /**
       * @brief Opens something in the folder or below it.
       * @param path The path from the folder, as for @ref FileTree::Find.
       * @return As @ref FileTree::Open.
       */
      [[nodiscard]] Result<Reference<KernelObject>> Open(
        StringView path
      ) override;

    protected:
      void Destroy() override;

    private:
      /**
       * @brief The tree the folder is in.
       */
      const FileTree& Tree;

      /**
       * @brief The folder.
       */
      INode& Folder;
  };
}
