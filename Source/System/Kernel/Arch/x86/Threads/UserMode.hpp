/**
 * @file System/Kernel/Arch/x86/Threads/UserMode.hpp
 * @brief Declares the way from the kernel to user mode.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The number that says in an ELF file that it is for this processor.
   */
  inline constexpr UInt16 ELFMachine = 3;

  /**
   * @brief Continues the calling thread as a program, in user mode.
   * @details
   *   There is no way back: the kernel gets the processor again when an
   *   interrupt, an exception or a system call enters it, at the top of the
   *   thread's kernel stack. What is on that stack now is overwritten then.
   *
   *   The program starts with interrupts enabled and every general register 0,
   *   except `ESP`, and `EBX` and `ECX`, which hold the arguments.
   * @param entryPoint The address of the first instruction.
   * @param stackTop One past the highest byte of the program's stack; 16-byte
   *                 aligned.
   * @param firstArgument What to pass to the program in `EBX`.
   * @param secondArgument What to pass to it in `ECX`.
   */
  [[noreturn]] void EnterUserMode(
    VirtualAddress entryPoint,
    VirtualAddress stackTop,
    UInt32 firstArgument,
    UInt32 secondArgument
  );
}
