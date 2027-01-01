/**
 * @file System/Kernel/FileSystems/OpenFile.cpp
 * @brief Implements the kernel object that lets a program read a file.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <FileSystems/OpenFile.hpp>
#include <Sync/MutexGuard.hpp>

namespace Kernel {
  Result<Size> OpenFile::Read(void* destination, Size size) {
    MutexGuard guard(PositionLock);
    Result<Size> read = File.Read(Position, destination, size);

    if (read) {
      Position += read.GetValue();
    }

    return read;
  }

  void OpenFile::Destroy() {
    delete this;
  }
}
