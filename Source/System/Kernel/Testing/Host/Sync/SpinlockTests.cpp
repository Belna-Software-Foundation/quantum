/**
 * @file System/Kernel/Testing/Host/Sync/SpinlockTests.cpp
 * @brief Implements tests for @ref Kernel::Spinlock locking and interrupt
 *        handling.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>
#include <vector>

#include <Arch.hpp>
#include <Sync/Spinlock.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

TEST(SpinlockDisablesInterruptsWhileHeld) {
  Spinlock lock;

  Arch::EnableInterrupts();
  lock.Lock();

  Expect(!Arch::AreInterruptsEnabled());

  lock.Unlock();

  Expect(Arch::AreInterruptsEnabled());
}

TEST(SpinlockLeavesInterruptsDisabledIfTheyWere) {
  Spinlock lock;

  Arch::DisableInterrupts();
  lock.Lock();
  lock.Unlock();

  Expect(!Arch::AreInterruptsEnabled());

  Arch::EnableInterrupts();
}

TEST(SpinlockSerializesThreads) {
  constexpr int ThreadCount = 4;
  constexpr int IncrementsPerThread = 20'000;

  Spinlock lock;
  int counter = 0;
  std::vector<std::thread> threads;

  for (int thread = 0; thread < ThreadCount; ++thread) {
    threads.emplace_back([&] {
      for (int step = 0; step < IncrementsPerThread; ++step) {
        lock.Lock();
        ++counter;
        lock.Unlock();
      }
    });
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  Expect(counter == ThreadCount * IncrementsPerThread);
}
