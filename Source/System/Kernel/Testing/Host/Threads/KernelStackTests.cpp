/**
 * @file System/Kernel/Testing/Host/Threads/KernelStackTests.cpp
 * @brief Implements tests for the @ref Kernel::KernelStack.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <vector>

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakePageTable.hpp>
#include <Testing/Host/Memory/KernelSpaceMachine.hpp>
#include <Threads/KernelStack.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(KernelStackOwnsItsMemory) {
  KernelSpaceMachine machine(64 * MiB);
  Size areaBefore = machine.Space.GetFreePageCount();

  {
    KernelStack stack;

    Expect(stack.GetTop() == VirtualAddress());
    Expect(!stack.IsInGuardPage(VirtualAddress()));

    Assert(stack.Allocate(machine.Space).HasValue());

    Expect(stack.GetTop().IsAligned(PageSize));
    Expect(GetFakeMappedPageCount() == KernelStack::PageCount);

    // The whole stack is writable, from the top down.
    auto* top = stack.GetTop().ToPointer<UInt8>();

    for (Size byte = 1; byte <= KernelStack::PageCount * PageSize; ++byte) {
      *(top - byte) = 0x5A;
    }

    ExpectPanic(static_cast<void>(stack.Allocate(machine.Space)));
  }

  Expect(GetFakeMappedPageCount() == 0);
  Expect(machine.Space.GetFreePageCount() == areaBefore);

  machine.Verify();
}

TEST(KernelStackHasAnUnmappedPageBelowIt) {
  KernelSpaceMachine machine(64 * MiB);
  KernelStack stacks[2];

  // The first stack starts at the bottom of the address space, and the
  // second one right above the first.
  for (KernelStack& stack : stacks) {
    Assert(stack.Allocate(machine.Space).HasValue());

    VirtualAddress bottom =
      stack.GetTop() - KernelStack::PageCount * PageSize;

    Expect(!Arch::KernelPageTable.Translate(bottom - PageSize).HasValue());
    Expect(!Arch::KernelPageTable.Translate(bottom - 1).HasValue());
    Expect(stack.IsInGuardPage(bottom - PageSize));
    Expect(stack.IsInGuardPage(bottom - 1));
    Expect(!stack.IsInGuardPage(bottom));
    Expect(!stack.IsInGuardPage(bottom - PageSize - 1));
  }
}

TEST(KernelStackReportsWhenMemoryRunsOut) {
  KernelSpaceMachine machine(64 * MiB);
  KernelStack stack;

  machine.Cache.DrainAll();

  std::vector<Page*> taken = AllocateEverything(machine.Allocator);
  Result<void> allocated = stack.Allocate(machine.Space);

  Assert(allocated.HasError());
  Expect(allocated.GetError() == Error::OutOfMemory);

  FreeAll(machine.Allocator, taken);

  // A failed stack can be tried again.
  Expect(stack.Allocate(machine.Space).HasValue());
}
