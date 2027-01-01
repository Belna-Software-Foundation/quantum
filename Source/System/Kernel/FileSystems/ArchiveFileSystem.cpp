/**
 * @file System/Kernel/FileSystems/ArchiveFileSystem.cpp
 * @brief Implements a file system over a `tar` archive in memory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <FileSystems/ArchiveFileSystem.hpp>
#include <New.hpp>
#include <Utility.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The size of a block. Each header is one, and the contents of a
     *        file are filled up to whole ones.
     */
    constexpr Size BlockSize = 512;

    /**
     * @brief The block before the contents of each file or folder.
     * @details Numbers are octal digits in text. Texts end with a null
     *          character only if they are shorter than their field.
     */
    struct ArchiveHeader {
        /**
         * @brief The path, or the end of it if it is long.
         */
        char Name[100];

        /**
         * @brief Who may use the file. Not used.
         */
        char Mode[8];

        /**
         * @brief The number of the user the file belongs to. Not used.
         */
        char UserNumber[8];

        /**
         * @brief The number of the group the file belongs to. Not used.
         */
        char GroupNumber[8];

        /**
         * @brief The size of the contents in bytes.
         */
        char ContentSize[12];

        /**
         * @brief When the file was changed. Not used.
         */
        char ChangeTime[12];

        /**
         * @brief The sum of all bytes of the header, with spaces in this field.
         */
        char Checksum[8];

        /**
         * @brief What it is; see @ref FileType and @ref FolderType.
         */
        char Type;

        /**
         * @brief What a link leads to. Not used.
         */
        char LinkTarget[100];

        /**
         * @brief `ustar`, and what is different between the formats.
         */
        char Signature[8];

        /**
         * @brief The names of the user and group, and device numbers. Not used.
         */
        char Owner[80];

        /**
         * @brief The start of a long path, in the `ustar` format only.
         */
        char Prefix[155];

        /**
         * @brief Unused.
         */
        char Padding[12];
    };

    static_assert(sizeof(ArchiveHeader) == BlockSize);

    /**
     * @brief The type of a file.
     */
    constexpr char FileType = '0';

    /**
     * @brief The type of a file in very old archives.
     */
    constexpr char OldFileType = '\0';

    /**
     * @brief The type of a folder.
     */
    constexpr char FolderType = '5';

    /**
     * @brief What @ref ArchiveHeader::Signature starts with in both formats.
     */
    constexpr StringView Signature = "ustar";

    /**
     * @brief Returns the text in a field of a header.
     * @tparam Capacity The size of the field.
     * @param field The field.
     * @return The text, up to the null character or the end of the field.
     */
    template<Size Capacity>
    StringView GetText(const char (&field)[Capacity]) {
      StringView text(field, Capacity);

      return text.GetFirst(text.Find('\0'));
    }

    /**
     * @brief Reads a number in a field of a header.
     * @tparam Capacity The size of the field, at most 12, so that every number
     *                  fits in 64 bits.
     * @param field The field.
     * @return The number, or @ref Error::InvalidArgument if it is not an octal
     *         one.
     */
    template<Size Capacity>
    Result<UInt64> ReadNumber(const char (&field)[Capacity]) {
      UInt64 number = 0;
      Size index = 0;

      while (index < Capacity && field[index] == ' ') {
        ++index;
      }

      while (index < Capacity && field[index] >= '0' && field[index] <= '7') {
        number = number * 8 + static_cast<UInt64>(field[index] - '0');
        ++index;
      }

      return index == Capacity || field[index] == '\0' || field[index] == ' '
        ? Result<UInt64>::Success(number)
        : Result<UInt64>::Failure(Error::InvalidArgument);
    }

    /**
     * @brief Tells whether a header is as it was written.
     * @param header The header.
     * @return `true` if its signature and checksum are right.
     */
    bool IsIntact(const ArchiveHeader& header) {
      const auto* bytes = reinterpret_cast<const UInt8*>(&header);
      Result<UInt64> expected = ReadNumber(header.Checksum);
      UInt64 sum = sizeof(header.Checksum) * ' ';

      for (Size index = 0; index < sizeof(header); ++index) {
        sum += bytes[index];
      }

      for (char character : header.Checksum) {
        sum -= static_cast<UInt8>(character);
      }

      return
        StringView(header.Signature, Signature.GetLength()) == Signature &&
        expected &&
        expected.GetValue() == sum;
    }

    /**
     * @brief Tells whether a block is all zeros, which marks the end of the
     *        archive.
     * @param block The block.
     * @return `true` if it is.
     */
    bool IsEmptyBlock(const UInt8* block) {
      Size index = 0;

      while (index < BlockSize && block[index] == 0) {
        ++index;
      }

      return index == BlockSize;
    }
  }

  ArchiveFileSystem::~ArchiveFileSystem() = default;

  Result<void> ArchiveFileSystem::Load(const void* archive, Size size) {
    const auto* bytes = static_cast<const UInt8*>(archive);
    Size offset = 0;

    while (size - offset >= BlockSize && !IsEmptyBlock(bytes + offset)) {
      ArchiveHeader header;

      CopyMemory(&header, bytes + offset, BlockSize);

      Result<UInt64> contentSize = ReadNumber(header.ContentSize);
      const auto& stored =
        *reinterpret_cast<const ArchiveHeader*>(bytes + offset);

      offset += BlockSize;

      if (
        !IsIntact(header) ||
        !contentSize ||
        contentSize.GetValue() > size - offset
      ) {
        return Result<void>::Failure(Error::InvalidArgument);
      } else if (
        header.Type != FileType &&
        header.Type != OldFileType &&
        header.Type != FolderType
      ) {
        return Result<void>::Failure(Error::NotSupported);
      } else {
        // GNU `tar` uses the field of the prefix for something else.
        bool hasPrefix = header.Signature[Signature.GetLength()] == '\0';
        Size count = static_cast<Size>(contentSize.GetValue());

        // The names stay in the archive, so take them from there.
        Result<void> added = AddEntry(
          hasPrefix ? GetText(stored.Prefix) : StringView(),
          GetText(stored.Name),
          header.Type == FolderType ? NodeType::Folder : NodeType::File,
          bytes + offset,
          count
        );

        if (!added) {
          return added;
        } else {
          Size left = size - offset;
          Size padding = (BlockSize - count % BlockSize) % BlockSize;

          offset += left - count < padding ? left : count + padding;
        }
      }
    }

    return Result<void>::Success();
  }

  Result<void> ArchiveFileSystem::AddEntry(
    StringView directory,
    StringView path,
    NodeType type,
    const UInt8* content,
    Size size
  ) {
    Size depth = 0;
    Result<ArchiveNode*> folder =
      AddPath(Root, directory, NodeType::Folder, depth);

    if (!folder) {
      return Result<void>::Failure(folder.GetError());
    } else {
      Result<ArchiveNode*> node =
        AddPath(*folder.GetValue(), path, type, depth);

      if (!node) {
        return Result<void>::Failure(node.GetError());
      } else if (node.GetValue()->GetType() != type) {
        return Result<void>::Failure(Error::InvalidArgument);
      } else {
        if (type == NodeType::File) {
          node.GetValue()->SetContent(content, size);
        }

        return Result<void>::Success();
      }
    }
  }

  Result<ArchiveFileSystem::ArchiveNode*> ArchiveFileSystem::AddPath(
    ArchiveNode& folder,
    StringView path,
    NodeType type,
    Size& depth
  ) {
    ArchiveNode* node = &folder;
    StringView rest = path;

    while (!rest.IsEmpty()) {
      Size length = rest.Find('/');
      StringView name = rest.GetFirst(length);

      rest = rest.GetRest(length);

      while (!rest.IsEmpty() && rest.Find('/') == 0) {
        rest = rest.GetRest(1);
      }

      // Archives often start every path with "./".
      if (name.IsEmpty() || name == ".") {
        continue;
      } else if (
        name == ".." ||
        node->GetType() != NodeType::Folder ||
        depth == MaximumDepth
      ) {
        return Result<ArchiveNode*>::Failure(Error::InvalidArgument);
      } else {
        ArchiveNode* child = node->FindNode(name);

        if (child == nullptr) {
          NodeType childType = rest.IsEmpty() ? type : NodeType::Folder;

          child = new (std::nothrow) ArchiveNode(childType, name);

          if (child == nullptr) {
            return Result<ArchiveNode*>::Failure(Error::OutOfMemory);
          } else {
            FileCount += childType == NodeType::File ? 1 : 0;

            node->AddNode(*child);
          }
        }

        node = child;
        ++depth;
      }
    }

    return Result<ArchiveNode*>::Success(node);
  }

  ArchiveFileSystem::ArchiveNode::~ArchiveNode() {
    while (ArchiveNode* child = Children.GetFirst()) {
      Children.Remove(*child);

      delete child;
    }
  }

  Result<Size> ArchiveFileSystem::ArchiveNode::Read(
    UInt64 offset,
    void* destination,
    Size size
  ) {
    if (Type != NodeType::File) {
      return Result<Size>::Failure(Error::NotSupported);
    } else if (offset >= ContentSize) {
      return Result<Size>::Success(0);
    } else {
      Size start = static_cast<Size>(offset);
      Size left = ContentSize - start;
      Size count = size < left ? size : left;

      CopyMemory(destination, Content + start, count);

      return Result<Size>::Success(count);
    }
  }

  Result<INode*> ArchiveFileSystem::ArchiveNode::FindChild(StringView name) {
    ArchiveNode* node = FindNode(name);

    return node == nullptr
      ? Result<INode*>::Failure(Error::NotFound)
      : Result<INode*>::Success(node);
  }

  Result<INode*> ArchiveFileSystem::ArchiveNode::GetChild(Size index) {
    ArchiveNode* node = Children.GetFirst();

    for (Size skipped = 0; node != nullptr && skipped < index; ++skipped) {
      node = node->Next;
    }

    return node == nullptr
      ? Result<INode*>::Failure(Error::NotFound)
      : Result<INode*>::Success(node);
  }

  ArchiveFileSystem::ArchiveNode* ArchiveFileSystem::ArchiveNode::FindNode(
    StringView name
  ) const {
    ArchiveNode* node = Children.GetFirst();

    while (node != nullptr && node->Name != name) {
      node = node->Next;
    }

    return node;
  }
}
