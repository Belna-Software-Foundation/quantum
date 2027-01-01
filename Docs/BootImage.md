# The Boot Image

Quantum starts from a bootable CD image, `Build/<Preset>/Quantum.iso`. Every
build makes it. This page explains what is in it, how it is put together and
what happens with its parts at boot.

`Source/System/Boot/CMakeLists.txt` is the list of what goes in. Change the
image there.

## What is in it

| File in the image | What it is | Where it comes from |
|---|---|---|
| (boot sector and modules) | GRUB, the bootloader | `grub-mkrescue` |
| `/boot/grub/grub.cfg` | GRUB's configuration | `Source/System/Boot/Grub/Grub.cfg.in` |
| `/boot/Kernel.elf` | The kernel | `Source/System/Kernel/` |
| `/boot/Files.tar` | The files that programs can use | See below |

`Files.tar` holds everything in `Source/System/Boot/Files/`, and every program
as `Programs/<Name>`. A file has the same path in the archive as in the running
system: `Files/Welcome.txt` becomes `/Welcome.txt`.

Programs are never linked into the kernel. The kernel reads them from their
files, as it would from a disk.

## How it is built

1. Each `AddProgram()` in `Source/System/Programs/` links a program and adds it
   to the list of all programs.
2. `AddBootArchive()` copies `Files/` and the programs, without their symbols,
   to one folder, and makes `Files.tar` of it. Owners and times are fixed, so
   the same files always make the same archive.
3. `AddBootImage()` fills in the name of the first program in `Grub.cfg.in`,
   and copies the configuration, the kernel and the archive to another folder.
   `grub-mkrescue` makes the image of that one.

Both folders are made from nothing each time, so a file that was deleted or
renamed can't stay behind. They are `BootFiles` and `BootImage` in
`Build/<Preset>/Source/System/Boot/`, if you want to see what went in.

Without `grub-mkrescue`, CMake warns, and the build makes everything but the
image.

## What happens at boot

1. The BIOS starts GRUB, which reads its configuration.
2. GRUB loads the kernel where the kernel's file says, and `Files.tar` as a
   *module*: a file that it puts anywhere in memory, under the name `Files`.
3. GRUB starts the kernel, and tells it where the memory map, the kernel's
   options and the module are (`Multiboot2Information`).
4. The kernel marks the module's memory as used, so nothing overwrites it, and
   mounts the archive at `/` (`TarFileSystem`). It is not copied; files are
   read from where GRUB put them.
5. The kernel starts the program that the option `FirstProgram` names.

Without an archive or a first program, the kernel says so and goes on.

## Options of the kernel

What follows the kernel's file in `Grub.cfg.in` are its options, written
`Name=Value` with spaces in between. A value can't contain a space.

| Option | Value |
|---|---|
| `FirstProgram` | The path of the program to start, such as `/Programs/Hello` |

Kernel code finds them with `BootOptions::Find()`.

## Changing it

- **Add a file:** put it in `Source/System/Boot/Files/`.
- **Add a program:** see "Writing a program" in the [README](../README.md).
- **Start another program first:** change `FIRST_PROGRAM` in
  `Source/System/Boot/CMakeLists.txt`. CMake stops with an error if there is no
  such program.
