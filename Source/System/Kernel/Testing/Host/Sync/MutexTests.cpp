/**
 * @file System/Kernel/Testing/Host/Sync/MutexTests.cpp
 * @brief Implements tests for the @ref Kernel::Mutex.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <Arch.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Sync/Mutex.hpp>
#include <Sync/MutexGuard.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(MutexKeepsOthersOutWhileItsHolderLosesTheProcessor) {
  constexpr int Rounds = 50;

  SchedulerMachine machine;
  Mutex mutex;
  int count = 0;
  int switches = 0;
  FunctionWork work([&] {
    for (int round = 0; round < Rounds; ++round) {
      MutexGuard guard(mutex);
      int seen = count;

      // Interrupts stay enabled, so other threads run in the middle.
      Expect(Arch::AreInterruptsEnabled());

      for (UInt32 tick = 0; tick < Scheduler::TimeSlice; ++tick) {
        machine.Tick();
      }

      count = seen + 1;
    }
  });
  FunctionWork otherWork([&] {
    while (count < Rounds * 3) {
      ++switches;
      machine.Threads.Yield();
    }
  });
  Thread threads[] = {{"One", work}, {"Two", work}, {"Three", work}};
  Thread other("Other", otherWork);

  machine.Boot();

  for (Thread& thread : threads) {
    Assert(machine.Threads.Start(thread).HasValue());
  }

  Assert(machine.Threads.Start(other).HasValue());

  for (Thread& thread : threads) {
    machine.Threads.Join(thread);
  }

  machine.Threads.Join(other);

  Expect(count == Rounds * 3);
  Expect(switches >= Rounds * 3);
}

TEST(MutexGoesToThreadsInTheOrderTheyCame) {
  SchedulerMachine machine;
  Mutex mutex;
  std::string order;
  FunctionWork firstWork([&] {
    MutexGuard guard(mutex);

    order += 'a';
  });
  FunctionWork secondWork([&] {
    MutexGuard guard(mutex);

    order += 'b';
  });
  Thread first("First", firstWork);
  Thread second("Second", secondWork);

  machine.Boot();
  mutex.Lock();

  Assert(machine.Threads.Start(first).HasValue());
  Assert(machine.Threads.Start(second).HasValue());

  machine.Threads.Yield();

  Expect(order.empty());

  // This thread wants it again right away, but the others came first.
  mutex.Unlock();

  Expect(!mutex.TryLock());

  mutex.Lock();

  Expect(order == "ab");

  mutex.Unlock();

  machine.Threads.Join(first);
  machine.Threads.Join(second);
}

TEST(MutexTryLockTakesOnlyAFreeMutex) {
  SchedulerMachine machine;
  Mutex mutex;
  bool taken = true;
  FunctionWork work([&] {
    taken = mutex.TryLock();
  });
  Thread thread("Other", work);

  machine.Boot();

  Assert(mutex.TryLock());
  Expect(!mutex.TryLock());

  Assert(machine.Threads.Start(thread).HasValue());

  machine.Threads.Join(thread);

  Expect(!taken);

  mutex.Unlock();

  Expect(mutex.TryLock());

  mutex.Unlock();
}

TEST(MutexPanicsOnMisuse) {
  SchedulerMachine machine;
  Mutex mutex;
  FunctionWork work([&] {
    ExpectPanic(mutex.Unlock());
  });
  Thread thread("Other", work);

  // There is no thread yet.
  ExpectPanic(mutex.Lock());
  ExpectPanic(mutex.Unlock());

  machine.Boot();

  ExpectPanic(mutex.Unlock());

  {
    // Even a free mutex: whether it is free is a matter of luck.
    InterruptGuard guard;

    ExpectPanic(mutex.Lock());
    ExpectPanic(static_cast<void>(mutex.TryLock()));
  }

  mutex.Lock();

  ExpectPanic(mutex.Lock());

  Assert(machine.Threads.Start(thread).HasValue());

  machine.Threads.Join(thread);
  mutex.Unlock();

  Expect(Arch::AreInterruptsEnabled());
}
