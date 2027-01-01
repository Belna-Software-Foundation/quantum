/**
 * @file System/Kernel/FileSystems/OpenFolder.cpp
 * @brief Implements the kernel object that lets a program open what is in a
 *        folder.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <FileSystems/OpenFolder.hpp>

namespace Kernel {
  Result<Reference<KernelObject>> OpenFolder::Open(StringView path) {
    return Tree.Open(Folder, path);
  }

  void OpenFolder::Destroy() {
    delete this;
  }
}
