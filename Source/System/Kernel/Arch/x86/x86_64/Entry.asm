.intel_syntax noprefix

// KernelVirtualBase must match Kernel.ld and Layout.hpp.
.set KernelVirtualBase, 0xFFFFFFFF80000000

.set PagePresent, 1 << 0
.set PageWritable, 1 << 1
.set PageLarge, 1 << 7
.set PresentWritable, PagePresent | PageWritable
.set ControlRegister0Paging, 1 << 31
.set ControlRegister0WriteProtect, 1 << 16
.set ControlRegister4PhysicalAddressExtension, 1 << 5
.set ExtendedFeatureEnableRegister, 0xC0000080
.set ExtendedFeatureLongModeEnable, 1 << 8
.set CpuidExtendedFeatures, 0x80000001
.set CpuidLongModeSupported, 1 << 29

.set CodeSegmentSelector, 0x08
.set DataSegmentSelector, 0x10

.section .boot.text, "ax"
.code32
.global KernelEntry
.type KernelEntry, @function

KernelEntry:
  cli
  mov edi, eax            // bootloaderMagic: first System V argument
  mov esi, ebx            // bootInformation: second System V argument

  mov eax, 0x80000000
  cpuid
  cmp eax, CpuidExtendedFeatures
  jb .LNoLongMode
  mov eax, CpuidExtendedFeatures
  cpuid
  test edx, CpuidLongModeSupported
  jz .LNoLongMode

  mov eax, offset BootPageMapLevel4 - KernelVirtualBase
  mov cr3, eax
  mov eax, cr4
  or eax, ControlRegister4PhysicalAddressExtension
  mov cr4, eax
  mov ecx, ExtendedFeatureEnableRegister
  rdmsr
  or eax, ExtendedFeatureLongModeEnable
  wrmsr
  mov eax, cr0
  or eax, ControlRegister0Paging | ControlRegister0WriteProtect
  mov cr0, eax

  lgdt [BootGlobalDescriptorTablePointer]
  ljmp CodeSegmentSelector, offset LongModeEntry

.LNoLongMode:
  cli
  hlt
  jmp .LNoLongMode
  .size KernelEntry, . - KernelEntry

  .code64
  .type LongModeEntry, @function

LongModeEntry:
  mov ax, DataSegmentSelector
  mov ds, eax
  mov es, eax
  mov ss, eax
  xor ax, ax
  mov fs, eax
  mov gs, eax
  movabs rax, offset HigherHalfEntry
  jmp rax
  .size LongModeEntry, . - LongModeEntry

  .section .boot.rodata, "a"
  .balign 8

BootGlobalDescriptorTable:
  .quad 0                         // Null
  .quad 0x00AF9A000000FFFF        // 0x08: 64-bit code, ring 0
  .quad 0x00CF92000000FFFF        // 0x10: data, ring 0

BootGlobalDescriptorTableEnd:
BootGlobalDescriptorTablePointer:
  .short BootGlobalDescriptorTableEnd - BootGlobalDescriptorTable - 1
  .long BootGlobalDescriptorTable

  .section .text, "ax"
  .type HigherHalfEntry, @function

HigherHalfEntry:
  lea rsp, [rip + BootStackTop]
  xor ebp, ebp
  mov edi, edi            // Upper halves are undefined after the mode switch;
  mov esi, esi            // 32-bit moves zero-extend.
  call Main

.LHaltForever:
  cli
  hlt
  jmp .LHaltForever
  .size HigherHalfEntry, . - HigherHalfEntry

  .section .data, "aw"
  .balign 4096

BootPageMapLevel4:
  .quad BootPageDirectoryPointerTableLow - KernelVirtualBase + PresentWritable
  .fill 510, 8, 0
  .quad BootPageDirectoryPointerTableHigh - KernelVirtualBase + PresentWritable

BootPageDirectoryPointerTableLow:
  .quad BootPageDirectory - KernelVirtualBase + PresentWritable
  .fill 511, 8, 0

BootPageDirectoryPointerTableHigh:
  .fill 510, 8, 0
  // Entry 510 maps 0xFFFFFFFF80000000.
  .quad BootPageDirectory - KernelVirtualBase + PresentWritable
  .quad 0

BootPageDirectory:
  .set Index, 0
  .rept 512
  .quad (Index << 21) | PageLarge | PageWritable | PagePresent
  .set Index, Index + 1
  .endr

  .section .bss, "aw", @nobits
  .balign 16

BootStack:
  .skip 16384

BootStackTop:
  .section .note.GNU-stack, "", @progbits
