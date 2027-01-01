/**
 * @file System/Kernel/Arch/x86/i586/Threads/UserMode.asm
 * @brief Jumps from the kernel to user code.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

.intel_syntax noprefix

// EFLAGS for user code: interrupts enabled, and bit 1, which is always set.
.set UserFlags, 0x202

.section .text, "ax"
.global JumpToUserCode
.type JumpToUserCode, @function

// void JumpToUserCode(
//   UIntPtr entryPoint,
//   UIntPtr stackTop,
//   UInt32 firstArgument,
//   UInt32 secondArgument,
//   UInt32 codeSelector,
//   UInt32 dataSelector
// )
JumpToUserCode:
  mov edi, [esp + 4]
  mov edx, [esp + 8]
  mov ebx, [esp + 12]
  mov ecx, [esp + 16]
  mov esi, [esp + 20]
  mov eax, [esp + 24]

  // Only a return from an interrupt goes to a less privileged ring, so build
  // the frame of one.
  push eax                // SS
  push edx                // ESP
  push UserFlags
  push esi                // CS
  push edi                // EIP

  mov ds, ax
  mov es, ax
  mov fs, ax
  mov gs, ax

  // Leave nothing of the kernel's in the registers.
  xor eax, eax
  xor edx, edx
  xor esi, esi
  xor edi, edi
  xor ebp, ebp
  iretd

  .size JumpToUserCode, . - JumpToUserCode

  .section .note.GNU-stack, "", @progbits
