/**
 * @file System/Kernel/Arch/x86/CPU.cpp
 * @brief Implements the x86 processor primitives shared by every subarch.
 * @details Primitives that are the same instruction on every x86 subarch.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/CPU.hpp>

namespace Kernel::Arch::x86 {
  void DisableInterrupts() {
    asm volatile("cli" : : : "memory");
  }

  void EnableInterrupts() {
    asm volatile("sti" : : : "memory");
  }

  bool SaveAndDisableInterrupts() {
    bool wereEnabled = AreInterruptsEnabled();

    DisableInterrupts();

    return wereEnabled;
  }

  void RestoreInterrupts(bool wereEnabled) {
    if (wereEnabled) {
      EnableInterrupts();
    }
  }

  void SpinWaitHint() {
    // PAUSE is encoded as REP NOP, which pre-Pentium 4 CPUs run as a NOP.
    asm volatile("pause");
  }

  void WaitForInterrupt() {
    asm volatile("hlt" : : : "memory");
  }

  void HaltForever() {
    for (;;) {
      asm volatile("cli\n\thlt" : : : "memory");
    }
  }
}
