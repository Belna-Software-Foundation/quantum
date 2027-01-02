/**
 * @file System/Kernel/Testing/Host/Fakes/CPU.cpp
 * @brief Implements the host fake of the x86 CPU control functions.
 * @details Each host thread stands in for one processor, with its own interrupt
 *          flag. @ref Kernel::Arch::x86::HaltForever panics instead of halting.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <functional>
#include <thread>
#include <utility>

#include <Arch/x86/CPU.hpp>
#include <Panic.hpp>
#include <Testing/Host/Fakes/FakeCPU.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The calling fake processor's interrupt flag.
     */
    thread_local bool InterruptsEnabled = true;

    /**
     * @brief The calling fake processor's cycle counter.
     */
    thread_local UInt64 CycleCount = 0;

    /**
     * @brief What the calling fake processor does while it waits for an
     *        interrupt, if a test set anything.
     */
    thread_local std::function<void()> WaitAction;
  }

  void DisableInterrupts() {
    InterruptsEnabled = false;
  }

  void EnableInterrupts() {
    InterruptsEnabled = true;
  }

  bool AreInterruptsEnabled() {
    return InterruptsEnabled;
  }

  bool SaveAndDisableInterrupts() {
    bool wereEnabled = InterruptsEnabled;

    InterruptsEnabled = false;

    return wereEnabled;
  }

  void RestoreInterrupts(bool wereEnabled) {
    InterruptsEnabled = wereEnabled;
  }

  UInt64 ReadCycleCounter() {
    return CycleCount;
  }

  void SpinWaitHint() {
    std::this_thread::yield();
  }

  void WaitForInterrupt() {
    if (WaitAction) {
      WaitAction();
    } else {
      std::this_thread::yield();
    }
  }

  void HaltForever() {
    Panic("HaltForever called");
  }
}

namespace Kernel::Testing {
  void SetFakeWaitAction(std::function<void()> action) {
    Arch::x86::WaitAction = std::move(action);
  }

  void AdvanceFakeCycles(UInt64 cycles) {
    Arch::x86::CycleCount += cycles;
  }
}
