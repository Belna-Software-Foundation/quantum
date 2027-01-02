/**
 * @file System/Kernel/Testing/Host/Memory/UserAddressSpaceTests.cpp
 * @brief Implements tests for the @ref Kernel::UserAddressSpace.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <algorithm>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include <Arch.hpp>
#include <Memory/UserAddressSpace.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakePageTable.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/FairQueue.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Creates an address space on a machine.
   * @param machine The machine, with its scheduler started.
   * @return The address space, ready to use.
   */
  std::unique_ptr<UserAddressSpace> CreateSpace(SchedulerMachine& machine) {
    auto space = std::make_unique<UserAddressSpace>();

    Expect(
      space->Initialize(machine.Memory.Space, machine.Memory.Cache).HasValue()
    );

    return space;
  }

  /**
   * @brief Runs a function in a thread, and waits for it.
   * @param machine The machine.
   * @param space The address space the thread runs in.
   * @param function The function.
   */
  void RunIn(
    SchedulerMachine& machine,
    UserAddressSpace& space,
    std::function<void()> function
  ) {
    FunctionWork work(std::move(function));
    Thread thread("User", work, space);

    Assert(machine.Threads.Start(thread).HasValue());

    machine.Threads.Join(thread);
  }
}

TEST(UserAddressSpaceGivesAThreadItsMemory) {
  SchedulerMachine machine;

  machine.Boot();

  Size freeBefore = machine.Memory.FreePages();
  auto space = CreateSpace(machine);
  VirtualAddress start = space->Allocate(3 * PageSize + 1).GetValue();

  Expect(start.IsAligned(PageSize));
  Expect(space->DescribeAddress(start).Kind == AddressKind::Mapped);
  Expect(space->DescribeAddress(start).RangePageCount == 4);
  Expect(
    space->DescribeAddress(start + 4 * PageSize).Kind == AddressKind::GuardPage
  );

  RunIn(machine, *space, [&] {
    auto* bytes = start.ToPointer<UInt8>();

    Expect(bytes[0] == 0);

    bytes[4 * PageSize - 1] = 0x5A;

    Expect(bytes[4 * PageSize - 1] == 0x5A);
  });

  Expect(space->Free(start).HasValue());
  Expect(space->DescribeAddress(start).Kind == AddressKind::Unused);

  space->Verify();
  space.reset();

  Expect(machine.Memory.FreePages() == freeBefore);

  machine.Memory.Verify();
}

TEST(UserAddressSpacesDoNotSeeEachOther) {
  SchedulerMachine machine;

  machine.Boot();

  Size freeBefore = machine.Memory.FreePages();
  auto first = CreateSpace(machine);
  auto second = CreateSpace(machine);
  VirtualAddress start = first->Allocate(PageSize).GetValue();

  Assert(second->Allocate(PageSize).GetValue() == start);

  // Both write to the same address and lose the processor again and again.
  auto makeWork = [&](UInt32 seed) {
    return [&machine, start, seed] {
      auto* value = start.ToPointer<volatile UInt32>();

      for (UInt32 round = 0; round < 50; ++round) {
        *value = seed + round;

        for (UInt32 tick = 0; tick < FairQueue::TargetLatency; ++tick) {
          machine.Tick();
        }

        Expect(*value == seed + round);
      }
    };
  };
  FunctionWork firstWork(makeWork(1000));
  FunctionWork secondWork(makeWork(2000));
  bool kernelRan = false;
  FunctionWork kernelWork([&] {
    for (int round = 0; round < 20; ++round) {
      machine.Threads.Yield();
    }

    kernelRan = Thread::GetCurrent()->GetAddressSpace() == nullptr;
  });

  {
    Thread threads[] = {
      {"First", firstWork, *first},
      {"Kernel", kernelWork},
      {"Second", secondWork, *second}
    };

    for (Thread& thread : threads) {
      Assert(machine.Threads.Start(thread).HasValue());
    }

    for (Thread& thread : threads) {
      machine.Threads.Join(thread);
    }
  }

  Expect(kernelRan);

  // Destroying them frees what is still allocated.
  first.reset();
  second.reset();

  Expect(machine.Memory.FreePages() == freeBefore);

  machine.Memory.Verify();
}

