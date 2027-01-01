/**
 * @file System/Kernel/Testing/Host/Threads/SchedulerTests.cpp
 * @brief Implements tests for the @ref Kernel::Scheduler and its threads.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>
#include <vector>

#include <Arch.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/Scheduler.hpp>
#include <Threads/WaitQueue.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(SchedulerRunsThreadsInTurn) {
  SchedulerMachine machine;
  std::string order;
  FunctionWork firstWork([&] {
    for (int round = 0; round < 3; ++round) {
      order += 'a';
      machine.Threads.Yield();
    }
  });
  FunctionWork secondWork([&] {
    for (int round = 0; round < 3; ++round) {
      order += 'b';
      machine.Threads.Yield();
    }
  });
  Thread first("First", firstWork);
  Thread second("Second", secondWork);

  machine.Boot();

  Assert(machine.Threads.Start(first).HasValue());
  Assert(machine.Threads.Start(second).HasValue());

  // Starting a thread does not run it.
  Expect(order.empty());

  machine.Threads.Join(first);
  machine.Threads.Join(second);

  Expect(order == "ababab");
}

TEST(SchedulerReportsTheCurrentThread) {
  SchedulerMachine machine;
  const Thread* seen = nullptr;
  bool interruptsEnabled = false;
  FunctionWork work([&] {
    seen = Thread::GetCurrent();
    interruptsEnabled = Arch::AreInterruptsEnabled();
  });
  Thread thread("Worker", work);

  Expect(Thread::GetCurrent() == nullptr);

  machine.Boot();

  Assert(Thread::GetCurrent() != nullptr);
  Expect(Thread::GetCurrent()->GetName() == std::string("Boot"));

  Assert(machine.Threads.Start(thread).HasValue());

  machine.Threads.Join(thread);

  Expect(seen == &thread);
  Expect(interruptsEnabled);
  Expect(Arch::AreInterruptsEnabled());
}

TEST(SchedulerYieldReturnsWhenNoOtherThreadIsReady) {
  SchedulerMachine machine;

  machine.Boot();
  machine.Threads.Yield();

  Expect(Arch::AreInterruptsEnabled());
}

TEST(SchedulerGivesStacksBack) {
  SchedulerMachine machine;
  int runs = 0;
  FunctionWork work([&] {
    ++runs;
  });

  machine.Boot();

  Size areaBefore = machine.Memory.Space.GetFreePageCount();

  for (int round = 0; round < 50; ++round) {
    Thread thread("Short", work);

    Assert(machine.Threads.Start(thread).HasValue());
    Expect(!thread.IsFinished());

    machine.Threads.Join(thread);
  }

  Expect(runs == 50);
  Expect(machine.Memory.Space.GetFreePageCount() == areaBefore);

  machine.Memory.Verify();
}

TEST(SchedulerLetsAThreadStartAnother) {
  SchedulerMachine machine;
  bool ran = false;
  FunctionWork innerWork([&] {
    ran = true;
  });
  Thread inner("Inner", innerWork);
  FunctionWork outerWork([&] {
    Expect(machine.Threads.Start(inner).HasValue());
  });
  Thread outer("Outer", outerWork);

  machine.Boot();

  Assert(machine.Threads.Start(outer).HasValue());

  machine.Threads.Join(outer);
  machine.Threads.Join(inner);

  Expect(ran);
}

TEST(SchedulerFinishesAThreadThatExits) {
  SchedulerMachine machine;
  bool returned = false;
  FunctionWork work([&] {
    machine.Threads.Exit();

    returned = true;
  });
  Thread thread("Exiting", work);

  machine.Boot();

  Assert(machine.Threads.Start(thread).HasValue());

  machine.Threads.Join(thread);

  Expect(!returned);
}

TEST(SchedulerReportsWhenThereIsNoMemoryForAStack) {
  SchedulerMachine machine;
  FunctionWork work([] {});
  Thread thread("Unlucky", work);

  machine.Boot();
  machine.Memory.Cache.DrainAll();

  std::vector<Page*> taken = AllocateEverything(machine.Memory.Allocator);
  Result<void> started = machine.Threads.Start(thread);

  Assert(started.HasError());
  Expect(started.GetError() == Error::OutOfMemory);

  FreeAll(machine.Memory.Allocator, taken);

  // The thread was not started, so it can be tried again.
  Assert(machine.Threads.Start(thread).HasValue());

  machine.Threads.Join(thread);
}

TEST(SchedulerSwitchesAtInterruptEndOnlyWhenAsked) {
  SchedulerMachine machine;
  bool ran = false;
  FunctionWork work([&] {
    ran = true;
  });
  Thread thread("Waiting", work);

  machine.Boot();

  Assert(machine.Threads.Start(thread).HasValue());

  // The boot thread is running, so the new one waits for its turn.
  Arch::DisableInterrupts();
  machine.Threads.HandleInterruptEnd();
  Arch::EnableInterrupts();

  Expect(!ran);

  machine.Threads.Join(thread);

  Expect(ran);
}

TEST(SchedulerJoinLetsOtherThreadsRun) {
  SchedulerMachine machine;
  std::string order;
  FunctionWork slowWork([&] {
    for (int round = 0; round < 3; ++round) {
      order += 's';
      machine.Threads.Yield();
    }
  });
  Thread slow("Slow", slowWork);
  FunctionWork joiningWork([&] {
    machine.Threads.Join(slow);

    order += 'j';
  });
  Thread joining("Joining", joiningWork);

  machine.Boot();

  Assert(machine.Threads.Start(joining).HasValue());
  Assert(machine.Threads.Start(slow).HasValue());

  machine.Threads.Join(joining);

  Expect(order == "sssj");
  Expect(slow.IsFinished());

  // Joining a finished thread returns at once.
  machine.Threads.Join(slow);
}

TEST(SchedulerIdlesUntilAnInterruptStartsAThread) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  std::string order;
  const char* interrupted = nullptr;
  FunctionWork work([&] {
    SpinlockGuard guard(lock);

    order += 't';
    queue.WakeOne();
  });
  Thread late("Late", work);

  machine.Boot();
  machine.SetIdleInterrupt([&] {
    interrupted = Thread::GetCurrent()->GetName();

    Expect(machine.Threads.Start(late).HasValue());

    // The switch waits until the handler is done.
    order += 'h';
  });

  {
    SpinlockGuard guard(lock);

    queue.Wait();
  }

  Expect(order == "ht");
  Expect(interrupted == std::string("Idle"));

  machine.Threads.Join(late);
}

TEST(SchedulerTakesTheProcessorFromABusyThread) {
  SchedulerMachine machine;
  std::string order;
  FunctionWork firstWork([&] {
    for (UInt32 tick = 0; tick < Scheduler::TimeSlice * 2; ++tick) {
      order += 'a';
      machine.Tick();
    }
  });
  FunctionWork secondWork([&] {
    for (UInt32 tick = 0; tick < Scheduler::TimeSlice * 2; ++tick) {
      order += 'b';
      machine.Tick();

      Expect(Arch::AreInterruptsEnabled());
    }
  });
  Thread first("First", firstWork);
  Thread second("Second", secondWork);

  machine.Boot();

  Assert(machine.Threads.Start(first).HasValue());
  Assert(machine.Threads.Start(second).HasValue());

  machine.Threads.Join(first);
  machine.Threads.Join(second);

  std::string firstSlice(Scheduler::TimeSlice, 'a');
  std::string secondSlice(Scheduler::TimeSlice, 'b');

  Expect(order == firstSlice + secondSlice + firstSlice + secondSlice);
}

TEST(SchedulerGivesEachTurnAWholeTimeSlice) {
  SchedulerMachine machine;
  UInt32 ticks = 0;
  bool finished = false;
  FunctionWork work([&] {
    while (!finished) {
      ++ticks;
      machine.Tick();
    }
  });
  Thread busy("Busy", work);

  machine.Boot();

  Assert(machine.Threads.Start(busy).HasValue());

  // Use up most of a time slice, then give the rest away.
  for (UInt32 tick = 1; tick < Scheduler::TimeSlice; ++tick) {
    machine.Tick();
  }

  Expect(ticks == 0);

  machine.Threads.Yield();

  Expect(ticks == Scheduler::TimeSlice);

  finished = true;

  machine.Threads.Join(busy);
}

TEST(SchedulerLetsALoneThreadRunPastItsTimeSlice) {
  SchedulerMachine machine;
  bool ran = false;
  FunctionWork work([&] {
    ran = true;
  });
  Thread late("Late", work);

  machine.Boot();

  for (UInt32 tick = 0; tick < Scheduler::TimeSlice * 3; ++tick) {
    machine.Tick();
  }

  Assert(machine.Threads.Start(late).HasValue());
  Expect(!ran);

  // The boot thread has had its time, so the next tick is the other's turn.
  machine.Tick();

  Expect(ran);

  machine.Threads.Join(late);
}

TEST(SchedulerIgnoresTicksBeforeItStarts) {
  SchedulerMachine machine;

  for (UInt32 tick = 0; tick < Scheduler::TimeSlice * 2; ++tick) {
    machine.Tick();
  }

  Expect(Thread::GetCurrent() == nullptr);
  Expect(Arch::AreInterruptsEnabled());
}

TEST(SchedulerPanicsOnMisuse) {
  SchedulerMachine machine;
  FunctionWork work([] {});
  Thread thread("Worker", work);

  ExpectPanic(static_cast<void>(machine.Threads.Start(thread)));
  ExpectPanic(machine.Threads.Yield());
  ExpectPanic(machine.Threads.Exit());
  ExpectPanic(static_cast<void>(thread.GetScheduler()));

  machine.Boot();

  ExpectPanic(machine.Threads.Initialize(machine.Memory.Space));
  ExpectPanic(machine.Threads.Join(thread));
  ExpectPanic(machine.Threads.Join(*Thread::GetCurrent()));

  // A thread that holds a spinlock has interrupts disabled.
  Arch::DisableInterrupts();

  ExpectPanic(machine.Threads.Yield());
  ExpectPanic(machine.Threads.Exit());

  Arch::EnableInterrupts();

  Assert(machine.Threads.Start(thread).HasValue());
  ExpectPanic(static_cast<void>(machine.Threads.Start(thread)));

  machine.Threads.Join(thread);

  ExpectPanic(static_cast<void>(machine.Threads.Start(thread)));
}
