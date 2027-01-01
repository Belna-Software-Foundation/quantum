/**
 * @file System/Kernel/Processes/KernelObject.cpp
 * @brief Implements the base of everything a program can have a handle to.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Processes/KernelObject.hpp>
#include <Sync/Atomic.hpp>

namespace Kernel {
  void KernelObject::AddReference() {
    AtomicAdd(ReferenceCount, 1, MemoryOrder::Relaxed);
  }

  void KernelObject::ReleaseReference() {
    // Adding the largest number is the same as subtracting 1.
    UInt32 before =
      AtomicAdd(ReferenceCount, ~UInt32(0), MemoryOrder::Release);

    if (before == 1) {
      // See everything that others did before they gave theirs back.
      static_cast<void>(AtomicLoad(ReferenceCount, MemoryOrder::Acquire));

      Destroy();
    }
  }

  Result<Size> KernelObject::Read(void*, Size) {
    return Result<Size>::Failure(Error::NotSupported);
  }

  Result<Size> KernelObject::Write(const void*, Size) {
    return Result<Size>::Failure(Error::NotSupported);
  }

  Result<Reference<KernelObject>> KernelObject::Open(StringView) {
    return Result<Reference<KernelObject>>::Failure(Error::NotSupported);
  }

  void KernelObject::Destroy() {
    Panic("KernelObject: the last reference to a permanent object is gone");
  }
}
