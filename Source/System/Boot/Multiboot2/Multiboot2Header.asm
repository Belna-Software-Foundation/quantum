/**
 * @file System/Boot/Multiboot2/Multiboot2Header.asm
 * @brief The Multiboot2 header that lets GRUB load the kernel.
 * @details Multiboot2 header (Multiboot2 specification, section 3.1). GRUB
 *          enters the kernel in 32-bit protected mode. The linker script places
 *          `.multiboot2` first so the header lands within the first 32 KiB of
 *          the image. It has no instructions, so it needs no `.intel_syntax`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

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
