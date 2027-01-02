/**
 * @file System/Kernel/Arch/x86/CPU.hpp
 * @brief Declares the x86 processor primitives: setup, interrupt control, the
 *        cycle counter, spin hints and halt.
 * @details Portable code reaches them as `Arch::...`; LTO inlines them into
 *          callers.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief
   *   Sets up this processor's descriptor tables, so CPU exceptions are
   *   reported instead of resetting the machine.
   * @details
   *   Loads the kernel's own segments (the bootloader's may be gone), a task
   *   state, and handlers for every exception; a page fault goes to
   *   @ref Kernel::HandlePageFault. Call once, on the boot processor, after
   *   @ref PhysicalMemory::InitializeDirectMap. Interrupts stay disabled. Debug
   *   builds then check that an exception reaches its handler and returns.
   */
  void InitializeCPU();

  /**
   * @brief Disables maskable interrupts on this processor (`CLI`).
   */
  void DisableInterrupts();

  /**
   * @brief Enables maskable interrupts on this processor (`STI`).
   */
  void EnableInterrupts();

  /**
   * @brief Tells whether maskable interrupts are enabled on this processor.
   * @return `true` if the interrupt flag (`EFLAGS.IF`) is set.
   */
  [[nodiscard]] bool AreInterruptsEnabled();

  /**
   * @brief Disables interrupts and returns whether they were enabled, for a
   *        later @ref RestoreInterrupts.
   * @details Nests correctly, unlike a plain disable/enable pair.
   * @return `true` if interrupts were enabled before the call.
   */
  [[nodiscard]] bool SaveAndDisableInterrupts();

  /**
   * @brief Undoes a @ref SaveAndDisableInterrupts call: re-enables interrupts
   *        if they were enabled before it, otherwise leaves them disabled.
   * @param wereEnabled The value @ref SaveAndDisableInterrupts returned.
   */
  void RestoreInterrupts(bool wereEnabled);

  /**
   * @brief Returns how many clock cycles this processor has counted (`RDTSC`).
   * @details
   *   For measuring times far shorter than a timer tick. The count starts at
   *   any value, each processor has its own, and how long a cycle takes depends
   *   on the processor.
   * @return The count, which only goes up.
   */
  [[nodiscard]] UInt64 ReadCycleCounter();

  /**
   * @brief Tells the processor the caller is spinning on a lock.
   * @details Uses `PAUSE`, which runs as a `NOP` on processors that predate it.
   */
  void SpinWaitHint();

  /**
   * @brief Waits for the next interrupt (`HLT`).
   * @details Returns after the interrupt's handler has run. With interrupts
   *          disabled it would never return, so call it with them enabled.
   */
  void WaitForInterrupt();

  /**
   * @brief Stops this processor for good: disables interrupts and halts,
   *        halting again if anything wakes it.
   */
  [[noreturn]] void HaltForever();
}
