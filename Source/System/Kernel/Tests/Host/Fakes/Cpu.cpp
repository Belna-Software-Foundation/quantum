/**
 * @file System/Kernel/Tests/Host/Fakes/Cpu.cpp
 * @brief Host fake of the x86 CPU control functions.
 * @details Each host thread stands in for one processor, with its own interrupt
 *          flag. `HaltForever()` panics instead of halting.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>

#include <Arch/x86/Cpu.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /** @brief The calling fake processor's interrupt flag. */
    thread_local bool KInterruptsEnabled = true;
  }

  void DisableInterrupts() {
    KInterruptsEnabled = false;
  }

  void EnableInterrupts() {
    KInterruptsEnabled = true;
  }

  bool AreInterruptsEnabled() {
    return KInterruptsEnabled;
  }

  bool SaveAndDisableInterrupts() {
    bool wereEnabled = KInterruptsEnabled;

    KInterruptsEnabled = false;

    return wereEnabled;
  }

  void RestoreInterrupts(bool wereEnabled) {
    KInterruptsEnabled = wereEnabled;
  }

  void SpinWaitHint() {
    std::this_thread::yield();
  }

  void WaitForInterrupt() {
    std::this_thread::yield();
  }

  void HaltForever() {
    Panic("HaltForever called");
  }
}
