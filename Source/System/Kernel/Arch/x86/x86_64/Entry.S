// KernelVirtualBase must match Kernel.ld and Layout.hpp.
#define KernelVirtualBase 0xFFFFFFFF80000000
#define Physical(Symbol) ((Symbol) - KernelVirtualBase)

#define PagePresent  (1 << 0)
#define PageWritable (1 << 1)
#define PageLarge    (1 << 7)
#define ControlRegister0Paging        (1 << 31)
#define ControlRegister0WriteProtect  (1 << 16)
#define ControlRegister4PhysicalAddressExtension (1 << 5)
#define ExtendedFeatureEnableRegister 0xC0000080
#define ExtendedFeatureLongModeEnable (1 << 8)
#define CpuidExtendedFeatures         0x80000001
#define CpuidLongModeSupported        (1 << 29)

#define CodeSegmentSelector 0x08
#define DataSegmentSelector 0x10

.section .boot.text, "ax"
.code32
.global KernelEntry
.type KernelEntry, @function

KernelEntry:
  cli
  mov %eax, %edi          // bootloaderMagic: first System V argument
  mov %ebx, %esi          // bootInformation: second System V argument

  mov $0x80000000, %eax
  cpuid
  cmp $CpuidExtendedFeatures, %eax
  jb .LNoLongMode
  mov $CpuidExtendedFeatures, %eax
  cpuid
  test $CpuidLongModeSupported, %edx
  jz .LNoLongMode

  mov $Physical(BootPageMapLevel4), %eax
  mov %eax, %cr3
  mov %cr4, %eax
  or $ControlRegister4PhysicalAddressExtension, %eax
  mov %eax, %cr4
  mov $ExtendedFeatureEnableRegister, %ecx
  rdmsr
  or $ExtendedFeatureLongModeEnable, %eax
  wrmsr
  mov %cr0, %eax
  or $(ControlRegister0Paging | ControlRegister0WriteProtect), %eax
  mov %eax, %cr0

  lgdt BootGlobalDescriptorTablePointer
  ljmp $CodeSegmentSelector, $LongModeEntry

.LNoLongMode:
  cli
  hlt
  jmp .LNoLongMode
  .size KernelEntry, . - KernelEntry

  .code64
  .type LongModeEntry, @function

LongModeEntry:
  mov $DataSegmentSelector, %ax
  mov %ax, %ds
  mov %ax, %es
  mov %ax, %ss
  xor %ax, %ax
  mov %ax, %fs
  mov %ax, %gs
  movabs $HigherHalfEntry, %rax
  jmp *%rax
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
  lea BootStackTop(%rip), %rsp
  xor %ebp, %ebp
  mov %edi, %edi          // Upper halves are undefined after the mode switch;
  mov %esi, %esi          // 32-bit moves zero-extend.
  call Main

.LHaltForever:
  cli
  hlt
  jmp .LHaltForever
  .size HigherHalfEntry, . - HigherHalfEntry

  .section .data, "aw"
  .balign 4096

BootPageMapLevel4:
  .quad Physical(BootPageDirectoryPointerTableLow) \
      + (PageWritable | PagePresent)
  .fill 510, 8, 0
  .quad Physical(BootPageDirectoryPointerTableHigh) \
      + (PageWritable | PagePresent)

BootPageDirectoryPointerTableLow:
  .quad Physical(BootPageDirectory) + (PageWritable | PagePresent)
  .fill 511, 8, 0

BootPageDirectoryPointerTableHigh:
  .fill 510, 8, 0
  // Entry 510 maps 0xFFFFFFFF80000000.
  .quad Physical(BootPageDirectory) + (PageWritable | PagePresent)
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
