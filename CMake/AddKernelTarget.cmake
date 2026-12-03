# AddKernelTarget(
#     NAME          Kernel
#     LINKER_SCRIPT Arch/x86/x86_64/Kernel.ld
#     SOURCES       Main.cpp Arch/x86/x86_64/Entry.asm
#     LIBRARIES     KernelLibrary Multiboot2Header
# )
#
# Links a freestanding ELF kernel image (<NAME>.elf) with its own linker script
# and writes a link map next to it. When grub-file is available, the image is
# checked for a valid Multiboot2 header after every link.

find_program(GrubFile NAMES grub-file grub2-file)
set(CMakeScriptDirectory ${CMAKE_CURRENT_LIST_DIR})

function(AddKernelTarget)
  cmake_parse_arguments(
    PARSE_ARGV 0 Argument
    ""
    "NAME;LINKER_SCRIPT"
    "SOURCES;LIBRARIES"
  )

  if(NOT Argument_NAME OR NOT Argument_LINKER_SCRIPT)
    message(
      FATAL_ERROR
      "AddKernelTarget: NAME and LINKER_SCRIPT are required."
    )
  endif()

  cmake_path(
    ABSOLUTE_PATH Argument_LINKER_SCRIPT
    BASE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  )

  add_executable(${Argument_NAME} ${Argument_SOURCES})
  set_target_properties(
    ${Argument_NAME} PROPERTIES
    SUFFIX .elf
    LINK_DEPENDS ${Argument_LINKER_SCRIPT}
  )

  target_link_libraries(
    ${Argument_NAME} PRIVATE
    KernelOptions
    ${Argument_LIBRARIES}
  )

  target_link_options(
    ${Argument_NAME} PRIVATE
    -T ${Argument_LINKER_SCRIPT}
    -Map=$<TARGET_FILE_DIR:${Argument_NAME}>/${Argument_NAME}.map
  )

  if(GrubFile)
    add_custom_command(
      TARGET ${Argument_NAME} POST_BUILD
      COMMAND
        ${CMAKE_COMMAND}
        -D GrubFile=${GrubFile}
        -D KernelImage=$<TARGET_FILE:${Argument_NAME}>
        -P ${CMakeScriptDirectory}/CheckMultiboot2.cmake
      VERBATIM
    )
  endif()
endfunction()
