/**
 * @file System/Kernel/FileSystems/ArchiveFileSystem.hpp
 * @brief Declares a file system over a `tar` archive in memory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <FileSystems/IFileSystem.hpp>
#include <FileSystems/INode.hpp>
#include <LinkedList.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The files in a `tar` archive in memory, which can only be read.
   * @details
   *   For the files that the bootloader loads together with the kernel, which
   *   are there before any disk can be used.
   *
   *   The archive must be in the `ustar` format or GNU `tar`'s, with nothing in
   *   it but files and folders. The contents of the files are not copied: they
   *   are read from the archive. Only a small object for each file and folder
   *   is allocated.
   */
  class ArchiveFileSystem final : public IFileSystem {
    public:
      /**
       * @brief Creates a file system with an empty root folder.
       */
      constexpr ArchiveFileSystem() = default;

      /**
       * @brief Frees the objects for the files and folders.
       */
      ~ArchiveFileSystem();

      ArchiveFileSystem(const ArchiveFileSystem&) = delete;
      ArchiveFileSystem& operator=(const ArchiveFileSystem&) = delete;

      /**
       * @brief Adds the files and folders of an archive.
       * @details Call once, before anything uses the file system. Folders that
       *          are only part of a file's path are added too. If a file is in
       *          the archive twice, the last one counts, as for `tar`.
       * @param archive The archive's first byte. It must exist for as long as
       *                the file system.
       * @param size The size of the archive in bytes.
       * @return
       *   Success; @ref Error::InvalidArgument if the archive is damaged or
       *   has a path with `..` or more than @ref MaximumDepth names in it,
       *   @ref Error::NotSupported if it has something else than files and
       *   folders in it, or @ref Error::OutOfMemory. After an error, what came
       *   before the problem is there.
       */
      [[nodiscard]] Result<void> Load(const void* archive, Size size);

      /**
       * @brief Counts the files, without the folders.
       * @return The number of files.
       */
      [[nodiscard]] Size GetFileCount() const {
        return FileCount;
      }

      /**
       * @brief Returns the folder that everything else is in.
       * @return The folder.
       */
      [[nodiscard]] INode& GetRoot() override {
        return Root;
      }

    private:
      /**
       * @brief A file or folder in the archive.
       */
      class ArchiveNode final : public INode {
        public:
          /**
           * @brief Creates a node without contents.
           * @param type Whether it is a file or a folder.
           * @param name Its name, which stays where it is in the archive.
           */
          constexpr ArchiveNode(NodeType type, StringView name)
            : Type(type), Name(name) {}

          /**
           * @brief Destroys the nodes in the folder.
           * @details Each folder inside another takes a nested call, which is
           *          why @ref MaximumDepth limits them.
           */
          ~ArchiveNode();

          ArchiveNode(const ArchiveNode&) = delete;
          ArchiveNode& operator=(const ArchiveNode&) = delete;

          [[nodiscard]] NodeType GetType() const override {
            return Type;
          }

          [[nodiscard]] StringView GetName() const override {
            return Name;
          }

          [[nodiscard]] UInt64 GetSize() const override {
            return ContentSize;
          }

          [[nodiscard]] Result<Size> Read(
            UInt64 offset,
            void* destination,
            Size size
          ) override;

          [[nodiscard]] Result<INode*> FindChild(StringView name) override;

          [[nodiscard]] Result<INode*> GetChild(Size index) override;

          /**
           * @brief Looks for a node in the folder by its name.
           * @param name The name.
           * @return The node, or `nullptr` if there is none.
           */
          [[nodiscard]] ArchiveNode* FindNode(StringView name) const;

          /**
           * @brief Puts a node in the folder, after the others.
           * @param node The node, which was allocated with `new`. The folder
           *             owns it from here on.
           */
          void AddNode(ArchiveNode& node) {
            Children.AddLast(node);
          }

          /**
           * @brief Sets the contents of a file.
           * @param content The first byte, in the archive.
           * @param size The number of bytes.
           */
          void SetContent(const UInt8* content, Size size) {
            Content = content;
            ContentSize = size;
          }

          /**
           * @brief The next node in the same folder. Only for @ref LinkedList.
           */
          ArchiveNode* Next = nullptr;

          /**
           * @brief The previous node in the same folder. Only for
           *        @ref LinkedList.
           */
          ArchiveNode* Previous = nullptr;

        private:
          /**
           * @brief Whether it is a file or a folder.
           */
          NodeType Type;

          /**
           * @brief The name, in the archive.
           */
          StringView Name;

          /**
           * @brief The contents of a file, in the archive.
           */
          const UInt8* Content = nullptr;

          /**
           * @brief The number of bytes at @ref Content.
           */
          Size ContentSize = 0;

          /**
           * @brief The nodes in the folder.
           */
          LinkedList<ArchiveNode> Children;
      };

      /**
       * @brief The most names in a path.
       */
      static constexpr Size MaximumDepth = 32;

      /**
       * @brief The folder that everything else is in.
       */
      ArchiveNode Root {NodeType::Folder, StringView()};

      /**
       * @brief The number of files.
       */
      Size FileCount = 0;

      /**
       * @brief Adds one file or folder of the archive.
       * @param directory The first part of its path, or nothing.
       * @param path The rest of its path.
       * @param type Whether it is a file or a folder.
       * @param content The contents of a file.
       * @param size The number of bytes at `content`.
       * @return Success, or an error as for @ref Load.
       */
      [[nodiscard]] Result<void> AddEntry(
        StringView directory,
        StringView path,
        NodeType type,
        const UInt8* content,
        Size size
      );

      /**
       * @brief Finds the node at a path, and adds what is missing of it.
       * @param folder The folder that the path starts at.
       * @param path The path.
       * @param type What the last node on the path is. The others are folders.
       * @param depth The number of names in the path of `folder`; increased by
       *              those in `path`.
       * @return The last node on the path, or an error as for @ref Load.
       */
      [[nodiscard]] Result<ArchiveNode*> AddPath(
        ArchiveNode& folder,
        StringView path,
        NodeType type,
        Size& depth
      );
  };
}
