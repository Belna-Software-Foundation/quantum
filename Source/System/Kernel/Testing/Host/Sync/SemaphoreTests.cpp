/**
 * @file System/Kernel/Testing/Host/Sync/SemaphoreTests.cpp
 * @brief Implements tests for the @ref Kernel::Semaphore.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <algorithm>
#include <string>

#include <Arch.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Sync/Semaphore.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/FairQueue.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(SemaphoreCountsItsPermits) {
  Semaphore semaphore(2);

  Expect(semaphore.TryAcquire());
  Expect(semaphore.TryAcquire());
  Expect(!semaphore.TryAcquire());

  semaphore.Release();

  Expect(semaphore.TryAcquire());
  Expect(!semaphore.TryAcquire());
}

TEST(SemaphoreLimitsHowManyThreadsGoOn) {
  SchedulerMachine machine;
  Semaphore semaphore(2);
  int inside = 0;
  int most = 0;
  int visits = 0;
  FunctionWork work([&] {
    for (int round = 0; round < 20; ++round) {
      semaphore.Acquire();

      ++inside;
      ++visits;
      most = std::max(most, inside);

      for (UInt32 tick = 0; tick < FairQueue::TargetLatency; ++tick) {
        machine.Tick();
      }

      --inside;

      semaphore.Release();
    }
  });
  Thread threads[] = {
    {"One", work},
    {"Two", work},
    {"Three", work},
    {"Four", work}
  };

  machine.Boot();

  for (Thread& thread : threads) {
    Assert(machine.Threads.Start(thread).HasValue());
  }

  for (Thread& thread : threads) {
    machine.Threads.Join(thread);
  }

  Expect(visits == 80);
  Expect(most == 2);
  Expect(semaphore.TryAcquire());
  Expect(semaphore.TryAcquire());
  Expect(!semaphore.TryAcquire());
}

TEST(SemaphoreGivesPermitsToThreadsInTheOrderTheyCame) {
  SchedulerMachine machine;
  Semaphore semaphore(0);
  std::string order;
  FunctionWork firstWork([&] {
    semaphore.Acquire();

    order += 'a';
  });
  FunctionWork secondWork([&] {
    semaphore.Acquire();

    order += 'b';
  });
  Thread first("First", firstWork);
  Thread second("Second", secondWork);

  machine.Boot();

  Assert(machine.Threads.Start(first).HasValue());
  Assert(machine.Threads.Start(second).HasValue());

  machine.Threads.Yield();
  semaphore.Release();

  // The permit is the first thread's already.
  Expect(!semaphore.TryAcquire());

  machine.Threads.Join(first);

  Expect(order == "a");

  semaphore.Release();
  machine.Threads.Join(second);

  Expect(order == "ab");
}

TEST(SemaphoreCountsEventsFromInterrupts) {
  SchedulerMachine machine;
  Semaphore events(0);
  int interrupts = 0;

  machine.Boot();

  // Nobody waits for the first two, but they are not missed.
  for (int event = 0; event < 2; ++event) {
    machine.Interrupt([&] {
      events.Release();
    });
  }

  events.Acquire();
  events.Acquire();

  machine.SetIdleInterrupt([&] {
    ++interrupts;
    events.Release();
  });

  events.Acquire();

  Expect(interrupts == 1);
  Expect(!events.TryAcquire());
}

TEST(SemaphorePanicsOnMisuse) {
  SchedulerMachine machine;
  Semaphore semaphore(1);
  Semaphore full(~UInt32(0));

  // There is no thread yet.
  ExpectPanic(semaphore.Acquire());

  machine.Boot();

  {
    // Even with a permit left: whether there is one is a matter of luck.
    InterruptGuard guard;

    ExpectPanic(semaphore.Acquire());
    Expect(semaphore.TryAcquire());

    semaphore.Release();
  }

  ExpectPanic(full.Release());
  Expect(Arch::AreInterruptsEnabled());
}
