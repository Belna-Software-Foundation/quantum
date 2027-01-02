/**
 * @file System/Kernel/Testing/Host/Threads/SchedulerTests.cpp
 * @brief Implements tests for the @ref Kernel::Scheduler and its threads.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <Arch.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/FairQueue.hpp>
#include <Threads/RunTimer.hpp>
#include <Threads/Scheduler.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Threads/WaitQueue.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Threads that are always busy, and how many ticks each has used.
   */
  struct BusyThreads {
      /**
       * @brief The machine, whose boot thread waits for the others.
       */
      SchedulerMachine& Machine;

      /**
       * @brief The ticks to use, all threads together.
       */
      int Limit;

      /**
       * @brief The ticks each thread has used.
       */
      std::vector<int> Ticks;

      /**
       * @brief The thread that used each tick, by number.
       */
      std::vector<Size> Order;

      /**
       * @brief Runs the threads until the ticks are used up.
       * @param priorities The priority of each thread.
       */
      void Run(const std::vector<ThreadPriority>& priorities) {
        std::vector<std::unique_ptr<FunctionWork>> work;
        std::vector<std::unique_ptr<Thread>> threads;

        Ticks.assign(priorities.size(), 0);

        // So that none runs before all of them are ready.
        Arch::DisableInterrupts();

        for (Size number = 0; number < priorities.size(); ++number) {
          work.push_back(std::make_unique<FunctionWork>([this, number] {
            while (Order.size() < Size(Limit)) {
              ++Ticks[number];
              Order.push_back(number);
              Machine.Tick();
            }
          }));
          threads.push_back(
            std::make_unique<Thread>("Busy", *work.back(), priorities[number])
          );

          Assert(Machine.Threads.Start(*threads.back()).HasValue());
        }

        Arch::EnableInterrupts();

        for (const std::unique_ptr<Thread>& thread : threads) {
          Machine.Threads.Join(*thread);
        }
      }
  };
}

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
  Scheduler::SwitchIfRequested();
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
  constexpr UInt32 TimeSlice = FairQueue::TargetLatency / 2;

  SchedulerMachine machine;
  std::string order;
  FunctionWork firstWork([&] {
    for (UInt32 tick = 0; tick < TimeSlice * 2; ++tick) {
      order += 'a';
      machine.Tick();
    }
  });
  FunctionWork secondWork([&] {
    for (UInt32 tick = 0; tick < TimeSlice * 2; ++tick) {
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

  std::string firstSlice(TimeSlice, 'a');
  std::string secondSlice(TimeSlice, 'b');

  Expect(order == firstSlice + secondSlice + firstSlice + secondSlice);
}

TEST(SchedulerGivesEachTurnAWholeTimeSlice) {
  constexpr UInt32 TimeSlice = FairQueue::TargetLatency / 2;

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
  for (UInt32 tick = 1; tick < TimeSlice; ++tick) {
    machine.Tick();
  }

  Expect(ticks == 0);

  machine.Threads.Yield();

  Expect(ticks == TimeSlice);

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

  for (UInt32 tick = 0; tick < FairQueue::TargetLatency * 3; ++tick) {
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

  for (UInt32 tick = 0; tick < FairQueue::TargetLatency * 2; ++tick) {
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

TEST(SchedulerRejectsAPriorityThatDoesNotExist) {
  SchedulerMachine machine;
  FunctionWork work([] {});
  Thread thread("Worker", work, static_cast<ThreadPriority>(32));

  machine.Boot();

  ExpectPanic(static_cast<void>(machine.Threads.Start(thread)));
}

TEST(SchedulerSharesTheProcessorByPriority) {
  constexpr int TickCount = 200'000;

  // The priorities and their weights.
  const std::vector<ThreadPriority> priorities = {
    ThreadPriority::Low,
    ThreadPriority::Normal,
    static_cast<ThreadPriority>(13),
    static_cast<ThreadPriority>(14),
    ThreadPriority::High
  };
  const std::vector<double> weights = {48, 225, 573, 783, 1024};
  double allWeights = 0;

  for (double weight : weights) {
    allWeights += weight;
  }

  SchedulerMachine machine;
  BusyThreads busy {machine, TickCount, {}, {}};

  machine.Boot();
  busy.Run(priorities);

  for (Size number = 0; number < weights.size(); ++number) {
    double expected = TickCount * weights[number] / allWeights;

    Expect(busy.Ticks[number] > expected * 0.98);
    Expect(busy.Ticks[number] < expected * 1.02);
  }
}

TEST(SchedulerGivesEveryThreadATurnWithinTheTargetLatency) {
  for (Size count : {2, 3, 7, 24}) {
    SchedulerMachine machine;
    BusyThreads busy {machine, 2000, {}, {}};
    std::vector<Size> lastTicks(count, 0);

    machine.Boot();
    busy.Run(std::vector<ThreadPriority>(count, ThreadPriority::Normal));

    for (Size tick = 0; tick < busy.Order.size(); ++tick) {
      Size& last = lastTicks[busy.Order[tick]];

      Expect(tick - last <= FairQueue::TargetLatency);

      last = tick;
    }
  }
}

TEST(SchedulerLetsNoThreadMakeUpForTimeItWaited) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  int total = 0;
  int ticks = 0;
  int ticksSinceWoken = 0;
  int longestTurn = 0;
  int turn = 0;
  FunctionWork waitingWork([&] {
    {
      SpinlockGuard guard(lock);

      queue.Wait();
    }

    while (total < 30'000) {
      ++total;
      ++ticks;
      ++turn;
      longestTurn = std::max(longestTurn, turn);
      machine.Tick();
    }
  });
  FunctionWork busyWork([&] {
    while (total < 30'000) {
      ++total;
      turn = 0;

      if (total > 20'000) {
        ++ticksSinceWoken;
      }

      machine.Interrupt([&] {
        machine.CountTick();

        if (total == 20'000) {
          SpinlockGuard guard(lock);

          queue.WakeOne();
        }
      });
    }
  });
  Thread waiting("Waiting", waitingWork);
  Thread busy("Busy", busyWork);

  machine.Boot();

  Assert(machine.Threads.Start(waiting).HasValue());
  Assert(machine.Threads.Start(busy).HasValue());

  machine.Threads.Join(waiting);
  machine.Threads.Join(busy);

  // From then on, both get half, apart from a small lead.
  Expect(longestTurn <= int(FairQueue::TargetLatency));
  Expect(std::abs(ticks - ticksSinceWoken) <= int(FairQueue::TargetLatency));
}

TEST(SchedulerLetsNoNewThreadMakeUpForTimeBeforeItsStart) {
  SchedulerMachine machine;
  int turn = 0;
  bool finished = false;
  FunctionWork work([&] {
    while (!finished) {
      ++turn;
      machine.Tick();
    }
  });
  Thread late("Late", work);

  machine.Boot();

  for (int tick = 0; tick < 20'000; ++tick) {
    machine.Tick();
  }

  Assert(machine.Threads.Start(late).HasValue());

  machine.Tick();

  Expect(turn > 0);
  Expect(turn <= int(FairQueue::TargetLatency));

  finished = true;

  machine.Threads.Join(late);
}

TEST(SchedulerSwitchesToAnUrgentThreadWhenTheInterruptEnds) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  std::string order;
  auto makeWork = [&](char name) {
    return [&, name] {
      SpinlockGuard guard(lock);

      queue.Wait();

      order += name;
    };
  };
  FunctionWork normalWork(makeWork('n'));
  FunctionWork urgentWork(makeWork('u'));
  Thread normal("Normal", normalWork, ThreadPriority::High);
  Thread urgent("Urgent", urgentWork, ThreadPriority::RealTime);

  machine.Boot();

  Assert(machine.Threads.Start(normal).HasValue());
  Assert(machine.Threads.Start(urgent).HasValue());

  // Both wait now, the urgent one first.
  machine.Threads.Yield();

  Expect(order.empty());

  auto wakeOne = [&] {
    SpinlockGuard guard(lock);

    queue.WakeOne();

    order += 'i';
  };

  machine.Interrupt(wakeOne);

  Expect(order == "iu");

  // The other one waits until the boot thread's turn is over.
  machine.Interrupt(wakeOne);

  Expect(order == "iui");

  machine.Threads.Join(urgent);
  machine.Threads.Join(normal);

  Expect(order == "iuin");
}

TEST(SchedulerRunsRealTimeThreadsStrictlyByPriority) {
  SchedulerMachine machine;
  BusyThreads busy {machine, 300, {}, {}};

  machine.Boot();
  busy.Run(
    {
      ThreadPriority::High,
      ThreadPriority::RealTime,
      ThreadPriority::Input,
      ThreadPriority::Input
    }
  );

  // Each is ready all the time, so the two with the highest priority take
  // everything, in turns of the same length.
  Expect(busy.Ticks[0] <= 1);
  Expect(busy.Ticks[1] <= 1);
  Expect(std::abs(busy.Ticks[2] - busy.Ticks[3]) <= 4);
}

TEST(SchedulerLetsAnInterruptedRealTimeThreadFinishItsTurn) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  std::string order;
  auto makeWork = [&](char name) {
    return [&, name] {
      // The time slice of this priority is 4 ticks.
      for (int tick = 0; tick < 8; ++tick) {
        order += name;

        machine.Interrupt([&] {
          machine.CountTick();

          SpinlockGuard guard(lock);

          // During the first turn of the first thread.
          if (order == "aa") {
            queue.WakeOne();
          }
        });
      }
    };
  };
  FunctionWork firstWork(makeWork('a'));
  FunctionWork secondWork(makeWork('b'));
  FunctionWork urgentWork([&] {
    SpinlockGuard guard(lock);

    queue.Wait();

    order += 'U';
  });
  Thread first("First", firstWork, ThreadPriority::Input);
  Thread second("Second", secondWork, ThreadPriority::Input);
  Thread urgent("Urgent", urgentWork, ThreadPriority::Critical);

  machine.Boot();

  machine.StartTogether({&first, &second, &urgent});

  machine.Threads.Join(first);
  machine.Threads.Join(second);
  machine.Threads.Join(urgent);

  Expect(order == "aaUaabbbbaaaabbbb");
}

TEST(SchedulerLeavesAMoreUrgentThreadAloneWhenALesserOneWakes) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  std::string order;
  FunctionWork lesserWork([&] {
    SpinlockGuard guard(lock);

    queue.Wait();

    order += 'l';
  });
  auto makeWork = [&](char name) {
    return [&, name] {
      order += name;

      machine.Interrupt([&] {
        SpinlockGuard guard(lock);

        queue.WakeOne();
      });

      order += name;
    };
  };
  FunctionWork firstWork(makeWork('a'));
  FunctionWork secondWork(makeWork('b'));
  Thread lesser("Lesser", lesserWork, ThreadPriority::RealTime);
  Thread first("First", firstWork, ThreadPriority::Input);
  Thread second("Second", secondWork, ThreadPriority::Input);

  machine.Boot();

  // It waits before this returns.
  Assert(machine.Threads.Start(lesser).HasValue());

  machine.StartTogether({&first, &second});

  machine.Threads.Join(lesser);
  machine.Threads.Join(first);
  machine.Threads.Join(second);

  Expect(order == "aabbl");
}

TEST(SchedulerYieldPassesOverThreadsWithALowerRealTimePriority) {
  SchedulerMachine machine;
  std::string order;
  auto makeWork = [&](char name) {
    return [&, name] {
      for (int round = 0; round < 2; ++round) {
        order += name;
        machine.Threads.Yield();
      }
    };
  };
  FunctionWork normalWork(makeWork('n'));
  FunctionWork lowWork(makeWork('l'));
  FunctionWork firstWork(makeWork('a'));
  FunctionWork secondWork(makeWork('b'));
  Thread normal("Normal", normalWork);
  Thread low("Low", lowWork, ThreadPriority::RealTime);
  Thread first("First", firstWork, ThreadPriority::Input);
  Thread second("Second", secondWork, ThreadPriority::Input);

  machine.Boot();

  machine.StartTogether({&normal, &low, &first, &second});

  machine.Threads.Join(normal);

  Expect(order == "ababllnn");

  machine.Threads.Join(low);
  machine.Threads.Join(first);
  machine.Threads.Join(second);
}

TEST(SchedulerRunsAnUrgentThreadAsSoonAsItIsReady) {
  SchedulerMachine machine;
  Spinlock lock;
  Spinlock outerLock;
  WaitQueue queue(lock);
  std::string order;
  FunctionWork work([&] {
    order += 's';

    SpinlockGuard guard(lock);

    queue.Wait();

    order += 'w';
  });
  Thread urgent("Urgent", work, ThreadPriority::RealTime);

  machine.Boot();

  Assert(machine.Threads.Start(urgent).HasValue());

  order += '1';

  {
    SpinlockGuard outerGuard(outerLock);

    {
      SpinlockGuard guard(lock);

      queue.WakeOne();

      order += '2';
    }

    // Not while this thread still holds a lock.
    order += '3';
  }

  order += '4';

  Expect(order == "s123w4");
  Expect(Arch::AreInterruptsEnabled());

  machine.Threads.Join(urgent);
}

TEST(SchedulerRunsAWokenThreadSoonWhileAnotherIsBusy) {
  const ThreadPriority priorities[] = {
    ThreadPriority::Low,
    ThreadPriority::Normal
  };

  for (ThreadPriority priority : priorities) {
    constexpr int TickCount = 10'000;

    SchedulerMachine machine;
    Spinlock lock;
    WaitQueue queue(lock);
    int now = 0;
    int wakeTime = 0;
    int longestWait = 0;
    bool isWaiting = false;
    int rounds = 0;
    FunctionWork shortWork([&] {
      while (now < TickCount) {
        {
          SpinlockGuard guard(lock);

          isWaiting = true;

          while (isWaiting) {
            queue.Wait();
          }
        }

        longestWait = std::max(longestWait, now - wakeTime);
        ++rounds;
        machine.Work(RunTimer::PartsPerTick / 10);
      }
    });
    FunctionWork busyWork([&] {
      while (now < TickCount || isWaiting) {
        machine.Work(RunTimer::PartsPerTick / 4);
      }
    });
    Thread shortThread("Short", shortWork, priority);
    Thread busyThread("Busy", busyWork);

    // What the thread waits for happens every 10 ticks, long before the turn
    // of the busy one is over.
    machine.TickAction = [&] {
      SpinlockGuard guard(lock);

      ++now;

      if (now % 10 == 0 && isWaiting) {
        wakeTime = now;
        isWaiting = false;
        queue.WakeOne();
      }
    };

    machine.Boot();
    machine.StartTogether({&shortThread, &busyThread});

    machine.Threads.Join(shortThread);
    machine.Threads.Join(busyThread);

    Expect(rounds > 100);

    if (priority == ThreadPriority::Normal) {
      Expect(longestWait == 0);
    } else {
      // One in the background waits for its turn.
      Expect(longestWait > 0);
      Expect(longestWait <= int(FairQueue::TargetLatency));
    }
  }
}

TEST(SchedulerCountsTimeBetweenTicks) {
  constexpr int TickCount = 20'000;

  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  int now = 0;
  bool isWaiting = false;
  UInt64 hiddenTime = 0;
  UInt64 busyTime = 0;

  // It starts right after a tick and waits again just before the next one, so
  // no tick ever finds it running.
  FunctionWork hiddenWork([&] {
    while (now < TickCount) {
      {
        SpinlockGuard guard(lock);

        isWaiting = true;

        while (isWaiting) {
          queue.Wait();
        }
      }

      UInt32 untilTick = RunTimer::PartsPerTick - machine.PartsSinceTick;

      if (untilTick > 24) {
        machine.Work(untilTick - 24);

        hiddenTime += untilTick - 24;
      }
    }
  });
  FunctionWork busyWork([&] {
    while (now < TickCount || isWaiting) {
      machine.Work(8);

      busyTime += 8;
    }
  });
  Thread hidden("Hidden", hiddenWork);
  Thread busy("Busy", busyWork);

  machine.TickAction = [&] {
    SpinlockGuard guard(lock);

    ++now;

    if (isWaiting) {
      isWaiting = false;
      queue.WakeOne();
    }
  };

  machine.Boot();
  machine.StartTogether({&hidden, &busy});

  machine.Threads.Join(hidden);
  machine.Threads.Join(busy);

  // Half each is fair, and it gets no more than that.
  Expect(hiddenTime > 0);
  Expect(hiddenTime * 100 <= (hiddenTime + busyTime) * 52);
}

TEST(SchedulerComparesThreadsByTheTimeUsedUntilNow) {
  SchedulerMachine machine;
  Spinlock lock;
  WaitQueue queue(lock);
  bool hasRun = false;
  FunctionWork work([&] {
    SpinlockGuard guard(lock);

    queue.Wait();

    hasRun = true;
  });
  Thread thread("Waiting", work);

  machine.Boot();

  Assert(machine.Threads.Start(thread).HasValue());

  machine.Threads.Yield();

  // More than a tick, but the last tick only counted the first part of it.
  machine.Work(RunTimer::PartsPerTick * 3 / 2);

  {
    SpinlockGuard guard(lock);

    queue.WakeOne();
  }

  Expect(hasRun);

  machine.Threads.Join(thread);
}
