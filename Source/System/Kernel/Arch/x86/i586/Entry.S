// KernelVirtualBase must match Kernel.ld and Layout.hpp.
#define KernelVirtualBase 0xC0000000
#define Physical(Symbol) ((Symbol) - KernelVirtualBase)

#define PagePresent  (1 << 0)
#define PageWritable (1 << 1)
#define PageLarge    (1 << 7)
#define ControlRegister0Paging        (1 << 31)
#define ControlRegister0WriteProtect  (1 << 16)
#define ControlRegister4PageSizeExtensions (1 << 4)

.section .boot.text, "ax"
.code32
.global KernelEntry
.type KernelEntry, @function

KernelEntry:
  cli
  mov %eax, %edi
  mov %ebx, %esi

  mov $Physical(BootPageDirectory), %eax
  mov %eax, %cr3
  mov %cr4, %eax
  or $ControlRegister4PageSizeExtensions, %eax
  mov %eax, %cr4
  mov %cr0, %eax
  or $(ControlRegister0Paging | ControlRegister0WriteProtect), %eax
  mov %eax, %cr0

  mov $HigherHalfEntry, %eax
  jmp *%eax

  .size KernelEntry, . - KernelEntry

  .section .text, "ax"
  .type HigherHalfEntry, @function

HigherHalfEntry:
  mov $BootStackTop, %esp
  xor %ebp, %ebp
  sub $8, %esp            // Keep the stack 16-byte aligned at the call.
  push %esi               // bootInformation
  push %edi               // bootloaderMagic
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
