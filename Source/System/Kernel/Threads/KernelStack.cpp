/**
 * @file System/Kernel/Threads/KernelStack.cpp
 * @brief Implements the stack a kernel thread runs on.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Threads/KernelStack.hpp>

namespace Kernel {
  KernelStack::~KernelStack() {
    if (Memory != nullptr) {
      Space->Free(Memory);
    }
  }

  Result<void> KernelStack::Allocate(KernelAddressSpace& space) {
    if (Memory != nullptr) {
      Panic("KernelStack::Allocate: the stack has memory already");
    } else {
      Space = &space;
      Memory = space.Allocate(PageCount * PageSize);

      return Memory == nullptr
        ? Result<void>::Failure(Error::OutOfMemory)
        : Result<void>::Success();
    }
  }

  VirtualAddress KernelStack::GetTop() const {
    return Memory == nullptr
      ? VirtualAddress()
      : VirtualAddress::FromPointer(Memory) + PageCount * PageSize;
  }

  bool KernelStack::IsInGuardPage(VirtualAddress address) const {
    VirtualAddress bottom = VirtualAddress::FromPointer(Memory);

    return
      Memory != nullptr &&
      bottom - PageSize <= address &&
      address < bottom;
  }
}