TEST(UserAddressSpaceClearsMemoryThatWasUsedBefore) {
  // Half of the memory is HighMem, which the kernel must map to clear it.
  SchedulerMachine machine(32 * MiB);

  machine.Boot();

  auto first = CreateSpace(machine);
  constexpr Size Bytes = 2 * MiB;

  auto fill = [&](UserAddressSpace& space) {
    VirtualAddress start = space.Allocate(Bytes).GetValue();
    Size used = 0;

    RunIn(machine, space, [&] {
      auto* bytes = start.ToPointer<UInt8>();

      for (Size index = 0; index < Bytes; ++index) {
        used += bytes[index] != 0 ? 1 : 0;
        bytes[index] = 0xFF;
      }
    });

    Expect(used == 0);
    Expect(space.Free(start).HasValue());
  };

  fill(*first);
  fill(*first);
  first.reset();

  auto second = CreateSpace(machine);

  fill(*second);
}

TEST(UserAddressSpaceCopiesInAndOutWhileInactive) {
  // Half of the memory is HighMem, which the kernel must map to reach it.
  SchedulerMachine machine(32 * MiB);

  machine.Boot();

  Size freeBefore = machine.Memory.FreePages();
  auto space = CreateSpace(machine);
  VirtualAddress start = space->Allocate(3 * PageSize).GetValue();
  std::vector<UInt8> source(2 * PageSize + 100);
  std::vector<UInt8> copy(source.size());

  for (Size index = 0; index < source.size(); ++index) {
    source[index] = static_cast<UInt8>(index * 7 + 1);
  }

  VirtualAddress target = start + 200;

  Expect(space->CopyTo(target, source.data(), source.size()).HasValue());
  Expect(space->CopyFrom(target, copy.data(), copy.size()).HasValue());
  Expect(copy == source);

  // The program sees the same bytes, and the ones around them are still 0.
  RunIn(machine, *space, [&] {
    const auto* bytes = target.ToPointer<UInt8>();

    Expect(bytes[-1] == 0);
    Expect(bytes[0] == source[0]);
    Expect(bytes[source.size() - 1] == source.back());
    Expect(bytes[source.size()] == 0);
  });

  // The end of the allocation is the end of what can be copied.
  VirtualAddress end = start + 3 * PageSize;

  Expect(space->CopyFrom(end - 4, copy.data(), 4).HasValue());
  Expect(space->CopyFrom(end, copy.data(), 0).HasValue());
  Expect(
    space->CopyFrom(end - 4, copy.data(), 5).GetError() ==
    Error::InvalidArgument
  );
  Expect(
    space->CopyTo(start - 1, source.data(), 2).GetError() ==
    Error::InvalidArgument
  );
  Expect(
    space->CopyTo(end - 4, source.data(), ~Size(0)).GetError() ==
    Error::InvalidArgument
  );

  space.reset();

  Expect(machine.Memory.FreePages() == freeBefore);
}

TEST(UserAddressSpaceReportsWrongAddresses) {
  SchedulerMachine machine;

  machine.Boot();

  auto space = CreateSpace(machine);
  VirtualAddress start = space->Allocate(2 * PageSize).GetValue();
  VirtualAddress wrong[] = {
    VirtualAddress(),
    start + 1,
    start + PageSize,
    start + 2 * PageSize,
    start + 3 * PageSize,
    start - PageSize,
    Arch::KernelPageTable.GetStart(),
    VirtualAddress(~UIntPtr(0))
  };

  for (VirtualAddress address : wrong) {
    Expect(space->Free(address).GetError() == Error::InvalidArgument);
  }

  Expect(space->Allocate(0).GetError() == Error::InvalidArgument);
  Expect(
    space->Allocate(FakeUserAreaSize).GetError() == Error::OutOfMemory
  );
  Expect(space->Allocate(~Size(0)).GetError() == Error::OutOfMemory);
  Expect(space->Free(start).HasValue());
  Expect(space->Free(start).GetError() == Error::InvalidArgument);

  space->Verify();
}

