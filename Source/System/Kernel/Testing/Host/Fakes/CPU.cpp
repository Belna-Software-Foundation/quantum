/**
 * @file System/Kernel/Testing/Host/Fakes/CPU.cpp
 * @brief Implements the host fake of the x86 CPU control functions.
 * @details Each host thread stands in for one processor, with its own interrupt
 *          flag. @ref Kernel::Arch::x86::HaltForever panics instead of halting.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>

#include <Arch/x86/CPU.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The calling fake processor's interrupt flag.
     */
    thread_local bool InterruptsEnabled = true;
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
