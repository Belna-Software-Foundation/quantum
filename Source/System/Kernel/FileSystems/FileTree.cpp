/**
 * @file System/Kernel/FileSystems/FileTree.cpp
 * @brief Implements the tree of all files, which several file systems can be
 *        part of.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <FileSystems/FileTree.hpp>
#include <FileSystems/OpenFile.hpp>
#include <FileSystems/OpenFolder.hpp>
#include <New.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  FileTree KernelFiles;

  Result<void> FileTree::Mount(StringView path, IFileSystem& fileSystem) {
    Result<INode*> found = Find(path);
    INode* folder = found ? found.GetValue() : nullptr;

    // There is nothing to find before the first one is mounted.
    if (!found && (GetRoot() != nullptr || path != "/")) {
      return Result<void>::Failure(found.GetError());
    } else if (folder != nullptr && folder->GetType() != NodeType::Folder) {
      return Result<void>::Failure(Error::InvalidArgument);
    } else {
      SpinlockGuard guard(Lock);

      // A mounted root is what is found at the place it is mounted at.
      for (Size index = 0; index < FileSystemCount; ++index) {
        if (folder == nullptr || FileSystems[index].Root == folder) {
          return Result<void>::Failure(Error::AlreadyExists);
        }
      }

      if (FileSystemCount == MaximumFileSystems) {
        return Result<void>::Failure(Error::OutOfMemory);
      } else {
        FileSystems[FileSystemCount] = {
          .Folder = folder,
          .Root = &fileSystem.GetRoot()
        };
        ++FileSystemCount;

        return Result<void>::Success();
      }
    }
  }

  Result<INode*> FileTree::Find(StringView path) const {
    INode* root = GetRoot();

    return root == nullptr
      ? Result<INode*>::Failure(Error::NotFound)
      : Find(*root, path);
  }

  Result<INode*> FileTree::Find(INode& folder, StringView path) const {
    INode* node = &folder;
    StringView rest = path;

    while (!rest.IsEmpty()) {
      Size length = rest.Find('/');

      if (length == 0) {
        rest = rest.GetRest(1);
      } else {
        Result<INode*> child = node->FindChild(rest.GetFirst(length));

        if (!child) {
          return child;
        } else {
          node = &Resolve(*child.GetValue());
          rest = rest.GetRest(length);
        }
      }
    }

    return Result<INode*>::Success(node);
  }

  Result<Reference<KernelObject>> FileTree::Open(
    INode& folder,
    StringView path
  ) const {
    using ObjectResult = Result<Reference<KernelObject>>;

    Result<INode*> found = Find(folder, path);

    if (!found) {
      return ObjectResult::Failure(found.GetError());
    } else {
      INode& node = *found.GetValue();
      KernelObject* object = nullptr;

      if (node.GetType() == NodeType::Folder) {
        object = new (std::nothrow) OpenFolder(*this, node);
      } else {
        object = new (std::nothrow) OpenFile(node);
      }

      return object == nullptr
        ? ObjectResult::Failure(Error::OutOfMemory)
        : ObjectResult::Success(Reference<KernelObject>::Adopt(object));
    }
  }

  Result<Reference<KernelObject>> FileTree::Open(StringView path) const {
    INode* root = GetRoot();

    return root == nullptr
      ? Result<Reference<KernelObject>>::Failure(Error::NotFound)
      : Open(*root, path);
  }

  INode& FileTree::Resolve(INode& node) const {
    SpinlockGuard guard(Lock);

    for (Size index = 0; index < FileSystemCount; ++index) {
      if (FileSystems[index].Folder == &node) {
        return *FileSystems[index].Root;
      }
    }

    return node;
  }

  INode* FileTree::GetRoot() const {
    SpinlockGuard guard(Lock);

    return FileSystemCount == 0 ? nullptr : FileSystems[0].Root;
  }
}
