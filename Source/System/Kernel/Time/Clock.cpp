/**
 * @file System/Kernel/Time/Clock.cpp
 * @brief Implements the clock that counts timer ticks and turns them into time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Atomic.hpp>
#include <Panic.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Threads/Scheduler.hpp>
#include <Time/Clock.hpp>

namespace Kernel {
  Clock KernelClock;

  void Clock::Start(TimerDevice& timer) {
    timer.SetListener(*this);
    timer.SetFrequency(TickFrequency);

    if (!timer.Start()) {
      Panic("Clock::Start: the timer does not work");
    }
  }

  void Clock::HandleTick() {
    Tick();
    KernelScheduler.HandleTick();
  }

  void Clock::Tick() {
    SpinlockGuard guard(Lock);

    AtomicAdd(Ticks, 1, MemoryOrder::Relaxed);

    while (
      !Sleepers.IsEmpty() &&
      Sleepers.GetFirst()->WakeTime <= GetMilliseconds()
    ) {
      Sleeper& sleeper = *Sleepers.GetFirst();

      Sleepers.Remove(sleeper);

      sleeper.IsDue = true;
      sleeper.Queue.WakeOne();
    }
  }

  UInt64 Clock::GetTicks() const {
    return AtomicLoad(Ticks, MemoryOrder::Relaxed);
  }

  UInt64 Clock::GetMilliseconds() const {
    return GetTicks() * (1000 / TickFrequency);
  }

  void Clock::Sleep(UInt64 milliseconds) {
    if (!Arch::AreInterruptsEnabled()) {
      Panic("Clock::Sleep: interrupts are disabled");
    } else {
      SpinlockGuard guard(Lock);

      // The next tick may come right away, so wait for one more.
      Sleeper sleeper(Lock, GetMilliseconds() + milliseconds + 1);

      AddSleeper(sleeper);

      while (!sleeper.IsDue) {
        sleeper.Queue.Wait();
      }
    }
  }

  void Clock::AddSleeper(Sleeper& sleeper) {
    Sleeper* next = Sleepers.GetFirst();

    while (next != nullptr && next->WakeTime <= sleeper.WakeTime) {
      next = next->Next;
    }

    if (next == nullptr) {
      Sleepers.AddLast(sleeper);
    } else {
      Sleepers.AddBefore(sleeper, *next);
    }
  }
}
