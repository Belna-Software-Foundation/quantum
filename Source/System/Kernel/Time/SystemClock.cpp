/**
 * @file System/Kernel/Time/SystemClock.cpp
 * @brief The kernel's clock, driven by the timer interrupt.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Interrupts/Interrupts.hpp>
#include <Panic.hpp>
#include <Time/SystemClock.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The system clock.
     * @details Constant initialized: no constructor runs for globals.
     */
    Clock KSystemClock;

    /**
     * @brief Counts a tick of the timer.
     * @param context Unused.
     */
    void HandleTimerInterrupt(void* context) {
      static_cast<void>(context);

      KSystemClock.Tick();
    }
  }

  void InitializeSystemClock() {
    SetInterruptHandler(
      Arch::TimerInterruptLine,
      HandleTimerInterrupt,
      nullptr
    );
    Arch::StartTimer(Clock::TickFrequency);
  }

  const Clock& GetSystemClock() {
    return KSystemClock;
  }

  void Sleep(UInt64 milliseconds) {
    if (!Arch::AreInterruptsEnabled()) {
      Panic("Sleep: interrupts are disabled");
    } else {
      // The next tick may come right away, so wait for one more.
      UInt64 end = KSystemClock.GetMilliseconds() + milliseconds + 1;

      while (KSystemClock.GetMilliseconds() < end) {
        Arch::WaitForInterrupt();
      }
    }
  }
}
