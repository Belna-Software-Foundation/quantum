// Multiboot2 header (Multiboot2 specification, section 3.1). Shared by every
// architecture: GRUB enters both the i586 and x86_64 kernels in 32-bit
// protected mode. The linker scripts place .multiboot2 first so the header
// lands within the first 32 KiB of the image.

#define Multiboot2HeaderMagic        0xE85250D6
#define Multiboot2ArchitectureI386   0
#define Multiboot2HeaderTagEnd       0

.section .multiboot2, "a"
.balign 8

Multiboot2HeaderStart:
  .long Multiboot2HeaderMagic
  .long Multiboot2ArchitectureI386
  .long Multiboot2HeaderEnd - Multiboot2HeaderStart
  .long 0x100000000 \
      - (Multiboot2HeaderMagic \
      + Multiboot2ArchitectureI386 \
      + (Multiboot2HeaderEnd - Multiboot2HeaderStart))

  .balign 8
  .short Multiboot2HeaderTagEnd
  .short 0
  .long 8

Multiboot2HeaderEnd:

.section .note.GNU-stack, "", @progbits
