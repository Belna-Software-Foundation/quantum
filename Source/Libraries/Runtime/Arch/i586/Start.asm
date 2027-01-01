/**
 * @file Libraries/Runtime/Arch/i586/Start.asm
 * @brief Where every program starts.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

.intel_syntax noprefix

.section .text, "ax"
.global ProgramEntry
.type ProgramEntry, @function

// The kernel jumps here with an aligned, empty stack, a handle to the console
// in EBX and one to the folder with the files in ECX.
ProgramEntry:
  // The end of the chain of stack frames, for debuggers.
  xor ebp, ebp

  // Keeps the stack aligned to 16 bytes at the call.
  sub esp, 8
  push ecx
  push ebx
  call RunProgram

  .size ProgramEntry, . - ProgramEntry

  .section .note.GNU-stack, "", @progbits
