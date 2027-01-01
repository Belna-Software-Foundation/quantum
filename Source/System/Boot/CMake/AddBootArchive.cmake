# AddBootArchive(
#     NAME      BootFiles
#     FILE      Files.tar
#     DIRECTORY Files
#     PROGRAMS  Hello
# )
#
# Makes an archive (FILE) of everything in DIRECTORY, and of the programs as
# Programs/<Name>, without symbols. PROGRAMS are targets made with AddProgram().
# The same files always make the same archive, byte for byte.
#
# Target properties, for AddBootImage():
#   ArchiveFile      the path of the archive
#   ArchivePrograms  the names of the programs in it

# GNU tar, whose options leave out everything that differs between machines.
find_program(Tar NAMES gtar tar REQUIRED)
find_program(ObjectCopy NAMES llvm-objcopy REQUIRED)

function(AddBootArchive)
  cmake_parse_arguments(
    PARSE_ARGV 0 Argument
    ""
    "NAME;FILE;DIRECTORY"
    "PROGRAMS"
  )

  if(NOT Argument_NAME OR NOT Argument_FILE OR NOT Argument_DIRECTORY)
    message(
      FATAL_ERROR
      "AddBootArchive: NAME, FILE and DIRECTORY are required."
    )
  endif()

  cmake_path(ABSOLUTE_PATH Argument_DIRECTORY)

  set(ArchiveFile ${CMAKE_CURRENT_BINARY_DIR}/${Argument_FILE})
  set(StagingDirectory ${CMAKE_CURRENT_BINARY_DIR}/${Argument_NAME})

  file(GLOB_RECURSE Files CONFIGURE_DEPENDS ${Argument_DIRECTORY}/*)

  set(CopyPrograms)
  foreach(Program IN LISTS Argument_PROGRAMS)
    list(
      APPEND CopyPrograms
      COMMAND
        ${ObjectCopy} --strip-all
        $<TARGET_FILE:${Program}>
        ${StagingDirectory}/Programs/${Program}
    )
  endforeach()

  add_custom_command(
    OUTPUT ${ArchiveFile}
    # Start over, so that nothing stays that was deleted.
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${StagingDirectory}
    COMMAND
      ${CMAKE_COMMAND} -E copy_directory
      ${Argument_DIRECTORY}
      ${StagingDirectory}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${StagingDirectory}/Programs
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
      --directory=${StagingDirectory}
      .
    DEPENDS ${Files} ${Argument_PROGRAMS}
    COMMENT "Building ${Argument_FILE}"
    VERBATIM
  )

  add_custom_target(${Argument_NAME} ALL DEPENDS ${ArchiveFile})
  set_target_properties(
    ${Argument_NAME} PROPERTIES
    ArchiveFile ${ArchiveFile}
    ArchivePrograms "${Argument_PROGRAMS}"
  )
endfunction()
