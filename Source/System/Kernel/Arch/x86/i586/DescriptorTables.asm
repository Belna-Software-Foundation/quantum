/**
 * @file System/Kernel/Arch/x86/i586/DescriptorTables.asm
 * @brief Reloads the segment registers after a new GDT is loaded.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

.intel_syntax noprefix

.section .text, "ax"
.global LoadSegmentRegisters
.type LoadSegmentRegisters, @function

// void LoadSegmentRegisters(UInt32 codeSelector, UInt32 dataSelector)
LoadSegmentRegisters:
  mov eax, [esp + 8]
  mov ds, ax
  mov es, ax
  mov fs, ax
  mov gs, ax
  mov ss, ax

  // CS changes only through a far transfer: return to .LReloaded through
  // the new code segment.
  mov eax, [esp + 4]
  push eax
  mov eax, offset .LReloaded
  push eax
  retf

.LReloaded:
  ret

  .size LoadSegmentRegisters, . - LoadSegmentRegisters

  .section .note.GNU-stack, "", @progbits
