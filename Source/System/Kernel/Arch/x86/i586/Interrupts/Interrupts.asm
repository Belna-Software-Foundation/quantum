/**
 * @file System/Kernel/Arch/x86/i586/Interrupts/Interrupts.asm
 * @brief
 *   The entry points of the interrupt vectors: the CPU exceptions, the
 *   interrupt controller's lines and the system call.
 * @details
 *   Each vector's entry adds its address to `InterruptEntries`. When it runs,
 *   it pushes a 0 in place of an error code if the processor pushes none, then
 *   its vector number, and jumps to `InterruptCommon`. That saves the registers
 *   as an `InterruptFrame`, calls `HandleInterrupt(frame)` on a 16-byte aligned
 *   stack, restores the registers and returns with `IRETD`. The double fault
 *   task starts at `DoubleFaultEntry` instead.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright
 *   Copyright 2026 Belna Software Foundation.
 *   Licensed under GNU GPL v2. See LICENSE.md for details.
 */

.intel_syntax noprefix

// KernelDataSelector must match DescriptorTables.hpp.
.set KernelDataSelector, 0x10

.macro InterruptEntry vector, hasErrorCode
  .type InterruptEntry\vector, @function
InterruptEntry\vector:
  .if \hasErrorCode == 0
  push 0
  .endif
  push \vector
  jmp InterruptCommon
  .size InterruptEntry\vector, . - InterruptEntry\vector

  // Add the entry to InterruptEntries; the vectors are listed in order.
  .pushsection .rodata.InterruptEntries, "a"
  .long InterruptEntry\vector
  .popsection
.endm

.section .rodata.InterruptEntries, "a"
.balign 4
.global InterruptEntries
.type InterruptEntries, @object

InterruptEntries:
.section .text, "ax"

// The CPU exceptions. Those with an error code: 8, 10 to 14, 17, 21, 29 and
// 30.
InterruptEntry 0, 0
InterruptEntry 1, 0
InterruptEntry 2, 0
InterruptEntry 3, 0
InterruptEntry 4, 0
InterruptEntry 5, 0
InterruptEntry 6, 0
InterruptEntry 7, 0
InterruptEntry 8, 1
InterruptEntry 9, 0
InterruptEntry 10, 1
InterruptEntry 11, 1
InterruptEntry 12, 1
InterruptEntry 13, 1
InterruptEntry 14, 1
InterruptEntry 15, 0
InterruptEntry 16, 0
InterruptEntry 17, 1
InterruptEntry 18, 0
InterruptEntry 19, 0
InterruptEntry 20, 0
InterruptEntry 21, 1
InterruptEntry 22, 0
InterruptEntry 23, 0
InterruptEntry 24, 0
InterruptEntry 25, 0
InterruptEntry 26, 0
InterruptEntry 27, 0
InterruptEntry 28, 0
InterruptEntry 29, 1
InterruptEntry 30, 1
InterruptEntry 31, 0

// The interrupt controller's lines 0 to 15.
InterruptEntry 32, 0
InterruptEntry 33, 0
InterruptEntry 34, 0
InterruptEntry 35, 0
InterruptEntry 36, 0
InterruptEntry 37, 0
InterruptEntry 38, 0
InterruptEntry 39, 0
InterruptEntry 40, 0
InterruptEntry 41, 0
InterruptEntry 42, 0
InterruptEntry 43, 0
InterruptEntry 44, 0
InterruptEntry 45, 0
InterruptEntry 46, 0
InterruptEntry 47, 0

// The system call.
InterruptEntry 48, 0

  .type InterruptCommon, @function

InterruptCommon:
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
  call HandleInterrupt
  mov esp, ebx

  mov gs, [esp]
  mov fs, [esp + 4]
  mov es, [esp + 8]
  mov ds, [esp + 12]
  add esp, 16
  popad
  add esp, 8              // The vector and the error code.
  iretd

  .size InterruptCommon, . - InterruptCommon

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

  .section .rodata.InterruptEntries, "a"
  .size InterruptEntries, . - InterruptEntries

  .section .note.GNU-stack, "", @progbits
