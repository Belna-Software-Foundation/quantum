# Boot protocol integration: Multiboot2, loaded by GRUB.
#
# Multiboot2Header  object library linked into the kernel image.
# BootImage         bootable ISO at Build/<Preset>/Quantum.iso (BIOS GRUB;
#                   also UEFI where GRUB's EFI files are installed). It has the
#                   kernel and an archive that GRUB loads together with it: what
#                   is in Files/, and all programs in Programs/.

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

# GNU tar, whose options leave out everything that differs between machines.
find_program(Tar NAMES gtar tar REQUIRED)
find_program(ObjectCopy NAMES llvm-objcopy REQUIRED)

set(ImageRoot ${CMAKE_CURRENT_BINARY_DIR}/ImageRoot)
set(BootImageFile ${CMAKE_BINARY_DIR}/Quantum.iso)

set(FilesDirectory ${CMAKE_CURRENT_SOURCE_DIR}/Files)
set(ArchiveRoot ${CMAKE_CURRENT_BINARY_DIR}/ArchiveRoot)
set(ArchiveFile ${ImageRoot}/boot/Files.tar)

file(GLOB_RECURSE ArchivedFiles CONFIGURE_DEPENDS ${FilesDirectory}/*)

get_property(Programs GLOBAL PROPERTY QuantumPrograms)
set(CopyPrograms)
foreach(Program IN LISTS Programs)
  list(
    APPEND CopyPrograms
    COMMAND
      ${ObjectCopy} --strip-all
      $<TARGET_FILE:${Program}>
      ${ArchiveRoot}/Programs/${Program}
  )
endforeach()

configure_file(Grub/Grub.cfg ${ImageRoot}/boot/grub/grub.cfg COPYONLY)

add_custom_command(
  OUTPUT ${ArchiveFile}
  # Start over, so that nothing stays that was deleted.
  COMMAND ${CMAKE_COMMAND} -E rm -rf ${ArchiveRoot}
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${FilesDirectory} ${ArchiveRoot}
  COMMAND ${CMAKE_COMMAND} -E make_directory ${ArchiveRoot}/Programs
  ${CopyPrograms}
  COMMAND
    ${Tar}
    --create
    --file=${ArchiveFile}
    --format=ustar
    --sort=name
    --owner=0
    --group=0
    --numeric-owner
    --mode=u=rwX,go=rX
    --mtime=@0
    --directory=${ArchiveRoot}
    .
  DEPENDS ${ArchivedFiles} ${Programs}
  COMMENT "Building Files.tar"
  VERBATIM
)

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
  DEPENDS Kernel ${ArchiveFile} ${ImageRoot}/boot/grub/grub.cfg
  COMMENT "Building Quantum.iso"
  VERBATIM
)

add_custom_target(BootImage ALL DEPENDS ${BootImageFile})
