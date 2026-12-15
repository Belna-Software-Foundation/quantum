/**
 * @file System/Kernel/Testing/Host/Time/ClockTests.cpp
 * @brief Implements tests for the @ref Kernel::Clock.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>
#include <vector>

#include <Testing/Framework/Test.hpp>
#include <Time/Clock.hpp>

using namespace Kernel;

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
