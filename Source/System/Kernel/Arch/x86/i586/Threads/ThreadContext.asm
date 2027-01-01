/**
 * @file System/Kernel/Arch/x86/i586/Threads/ThreadContext.asm
 * @brief Switches from one thread's stack to another's.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

.intel_syntax noprefix

.section .text, "ax"
.global SwitchStacks
.type SwitchStacks, @function

// void SwitchStacks(UIntPtr* savedStackPointer, UIntPtr nextStackPointer)
SwitchStacks:
  mov eax, [esp + 4]
  mov edx, [esp + 8]

  // The order must match InitialFrame in ThreadContext.cpp.
  push ebp
  push ebx
  push esi
  push edi

  mov [eax], esp
  mov esp, edx

  pop edi
  pop esi
  pop ebx
  pop ebp
  ret

  .size SwitchStacks, . - SwitchStacks

  .section .note.GNU-stack, "", @progbits