TEST(UserAddressSpaceFailsCleanlyWhenMemoryRunsOut) {
  // Half of the memory is HighMem. A program's memory comes from there, since
  // the last pages of the lower zones are kept for the kernel.
  SchedulerMachine machine(32 * MiB);

  machine.Boot();

  Size freeBefore = machine.Memory.FreePages();
  std::vector<Page*> taken = AllocateEverything(machine.Memory.Allocator);
  bool succeeded = false;

  // Setting up needs Normal pages, so those are given back first, and then
  // HighMem pages for the program's memory.
  auto normal = std::find_if(taken.begin(), taken.end(), [](Page* page) {
    return page->Zone == MemoryZone::Normal;
  });

  std::rotate(taken.begin(), normal, normal + 8);

  // One more page each time, so that it runs out at every possible step.
  for (Size left = 0; !succeeded; ++left) {
    Assert(left < 64);

    for (Size index = 0; index < left; ++index) {
      machine.Memory.Allocator.FreePages(taken[index], 0);
    }

    {
      UserAddressSpace space;

      succeeded =
        space.Initialize(machine.Memory.Space, machine.Memory.Cache)
          .HasValue() &&
        space.Allocate(5 * PageSize).HasValue();
    }

    Expect(machine.Memory.FreePages() == left);

    // This takes back the pages that were just given.
    Expect(AllocateEverything(machine.Memory.Allocator).size() == left);
  }

  FreeAll(machine.Memory.Allocator, taken);

  Expect(machine.Memory.FreePages() == freeBefore);

  machine.Memory.Verify();
}

TEST(UserAddressSpacePanicsOnMisuse) {
  SchedulerMachine machine;
  UserAddressSpace space;

  Assert(
    space.Initialize(machine.Memory.Space, machine.Memory.Cache).HasValue()
  );
  ExpectPanic(
    static_cast<void>(
      space.Initialize(machine.Memory.Space, machine.Memory.Cache)
    )
  );

  // Changing it may have to wait, which needs a thread.
  ExpectPanic(static_cast<void>(space.Allocate(PageSize)));

  machine.Boot();

  Expect(space.Allocate(PageSize).HasValue());
}

TEST(UserAddressSpaceMakesSinglePagesReadOnly) {
  SchedulerMachine machine(32 * MiB);

  machine.Boot();

  Size freeBefore = machine.Memory.FreePages();
  auto space = CreateSpace(machine);
  VirtualAddress start = space->Allocate(4 * PageSize).GetValue();
  VirtualAddress second = start + PageSize;
  std::vector<UInt8> bytes(4 * PageSize, 7);

  Expect(space->CopyTo(start, bytes.data(), bytes.size()).HasValue());
  Expect(space->CanWrite(start, 4 * PageSize));
  Expect(!space->CanWrite(start, 4 * PageSize + 1));
  Expect(!space->CanWrite(VirtualAddress(), 1));

  Expect(space->MakeReadOnly(second, 2).HasValue());

  Expect(space->CanWrite(start, PageSize));
  Expect(!space->CanWrite(start, PageSize + 1));
  Expect(!space->CanWrite(second, 1));
  Expect(!space->CanWrite(second + 2 * PageSize - 1, 2));
  Expect(space->CanWrite(second + 2 * PageSize, PageSize));
  Expect(space->CanWrite(second, 0));

  Expect(
    space->CopyTo(second - 1, bytes.data(), 2).GetError() ==
    Error::InvalidArgument
  );
  Expect(space->CopyFrom(start, bytes.data(), bytes.size()).HasValue());
  Expect(bytes == std::vector<UInt8>(4 * PageSize, 7));

  // The program can still read them.
  RunIn(machine, *space, [&] {
    Expect(second.ToPointer<UInt8>()[0] == 7);
  });

  // Doing it again changes nothing.
  Expect(space->MakeReadOnly(second, 1).HasValue());

  Expect(
    space->MakeReadOnly(second + 1, 1).GetError() == Error::InvalidArgument
  );
  Expect(space->MakeReadOnly(second, 4).GetError() == Error::InvalidArgument);
  Expect(
    space->MakeReadOnly(start - PageSize, 1).GetError() ==
    Error::InvalidArgument
  );

  space.reset();

  Expect(machine.Memory.FreePages() == freeBefore);

  machine.Memory.Verify();
}
