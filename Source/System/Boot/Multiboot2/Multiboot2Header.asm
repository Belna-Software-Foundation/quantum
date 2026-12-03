// Multiboot2 header (Multiboot2 specification, section 3.1). Shared by every
// architecture: GRUB enters both the i586 and x86_64 kernels in 32-bit
// protected mode. The linker scripts place .multiboot2 first so the header
// lands within the first 32 KiB of the image. It has no instructions, so it
// needs no .intel_syntax.

.set HeaderMagic, 0xE85250D6
.set ArchitectureI386, 0
.set HeaderLength, Multiboot2HeaderEnd - Multiboot2HeaderStart
.set EndTagType, 0

.section .multiboot2, "a"
.balign 8

Multiboot2HeaderStart:
  .long HeaderMagic
  .long ArchitectureI386
  .long HeaderLength
  .long 0x100000000 - (HeaderMagic + ArchitectureI386 + HeaderLength)

  .balign 8
  .short EndTagType
  .short 0
  .long 8

Multiboot2HeaderEnd:

.section .note.GNU-stack, "", @progbits
