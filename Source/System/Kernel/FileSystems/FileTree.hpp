/**
 * @file System/Kernel/FileSystems/FileTree.hpp
 * @brief Declares the tree of all files, which several file systems can be part
 *        of.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <FileSystems/IFileSystem.hpp>
#include <FileSystems/INode.hpp>
#include <Processes/KernelObject.hpp>
#include <Reference.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Sync/Spinlock.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief All files and folders, as one tree, whatever file system they are
   *        in.
   * @details
   *   The first file system is mounted at `/` and is the start of the tree.
   *   Each further one is mounted at a folder that exists already, and from
   *   then on appears in place of that folder's own contents.
   *
   *   A path is a list of names with a `/` between them, each the name of a
   *   node in the folder before it. More than one `/` in a row counts as one,
   *   and one at the end is ignored. There is no name for the folder that a
   *   folder is in: `.` and `..` have no special meaning. A path that starts at
   *   a folder can therefore only lead further down, which @ref OpenFolder
   *   relies on.
   *
   *   File systems can't be removed from the tree yet.
   */
  class FileTree {
    public:
      /**
       * @brief The most file systems the tree can have.
       */
      static constexpr Size MaximumFileSystems = 8;

      /**
       * @brief Adds a file system to the tree.
       * @param path Where to add it: `/` for the first one, and the path of a
       *             folder for the others.
       * @param fileSystem The file system. It must exist for as long as the
       *                   tree.
       * @return
       *   Success; @ref Error::NotFound if there is nothing at the path,
       *   @ref Error::InvalidArgument if it is a file,
       *   @ref Error::AlreadyExists if a file system is mounted there already,
       *   @ref Error::OutOfMemory if there are @ref MaximumFileSystems.
       */
      [[nodiscard]] Result<void> Mount(
        StringView path,
        IFileSystem& fileSystem
      );

      /**
       * @brief Finds a file or folder from the start of the tree.
       * @param path The path. Whether it starts with a `/` makes no difference.
       * @return The node, or @ref Error::NotFound.
       */
      [[nodiscard]] Result<INode*> Find(StringView path) const;

      /**
       * @brief Finds a file or folder from a folder.
       * @param folder The folder the path starts at.
       * @param path The path. An empty one leads to `folder` itself.
       * @return The node, which is `folder` or something below it, or
       *         @ref Error::NotFound.
       */
      [[nodiscard]] Result<INode*> Find(INode& folder, StringView path) const;

      /**
       * @brief Finds a file or folder, and makes an object of it that a program
       *        can have a handle to.
       * @param folder The folder the path starts at.
       * @param path The path.
       * @return An @ref OpenFile or @ref OpenFolder; @ref Error::NotFound or
       *         @ref Error::OutOfMemory otherwise.
       */
      [[nodiscard]] Result<Reference<KernelObject>> Open(
        INode& folder,
        StringView path
      ) const;

      /**
       * @brief Opens a file or folder from the start of the tree.
       * @param path The path.
       * @return As for the other form.
       */
      [[nodiscard]] Result<Reference<KernelObject>> Open(StringView path) const;

    private:
      /**
       * @brief A file system in the tree.
       */
      struct MountedFileSystem {
          /**
           * @brief The folder that it replaces, or `nullptr` for the first one.
           */
          INode* Folder = nullptr;

          /**
           * @brief The root of the file system.
           */
          INode* Root = nullptr;
      };

      /**
       * @brief The file systems, the one at `/` first.
       */
      MountedFileSystem FileSystems[MaximumFileSystems];

      /**
       * @brief The number of file systems.
       */
      Size FileSystemCount = 0;

      /**
       * @brief Guards @ref FileSystems and @ref FileSystemCount.
       */
      mutable Spinlock Lock;

      /**
       * @brief Returns what appears in the tree in place of a node.
       * @param node The node.
       * @return The root of the file system mounted there, or `node` itself if
       *         there is none.
       */
      [[nodiscard]] INode& Resolve(INode& node) const;

      /**
       * @brief Returns the start of the tree.
       * @return The folder, or `nullptr` if there is no file system yet.
       */
      [[nodiscard]] INode* GetRoot() const;
  };

  /**
   * @brief The kernel's files.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern FileTree KernelFiles;
}
