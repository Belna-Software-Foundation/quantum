# AddProgram(
#     NAME      Hello
#     SOURCES   Main.cpp
#     LIBRARIES SomeKit
# )
#
# Links a program (<NAME>.elf) with the Runtime kit. The boot image gets a copy
# without symbols, as the file /Programs/<NAME>. LIBRARIES is optional.
#
# The global property QuantumPrograms lists the targets of all programs.

function(AddProgram)
  cmake_parse_arguments(PARSE_ARGV 0 Argument "" "NAME" "SOURCES;LIBRARIES")

  if(NOT Argument_NAME OR NOT Argument_SOURCES)
    message(FATAL_ERROR "AddProgram: NAME and SOURCES are required.")
  endif()

  add_executable(${Argument_NAME} ${Argument_SOURCES})
  set_target_properties(
    ${Argument_NAME} PROPERTIES
    SUFFIX .elf
    LINK_DEPENDS ${ProgramLinkerScript}
  )
  target_link_libraries(
    ${Argument_NAME} PRIVATE
    ${Argument_LIBRARIES}
    Runtime
  )

  # Passed straight to ld.lld (see CMAKE_CXX_LINK_EXECUTABLE in the toolchain
  # files).
  target_link_options(
    ${Argument_NAME} PRIVATE
    -T ${ProgramLinkerScript}
    -nostdlib
    -pie
    --no-dynamic-linker
    -zdefs  # Attached, since CMake drops a repeated "-z".
    -ztext  # The code is read-only, so it can not be corrected.
    -znorelro  # Would need another change of protection while it runs.
    -zmax-page-size=0x1000
    --build-id=none
  )

  set_property(GLOBAL APPEND PROPERTY QuantumPrograms ${Argument_NAME})
endfunction()
