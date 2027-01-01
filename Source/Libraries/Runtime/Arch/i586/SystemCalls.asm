/**
 * @file Libraries/Runtime/Arch/i586/SystemCalls.asm
 * @brief Enters the kernel to make a system call.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

.intel_syntax noprefix

// This must match Interrupts.hpp in the kernel.
.set SystemCallVector, 48

.section .text, "ax"
.global EnterKernel
.type EnterKernel, @function

// UInt32 EnterKernel(
//   UInt32 call,
//   UInt32 first,
//   UInt32 second,
//   UInt32 third,
//   UInt32* result
// )
EnterKernel:
  push ebx
  mov eax, [esp + 8]
  mov ebx, [esp + 12]
  mov ecx, [esp + 16]
  mov edx, [esp + 20]

  // Changes EAX, to the error, and EDX, to the result.
  int SystemCallVector

  mov ecx, [esp + 24]
  mov [ecx], edx
  pop ebx
  ret

  .size EnterKernel, . - EnterKernel

  .section .note.GNU-stack, "", @progbits
