/**
 * @file Libraries/Runtime/Arch/i586/Program.ld
 * @brief Lays out a program for i586.
 * @details
 *   The addresses start at 0, and the program corrects them when it runs. What
 *   it may write to is on pages of its own, so the kernel can make the others
 *   read-only.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

ENTRY(ProgramEntry)

SECTIONS {
  . = SIZEOF_HEADERS;

  .rel.dyn : {
    RelocationsStart = .;
    *(.rel.dyn)
    RelocationsEnd = .;
  }

  .rodata : {
    *(.rodata .rodata.*)
  }

  .text ALIGN(4K) : {
    *(.text .text.*)
  }

  /* What the program may write to starts here. The linker makes the first two
      sections, and would put them right after the code. */
  .dynamic ALIGN(4K) : {
    *(.dynamic)
  }

  .got : {
    *(.got .got.plt)
  }

  .init_array : {
    InitializersStart = .;
    KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
    KEEP(*(.init_array))
    InitializersEnd = .;
  }

  .data : {
    *(.data .data.*)
  }

  .bss : {
    *(COMMON)
    *(.bss .bss.*)
  }

  /DISCARD/ : {
    *(.comment)
    *(.note .note.*)
    *(.eh_frame .eh_frame_hdr)
  }
}
