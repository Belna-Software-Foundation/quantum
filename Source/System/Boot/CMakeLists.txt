# What the system boots from: a bootable CD image, Build/<Preset>/Quantum.iso.
# This file lists what is in it. Docs/BootImage.md explains how it is put
# together, and what happens with its parts at boot.

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/CMake)
include(AddBootArchive)
include(AddBootImage)

# Makes the kernel's file one that a Multiboot2 bootloader can load. Linked into
# the kernel.
add_library(Multiboot2Header OBJECT Multiboot2/Multiboot2Header.asm)

# The files that programs can use, under the paths that they see: what is in
# Files/, and every program as /Programs/<Name>.
get_property(Programs GLOBAL PROPERTY QuantumPrograms)

AddBootArchive(
  NAME BootFiles
  FILE Files.tar
  DIRECTORY Files
  PROGRAMS ${Programs}
)

# The image: GRUB with its configuration, the kernel, and the files.
AddBootImage(
  NAME BootImage
  FILE Quantum.iso
  CONFIGURATION Grub/Grub.cfg.in
  KERNEL Kernel
  ARCHIVE BootFiles
  FIRST_PROGRAM Hello
)
