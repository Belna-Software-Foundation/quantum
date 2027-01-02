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
#include <Threads/FairQueue.hpp>
#include <Threads/ThreadPriority.hpp>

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

      for (UInt32 tick = 0; tick < FairQueue::TargetLatency; ++tick) {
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

TEST(MutexLendsItsHolderThePriorityOfAWaitingThread) {
  SchedulerMachine machine;
  Mutex mutex;
  std::string order;
  FunctionWork holderWork([&] {
    mutex.Lock();

    order += 'h';

    // The others start when this thread has the mutex.
    machine.Threads.Yield();

    Expect(Thread::GetCurrent()->GetPriority() == ThreadPriority::Input);

    order += 'H';

    mutex.Unlock();

    // The urgent thread ran first, and the priority is gone.
    Expect(Thread::GetCurrent()->GetPriority() == ThreadPriority::Lowest);

    order += 'e';
  });
  FunctionWork betweenWork([&] {
    order += 'b';
  });
  FunctionWork urgentWork([&] {
    order += 'u';

    MutexGuard guard(mutex);

    order += 'U';
  });
  Thread holder("Holder", holderWork, ThreadPriority::Lowest);
  Thread between("Between", betweenWork, ThreadPriority::RealTime);
  Thread urgent("Urgent", urgentWork, ThreadPriority::Input);

  machine.Boot();

  Assert(machine.Threads.Start(holder).HasValue());

  machine.Threads.Yield();

  Expect(order == "h");

  machine.StartTogether({&between, &urgent});

  machine.Threads.Join(holder);
  machine.Threads.Join(between);
  machine.Threads.Join(urgent);

  // The thread in between does not keep the urgent one waiting.
  Expect(order == "huHUbe");
}

TEST(MutexLendsAPriorityThroughOtherMutexes) {
  SchedulerMachine machine;
  Mutex outer;
  Mutex inner;
  Thread* innerHolder = nullptr;
  Thread* outerHolder = nullptr;
  bool isChecked = false;
  FunctionWork innerWork([&] {
    MutexGuard guard(inner);

    innerHolder = Thread::GetCurrent();

    while (!isChecked) {
      machine.Threads.Yield();
    }
  });
  FunctionWork outerWork([&] {
    MutexGuard outerGuard(outer);

    outerHolder = Thread::GetCurrent();

    MutexGuard innerGuard(inner);

    // Only the other holder's work is done. This one still has the priority.
    Expect(outerHolder->GetPriority() == ThreadPriority::High);
    Expect(innerHolder->GetPriority() == ThreadPriority::Low);
  });
  FunctionWork urgentWork([&] {
    MutexGuard guard(outer);

    Expect(outerHolder->GetPriority() == ThreadPriority::Normal);
  });
  Thread first("Inner", innerWork, ThreadPriority::Low);
  Thread second("Outer", outerWork);
  Thread urgent("Urgent", urgentWork, ThreadPriority::High);

  machine.Boot();

  Assert(machine.Threads.Start(first).HasValue());

  machine.Threads.Yield();

  Assert(innerHolder == &first);
  Assert(machine.Threads.Start(second).HasValue());

  while (first.GetPriority() != ThreadPriority::Normal) {
    machine.Threads.Yield();
  }

  Assert(outerHolder == &second);
  Assert(machine.Threads.Start(urgent).HasValue());

  while (second.GetPriority() != ThreadPriority::High) {
    machine.Threads.Yield();
  }

  Expect(first.GetPriority() == ThreadPriority::High);

  isChecked = true;

  machine.Threads.Join(first);
  machine.Threads.Join(second);
  machine.Threads.Join(urgent);
}

TEST(MutexKeepsAPriorityThatAnotherMutexStillNeeds) {
  SchedulerMachine machine;
  Mutex unwantedMutex;
  Mutex firstMutex;
  Mutex secondMutex;
  FunctionWork firstWork([&] {
    MutexGuard guard(firstMutex);
  });
  FunctionWork secondWork([&] {
    MutexGuard guard(secondMutex);
  });
  Thread first("First", firstWork, ThreadPriority::RealTime);
  Thread second("Second", secondWork, ThreadPriority::Input);

  machine.Boot();
  unwantedMutex.Lock();
  firstMutex.Lock();
  secondMutex.Lock();

  // Each runs right away, until it waits.
  Assert(machine.Threads.Start(first).HasValue());

  Expect(Thread::GetCurrent()->GetPriority() == ThreadPriority::RealTime);

  Assert(machine.Threads.Start(second).HasValue());

  Expect(Thread::GetCurrent()->GetPriority() == ThreadPriority::Input);

  secondMutex.Unlock();

  Expect(second.IsFinished());
  Expect(Thread::GetCurrent()->GetPriority() == ThreadPriority::RealTime);

  firstMutex.Unlock();

  Expect(first.IsFinished());
  Expect(Thread::GetCurrent()->GetPriority() == ThreadPriority::Normal);

  unwantedMutex.Unlock();

  machine.Threads.Join(first);
  machine.Threads.Join(second);
}

TEST(MutexLendsThePriorityToEveryHolderBeforeAnUrgentThread) {
  SchedulerMachine machine;
  Mutex mutex;
  std::string order;
  FunctionWork normalWork([&] {
    MutexGuard guard(mutex);

    Expect(Thread::GetCurrent()->GetPriority() == ThreadPriority::Input);

    order += 'n';
  });
  FunctionWork betweenWork([&] {
    order += 'b';
  });
  FunctionWork urgentWork([&] {
    MutexGuard guard(mutex);

    order += 'u';
  });
  Thread normal("Normal", normalWork);
  Thread between("Between", betweenWork, ThreadPriority::RealTime);
  Thread urgent("Urgent", urgentWork, ThreadPriority::Input);

  machine.Boot();
  mutex.Lock();

  Assert(machine.Threads.Start(normal).HasValue());

  machine.Threads.Yield();

  machine.StartTogether({&between, &urgent});

  // The normal thread came first and still gets the mutex first, but the one
  // in between has to wait for both.
  Expect(order.empty());

  // All of them are more urgent than this thread, as soon as it is unlocked.
  mutex.Unlock();

  Expect(order == "nub");

  machine.Threads.Join(normal);
  machine.Threads.Join(between);
  machine.Threads.Join(urgent);
}

TEST(MutexPanicsWhenThreadsWouldWaitForEachOther) {
  SchedulerMachine machine;
  Mutex firstMutex;
  Mutex secondMutex;
  Mutex thirdMutex;
  FunctionWork firstWork([&] {
    MutexGuard firstGuard(firstMutex);

    machine.Threads.Yield();

    MutexGuard secondGuard(secondMutex);
  });
  FunctionWork secondWork([&] {
    MutexGuard secondGuard(secondMutex);

    machine.Threads.Yield();

    MutexGuard thirdGuard(thirdMutex);
  });
  Thread first("First", firstWork);
  Thread second("Second", secondWork);

  machine.Boot();
  thirdMutex.Lock();
  machine.StartTogether({&first, &second});

  // Until both wait: the first for the second, and that one for this thread.
  for (int round = 0; round < 10; ++round) {
    machine.Threads.Yield();
  }

  ExpectPanic(firstMutex.Lock());

  thirdMutex.Unlock();

  machine.Threads.Join(first);
  machine.Threads.Join(second);
}

TEST(MutexMustBeUnlockedBeforeItsHolderFinishes) {
  SchedulerMachine machine;
  Mutex mutex;
  FunctionWork work([&] {
    mutex.Lock();

    ExpectPanic(machine.Threads.Exit());

    mutex.Unlock();
  });
  Thread thread("Holder", work);

  machine.Boot();

  Assert(machine.Threads.Start(thread).HasValue());

  machine.Threads.Join(thread);
}
