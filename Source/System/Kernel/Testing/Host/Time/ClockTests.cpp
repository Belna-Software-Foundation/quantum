/**
 * @file System/Kernel/Testing/Host/Time/ClockTests.cpp
 * @brief Implements tests for the @ref Kernel::Clock.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>
#include <thread>
#include <vector>

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeTimer.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Time/Clock.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(ClockCountsTicksAsMilliseconds) {
  Clock clock;

  Expect(clock.GetTicks() == 0);
  Expect(clock.GetMilliseconds() == 0);

  for (UInt32 tick = 0; tick < Clock::TickFrequency; ++tick) {
    clock.Tick();
  }

  Expect(clock.GetTicks() == Clock::TickFrequency);
  Expect(clock.GetMilliseconds() == 1000);
}

TEST(ClockLosesNoTicksFromConcurrentTickers) {
  constexpr int ThreadCount = 4;
  constexpr int TicksPerThread = 20'000;

  Clock clock;
  std::vector<std::thread> threads;

  for (int thread = 0; thread < ThreadCount; ++thread) {
    threads.emplace_back([&] {
      for (int tick = 0; tick < TicksPerThread; ++tick) {
        clock.Tick();
      }
    });
  }

  // Read while the others tick: every value seen only grows.
  UInt64 last = 0;

  for (int read = 0; read < 1000; ++read) {
    UInt64 now = clock.GetTicks();

    Expect(now >= last);

    last = now;
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  Expect(clock.GetTicks() == UInt64(ThreadCount) * TicksPerThread);
}

TEST(ClockStartCountsTheTimersTicks) {
  FakeTimer timer;
  Clock clock;

  // Nobody listens yet.
  timer.Tick();
  clock.Start(timer);

  Expect(timer.GetState() == DeviceState::Running);
  Expect(timer.GetFrequency() == Clock::TickFrequency);
  Expect(clock.GetTicks() == 0);

  timer.Tick();
  timer.Tick();

  Expect(clock.GetTicks() == 2);
}

TEST(ClockStartPanicsWithoutAWorkingTimer) {
  FakeTimer missing;
  FakeTimer running;
  Clock clock;

  missing.IsPresent = false;

  Assert(running.Start().HasValue());

  ExpectPanic(clock.Start(missing));
  ExpectPanic(clock.Start(running));
}

TEST(ClockSleepWaitsForEnoughTicks) {
  SchedulerMachine machine;
  Clock clock;

  machine.Boot();
  machine.SetIdleInterrupt([&] {
    clock.Tick();
  });

  UInt64 before = clock.GetMilliseconds();

  clock.Sleep(5);

  // A tick may be partly over when the wait starts, so it takes one more.
  Expect(clock.GetMilliseconds() - before == 6);

  clock.Sleep(0);

  Expect(clock.GetMilliseconds() - before == 7);
}

TEST(ClockSleepLetsOtherThreadsRun) {
  SchedulerMachine machine;
  Clock clock;
  int rounds = 0;
  FunctionWork work([&] {
    for (; rounds < 10; ++rounds) {
      machine.Threads.Yield();
    }
  });
  Thread busy("Busy", work);

  machine.Boot();
  machine.SetIdleInterrupt([&] {
    clock.Tick();
  });

  Assert(machine.Threads.Start(busy).HasValue());

  clock.Sleep(1);

  // The processor idles, and so ticks here, only once the other is done.
  Expect(rounds == 10);
  Expect(busy.IsFinished());
}

TEST(ClockWakesSleepersInTheOrderTheirTimeComes) {
  SchedulerMachine machine;
  Clock clock;
  std::string order;
  FunctionWork longWork([&] {
    clock.Sleep(30);

    order += 'l';
  });
  FunctionWork shortWork([&] {
    clock.Sleep(10);

    order += 's';
  });
  FunctionWork middleWork([&] {
    clock.Sleep(20);

    order += 'm';
  });
  FunctionWork alsoMiddleWork([&] {
    clock.Sleep(20);

    order += 'n';
  });
  Thread threads[] = {
    {"Long", longWork},
    {"Short", shortWork},
    {"Middle", middleWork},
    {"Also middle", alsoMiddleWork}
  };

  machine.Boot();
  machine.SetIdleInterrupt([&] {
    clock.Tick();
  });

  for (Thread& thread : threads) {
    Assert(machine.Threads.Start(thread).HasValue());
  }

  for (Thread& thread : threads) {
    machine.Threads.Join(thread);
  }

  Expect(order == "smnl");
  Expect(clock.GetMilliseconds() == 31);
}

TEST(ClockSleepPanicsBeforeTheSchedulerStarts) {
  SchedulerMachine machine;
  Clock clock;

  ExpectPanic(clock.Sleep(1));
}

TEST(ClockSleepPanicsWithInterruptsDisabled) {
  Clock clock;

  Arch::DisableInterrupts();

  ExpectPanic(clock.Sleep(1));

  Arch::EnableInterrupts();
}
