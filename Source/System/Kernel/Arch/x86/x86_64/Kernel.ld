/* x86_64 kernel image: loaded at 1 MiB physical, runs at -2 GiB virtual.
   KernelVirtualBase must match Entry.asm and Layout.hpp. */

ENTRY(KernelEntry)

KernelPhysicalBase = 0x00100000;
KernelVirtualBase = 0xFFFFFFFF80000000;

SECTIONS {
  . = KernelPhysicalBase;

  /* Runs before paging: linked at its physical address. The Multiboot2
      header must be within the first 32 KiB of the file. */
  .boot : {
    KEEP(*(.multiboot2))
    *(.boot.text)
    *(.boot.rodata)
  }

  . += KernelVirtualBase;
  . = ALIGN(4K);
  KernelImageStart = .;

  .text : AT(ADDR(.text) - KernelVirtualBase) {
    *(.text .text.*)
  }

  .rodata ALIGN(4K) : AT(ADDR(.rodata) - KernelVirtualBase) {
    *(.rodata .rodata.*)
  }

  .init_array ALIGN(8) : AT(ADDR(.init_array) - KernelVirtualBase) {
    InitializerArrayStart = .;
    KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
    KEEP(*(.init_array))
    InitializerArrayEnd = .;
  }
  /* Nothing runs global constructors yet. Fail the link rather than leave
      objects silently uninitialized. */
  ASSERT(
    InitializerArrayEnd == InitializerArrayStart,
    "global constructors are not supported yet (see .init_array)"
  )

  .data ALIGN(4K) : AT(ADDR(.data) - KernelVirtualBase) {
    *(.data .data.*)
  }

  .bss ALIGN(4K) : AT(ADDR(.bss) - KernelVirtualBase) {
    *(COMMON)
    *(.bss .bss.*)
  }

  . = ALIGN(4K);
  KernelImageEnd = .;

  /DISCARD/ : {
    *(.comment)
    *(.note .note.*)
    *(.eh_frame .eh_frame_hdr)
  }
}
