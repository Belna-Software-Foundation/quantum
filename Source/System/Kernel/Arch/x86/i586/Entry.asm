.intel_syntax noprefix

// KernelVirtualBase must match Kernel.ld and Layout.hpp.
.set KernelVirtualBase, 0xC0000000

.set PagePresent, 1 << 0
.set PageWritable, 1 << 1
.set PageLarge, 1 << 7
.set ControlRegister0Paging, 1 << 31
.set ControlRegister0WriteProtect, 1 << 16
.set ControlRegister4PageSizeExtensions, 1 << 4

.section .boot.text, "ax"
.code32
.global KernelEntry
.type KernelEntry, @function

KernelEntry:
  cli
  mov edi, eax
  mov esi, ebx

  mov eax, offset BootPageDirectory - KernelVirtualBase
  mov cr3, eax
  mov eax, cr4
  or eax, ControlRegister4PageSizeExtensions
  mov cr4, eax
  mov eax, cr0
  or eax, ControlRegister0Paging | ControlRegister0WriteProtect
  mov cr0, eax

  mov eax, offset HigherHalfEntry
  jmp eax

  .size KernelEntry, . - KernelEntry

  .section .text, "ax"
  .type HigherHalfEntry, @function

HigherHalfEntry:
  mov esp, offset BootStackTop
  xor ebp, ebp
  sub esp, 8              // Keep the stack 16-byte aligned at the call.
  push esi                // bootInformation
  push edi                // bootloaderMagic
  call Main

.LHaltForever:
  cli
  hlt
  jmp .LHaltForever

  .size HigherHalfEntry, . - HigherHalfEntry

  .section .data, "aw"
  .balign 4096

BootPageDirectory:
  .set Index, 0
  .rept 4
  .long (Index << 22) | PageLarge | PageWritable | PagePresent
  .set Index, Index + 1
  .endr
  .fill (KernelVirtualBase >> 22) - 4, 4, 0
  .set Index, 0
  .rept 4
  .long (Index << 22) | PageLarge | PageWritable | PagePresent
  .set Index, Index + 1
  .endr
  .fill 1024 - (KernelVirtualBase >> 22) - 4, 4, 0

  .section .bss, "aw", @nobits
  .balign 16

BootStack:
  .skip 16384

BootStackTop:
  .section .note.GNU-stack, "", @progbits
