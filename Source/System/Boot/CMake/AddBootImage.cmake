# AddBootImage(
#     NAME          BootImage
#     FILE          Quantum.iso
#     CONFIGURATION Grub/Grub.cfg.in
#     KERNEL        Kernel
#     ARCHIVE       BootFiles
#     FIRST_PROGRAM Hello
# )
#
# Makes a bootable CD image, Build/<Preset>/<FILE>, with GRUB for machines with
# a BIOS, and also for UEFI where GRUB's files for it are installed. In it are:
#
#   /boot/grub/grub.cfg  CONFIGURATION, with @FirstProgram@ filled in
#   /boot/Kernel.elf     KERNEL, a target made with AddKernelTarget()
#   /boot/Files.tar      ARCHIVE, a target made with AddBootArchive()
#
# FIRST_PROGRAM is the program that the kernel starts, one of those in the
# archive. Without grub-mkrescue, this only warns, and makes no image.

find_program(GrubMakeRescue NAMES grub-mkrescue grub2-mkrescue)
set(BootCMakeDirectory ${CMAKE_CURRENT_LIST_DIR})

function(AddBootImage)
  cmake_parse_arguments(
    PARSE_ARGV 0 Argument
    ""
    "NAME;FILE;CONFIGURATION;KERNEL;ARCHIVE;FIRST_PROGRAM"
    ""
  )

  foreach(
    Required IN ITEMS NAME FILE CONFIGURATION KERNEL ARCHIVE FIRST_PROGRAM
  )
    if(NOT Argument_${Required})
      message(FATAL_ERROR "AddBootImage: ${Required} is required.")
    endif()
  endforeach()

  get_target_property(ArchiveFile ${Argument_ARCHIVE} ArchiveFile)
  get_target_property(ArchivePrograms ${Argument_ARCHIVE} ArchivePrograms)

  if(NOT Argument_FIRST_PROGRAM IN_LIST ArchivePrograms)
    message(
      FATAL_ERROR
      "AddBootImage: the first program, ${Argument_FIRST_PROGRAM}, is not in "
      "the archive ${Argument_ARCHIVE}."
    )
  endif()

  if(NOT GrubMakeRescue)
    message(
      WARNING
      "grub-mkrescue not found: ${Argument_FILE} will not be built "
      "(install grub-pc-bin, grub-common and xorriso)."
    )
    return()
  endif()

  set(ImageFile ${CMAKE_BINARY_DIR}/${Argument_FILE})
  set(StagingDirectory ${CMAKE_CURRENT_BINARY_DIR}/${Argument_NAME})
  set(ConfigurationFile ${CMAKE_CURRENT_BINARY_DIR}/Grub.cfg)

  set(FirstProgram ${Argument_FIRST_PROGRAM})
  configure_file(${Argument_CONFIGURATION} ${ConfigurationFile} @ONLY)

  add_custom_command(
    OUTPUT ${ImageFile}
    # Start over, so that nothing stays that was renamed.
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${StagingDirectory}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${StagingDirectory}/boot/grub
    COMMAND
      ${CMAKE_COMMAND} -E copy
      ${ConfigurationFile}
      ${StagingDirectory}/boot/grub/grub.cfg
    COMMAND
      ${CMAKE_COMMAND} -E copy
      $<TARGET_FILE:${Argument_KERNEL}>
      ${StagingDirectory}/boot/Kernel.elf
    COMMAND
      ${CMAKE_COMMAND} -E copy
      ${ArchiveFile}
      ${StagingDirectory}/boot/Files.tar
    COMMAND
      ${CMAKE_COMMAND}
      -D GrubMakeRescue=${GrubMakeRescue}
      -D ImageRoot=${StagingDirectory}
      -D BootImage=${ImageFile}
      -P ${BootCMakeDirectory}/MakeBootImage.cmake
    DEPENDS ${Argument_KERNEL} ${ArchiveFile} ${ConfigurationFile}
    COMMENT "Building ${Argument_FILE}"
    VERBATIM
  )

  add_custom_target(${Argument_NAME} ALL DEPENDS ${ImageFile})
  add_dependencies(${Argument_NAME} ${Argument_ARCHIVE})
endfunction()
