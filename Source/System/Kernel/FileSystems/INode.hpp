/**
 * @file System/Kernel/FileSystems/INode.hpp
 * @brief Defines the interface of a file or folder in a file system.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Result.hpp>
#include <StringView.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief What a node in a file system is.
   */
  enum class NodeType {
    /**
     * @brief A file, which has contents.
     */
    File,

    /**
     * @brief A folder, which has other nodes in it.
     */
    Folder
  };

  /**
   * @brief A file or folder in a file system.
   * @details
   *   Each file system has a class of its own for its nodes. A node knows
   *   nothing about paths or about other file systems, which are the
   *   @ref FileTree's part.
   *
   *   The file system owns its nodes, and keeps them for as long as it exists.
   *   They are never destroyed through this interface, so its destructor is
   *   protected rather than virtual. Several threads may use a node at once.
   *   The functions may wait, so only threads can call them.
   */
  class INode {
    public:
      /**
       * @brief Tells whether this is a file or a folder.
       * @return The type, which never changes.
       */
      [[nodiscard]] virtual NodeType GetType() const = 0;

      /**
       * @brief Returns the node's name in its folder.
       * @return The name, without any `/`. It is empty for the root of the file
       *         system.
       */
      [[nodiscard]] virtual StringView GetName() const = 0;

      /**
       * @brief Returns how long the contents of a file are.
       * @return The number of bytes; 0 for a folder.
       */
      [[nodiscard]] virtual UInt64 GetSize() const = 0;

      /**
       * @brief Reads a part of a file's contents.
       * @param offset Where to start, in bytes from the start of the file.
       * @param destination Where to store the bytes.
       * @param size The most bytes to read.
       * @return
       *   How many bytes were read. It is less than `size` only if the file
       *   ends there, so 0 if `offset` is at its end or after it.
       *   @ref Error::NotSupported for a folder.
       */
      [[nodiscard]] virtual Result<Size> Read(
        UInt64 offset,
        void* destination,
        Size size
      ) = 0;

      /**
       * @brief Looks for a node in a folder by its name.
       * @param name The name. Small and capital letters are different.
       * @return The node, or @ref Error::NotFound if the folder has none with
       *         that name, or this is a file.
       */
      [[nodiscard]] virtual Result<INode*> FindChild(StringView name) = 0;

      /**
       * @brief Returns a node in a folder by its position, to list them all.
       * @param index The position, from 0. The order is up to the file system.
       * @return The node, or @ref Error::NotFound if there are not that many,
       *         or this is a file.
       */
      [[nodiscard]] virtual Result<INode*> GetChild(Size index) = 0;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~INode() = default;
  };
}
