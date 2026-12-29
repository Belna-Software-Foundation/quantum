/**
 * @file System/Kernel/Time/Clock.cpp
 * @brief Implements the clock that counts timer ticks and turns them into time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Panic.hpp>
#include <Sync/Atomic.hpp>
#include <Time/Clock.hpp>

namespace Kernel {
  Clock KernelClock;

  void Clock::Start() {
    KernelInterrupts.SetHandler(Arch::Timer::InterruptLine, *this);
    Arch::KernelTimer.Start(TickFrequency);
  }

  void Clock::HandleInterrupt() {
    Tick();
  }

  void Clock::Tick() {
    AtomicAdd(Ticks, 1, MemoryOrder::Relaxed);
  }

  UInt64 Clock::GetTicks() const {
    return AtomicLoad(Ticks, MemoryOrder::Relaxed);
  }

  UInt64 Clock::GetMilliseconds() const {
    return GetTicks() * (1000 / TickFrequency);
  }

  void Clock::Sleep(UInt64 milliseconds) const {
    if (!Arch::AreInterruptsEnabled()) {
      Panic("Clock::Sleep: interrupts are disabled");
    } else {
      // The next tick may come right away, so wait for one more.
      UInt64 end = GetMilliseconds() + milliseconds + 1;

      while (GetMilliseconds() < end) {
        Arch::WaitForInterrupt();
      }
    }
  }
}
