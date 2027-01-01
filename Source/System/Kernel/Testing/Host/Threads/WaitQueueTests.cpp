/**
 * @file System/Kernel/Testing/Host/Threads/WaitQueueTests.cpp
 * @brief Implements tests for the @ref Kernel::WaitQueue.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <Arch.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/WaitQueue.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief A count that threads wait for, as a queue between a producer and
   *        its consumers would have.
   */
  struct Supply {
      /**
       * @brief Guards @ref Count.
       */
      Spinlock Lock;

      /**
       * @brief The threads that wait for @ref Count to be above 0.
       */
      WaitQueue NotEmpty {Lock};

      /**
       * @brief How many there are to take.
       */
      int Count = 0;

      /**
       * @brief Takes one, waiting until there is one.
       */
      void Take() {
        SpinlockGuard guard(Lock);

        while (Count == 0) {
          NotEmpty.Wait();
        }

        --Count;
      }

      /**
       * @brief Adds one and wakes a waiting thread.
       */
      void Add() {
        SpinlockGuard guard(Lock);

        ++Count;
        NotEmpty.WakeOne();
      }
  };
}

TEST(WaitQueueWakesThreadsInTheOrderTheyCame) {
  SchedulerMachine machine;
  Supply supply;
  std::string order;
  FunctionWork firstWork([&] {
    supply.Take();

    order += 'a';
  });
  FunctionWork secondWork([&] {
    supply.Take();

    order += 'b';
  });
  Thread first("First", firstWork);
  Thread second("Second", secondWork);

  machine.Boot();

  Assert(machine.Threads.Start(first).HasValue());
  Assert(machine.Threads.Start(second).HasValue());

  machine.Threads.Yield();

  Expect(!supply.NotEmpty.IsEmpty());

  // Waiting threads take no turns.
  machine.Threads.Yield();

  Expect(order.empty());

  supply.Add();
  machine.Threads.Join(first);

  Expect(order == "a");
  Expect(!second.IsFinished());

  supply.Add();
  machine.Threads.Join(second);

  Expect(order == "ab");
  Expect(supply.NotEmpty.IsEmpty());
}

TEST(WaitQueueWakesEveryThread) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  bool open = false;
  int passed = 0;
  FunctionWork work([&] {
    SpinlockGuard guard(lock);

    while (!open) {
      queue.Wait();
    }

    ++passed;
  });
  Thread threads[] = {{"One", work}, {"Two", work}, {"Three", work}};

  machine.Boot();

  for (Thread& thread : threads) {
    Assert(machine.Threads.Start(thread).HasValue());
  }

  machine.Threads.Yield();

  {
    SpinlockGuard guard(lock);

    // Being woken without cause, a thread goes back to waiting.
    queue.WakeAll();

    Expect(queue.IsEmpty());
  }

  machine.Threads.Yield();

  Expect(passed == 0);
  Expect(!queue.IsEmpty());

  {
    SpinlockGuard guard(lock);

    open = true;
    queue.WakeAll();
  }

  for (Thread& thread : threads) {
    machine.Threads.Join(thread);
  }

  Expect(passed == 3);
}

TEST(WaitQueueHoldsTheLockAgainAfterWaiting) {
  SchedulerMachine machine;
  Supply supply;
  int interrupts = 0;

  machine.Boot();
  machine.SetIdleInterrupt([&] {
    ++interrupts;

    if (interrupts == 5) {
      supply.Add();
    }
  });

  {
    SpinlockGuard guard(supply.Lock);

    supply.NotEmpty.Wait();

    Expect(supply.Lock.IsLocked());
    Expect(!Arch::AreInterruptsEnabled());
    Expect(supply.Count == 1);
  }

  Expect(interrupts == 5);
  Expect(!supply.Lock.IsLocked());
  Expect(Arch::AreInterruptsEnabled());
}

TEST(WaitQueueLosesNoWakeUps) {
  constexpr int Rounds = 1000;

  SchedulerMachine machine;
  Supply requests;
  Supply replies;
  int served = 0;
  FunctionWork work([&] {
    while (served < Rounds) {
      requests.Take();

      ++served;

      replies.Add();
    }
  });
  Thread server("Server", work);

  machine.Boot();

  Assert(machine.Threads.Start(server).HasValue());

  // Neither thread ever yields: each runs only while the other waits.
  for (int round = 0; round < Rounds; ++round) {
    requests.Add();
    replies.Take();
  }

  machine.Threads.Join(server);

  Expect(served == Rounds);
}

TEST(WaitQueueAllowsWakingAnEmptyQueue) {
  Spinlock lock;
  WaitQueue queue(lock);
  SpinlockGuard guard(lock);

  queue.WakeOne();
  queue.WakeAll();

  Expect(queue.IsEmpty());
}

TEST(WaitQueuePanicsWithoutItsLock) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);

  machine.Boot();

  ExpectPanic(queue.Wait());
  ExpectPanic(queue.WakeOne());
  ExpectPanic(queue.WakeAll());
}

TEST(WaitQueuePanicsBeforeTheSchedulerStarts) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  SpinlockGuard guard(lock);

  ExpectPanic(queue.Wait());
}

TEST(WaitQueuePanicsInsideAnotherLock) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);

  machine.Boot();

  // Interrupts are disabled already, as in a handler or another lock.
  InterruptGuard guard;

  lock.Lock();

  ExpectPanic(queue.Wait());
}
