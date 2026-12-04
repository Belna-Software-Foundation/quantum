# Boot protocol integration: Multiboot2, loaded by GRUB.
#
# Multiboot2Header  object library linked into the kernel image.
# BootImage         bootable ISO at Build/<Preset>/Quantum.iso (BIOS GRUB;
#                   also UEFI where GRUB's EFI files are installed).

add_library(Multiboot2Header OBJECT Multiboot2/Multiboot2Header.asm)

find_program(GrubMakeRescue NAMES grub-mkrescue grub2-mkrescue)

if(NOT GrubMakeRescue)
  message(
    WARNING
    "grub-mkrescue not found: Quantum.iso will not be built "
    "(install grub-pc-bin, grub-common and xorriso)."
  )
  return()
endif()

set(ImageRoot ${CMAKE_CURRENT_BINARY_DIR}/ImageRoot)
set(BootImageFile ${CMAKE_BINARY_DIR}/Quantum.iso)

configure_file(Grub/Grub.cfg ${ImageRoot}/boot/grub/grub.cfg COPYONLY)

add_custom_command(
  OUTPUT ${BootImageFile}
  COMMAND
    ${CMAKE_COMMAND} -E copy
    $<TARGET_FILE:Kernel>
    ${ImageRoot}/boot/Kernel.elf
  COMMAND
    ${CMAKE_COMMAND}
    -D GrubMakeRescue=${GrubMakeRescue}
    -D ImageRoot=${ImageRoot}
    -D BootImage=${BootImageFile}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/MakeBootImage.cmake
  DEPENDS Kernel ${ImageRoot}/boot/grub/grub.cfg
  COMMENT "Building Quantum.iso"
  VERBATIM
)

add_custom_target(BootImage ALL DEPENDS ${BootImageFile})
