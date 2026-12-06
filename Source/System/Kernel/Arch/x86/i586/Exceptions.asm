/**
 * @file System/Kernel/Arch/x86/i586/Exceptions.asm
 * @brief The entry points of the CPU exception vectors.
 * @details Each vector's entry adds its address to `ExceptionEntries`.
 *          When it runs, it pushes a 0 in place of an error code if the
 *          processor pushes none, then its vector number, and jumps to
 *          `ExceptionCommon`. That saves the registers as an
 *          `ExceptionFrame`, calls `HandleException(frame)` on a 16-byte
 *          aligned stack, restores the registers and returns with `IRETD`.
 *          The double fault task starts at `DoubleFaultEntry` instead.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

.intel_syntax noprefix

// KernelDataSelector must match DescriptorTables.hpp.
.set KernelDataSelector, 0x10

.macro ExceptionEntry vector, hasErrorCode
  .type ExceptionEntry\vector, @function
ExceptionEntry\vector:
  .if \hasErrorCode == 0
  push 0
  .endif
  push \vector
  jmp ExceptionCommon
  .size ExceptionEntry\vector, . - ExceptionEntry\vector

  // Add the entry to ExceptionEntries; the vectors are listed in order.
  .pushsection .rodata.ExceptionEntries, "a"
  .long ExceptionEntry\vector
  .popsection
.endm

.section .rodata.ExceptionEntries, "a"
.balign 4
.global ExceptionEntries
.type ExceptionEntries, @object

ExceptionEntries:
.section .text, "ax"

// The vectors with an error code: 8, 10 to 14, 17, 21, 29 and 30.
ExceptionEntry 0, 0
ExceptionEntry 1, 0
ExceptionEntry 2, 0
ExceptionEntry 3, 0
ExceptionEntry 4, 0
ExceptionEntry 5, 0
ExceptionEntry 6, 0
ExceptionEntry 7, 0
ExceptionEntry 8, 1
ExceptionEntry 9, 0
ExceptionEntry 10, 1
ExceptionEntry 11, 1
ExceptionEntry 12, 1
ExceptionEntry 13, 1
ExceptionEntry 14, 1
ExceptionEntry 15, 0
ExceptionEntry 16, 0
ExceptionEntry 17, 1
ExceptionEntry 18, 0
ExceptionEntry 19, 0
ExceptionEntry 20, 0
ExceptionEntry 21, 1
ExceptionEntry 22, 0
ExceptionEntry 23, 0
ExceptionEntry 24, 0
ExceptionEntry 25, 0
ExceptionEntry 26, 0
ExceptionEntry 27, 0
ExceptionEntry 28, 0
ExceptionEntry 29, 1
ExceptionEntry 30, 1
ExceptionEntry 31, 0

  .type ExceptionCommon, @function

ExceptionCommon:
  // Clang assembles an Intel `push ds` as a 16-bit push, so the segment
  // registers are stored into slots instead.
  pushad
  sub esp, 16
  mov [esp + 12], ds
  mov [esp + 8], es
  mov [esp + 4], fs
  mov [esp], gs

  mov ax, KernelDataSelector
  mov ds, ax
  mov es, ax
  cld

  // EBX is callee-saved, so it still holds the frame after the call.
  mov ebx, esp
  and esp, -16
  sub esp, 12
  push ebx
  call HandleException
  mov esp, ebx

  mov gs, [esp]
  mov fs, [esp + 4]
  mov es, [esp + 8]
  mov ds, [esp + 12]
  add esp, 16
  popad
  add esp, 8              // The vector and the error code.
  iretd

  .size ExceptionCommon, . - ExceptionCommon

  .global DoubleFaultEntry
  .type DoubleFaultEntry, @function

DoubleFaultEntry:
  mov eax, [esp]          // The error code.
  and esp, -16
  sub esp, 12
  push eax
  call HandleDoubleFault

.LHaltForever:
  cli
  hlt
  jmp .LHaltForever

  .size DoubleFaultEntry, . - DoubleFaultEntry

  .section .rodata.ExceptionEntries, "a"
  .size ExceptionEntries, . - ExceptionEntries

  .section .note.GNU-stack, "", @progbits
