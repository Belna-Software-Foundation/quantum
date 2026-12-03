# Host-side tools (Source/Tools/) run on the build machine, so they cannot be
# built by this project's cross toolchain: CMake allows one compiler per
# language per project. They are built as a separate CMake project with the
# host's default compiler, into Build/<Preset>/Tools, as part of every build.
#
# Kernel targets that run a tool at build time should depend on HostTools
# and use the executable from ${HostToolsDirectory}.

include(ExternalProject)

set(HostToolsDirectory ${CMAKE_BINARY_DIR}/Tools)

ExternalProject_Add(
  HostTools
  SOURCE_DIR ${PROJECT_SOURCE_DIR}/Source/Tools
  BINARY_DIR ${HostToolsDirectory}
  CMAKE_ARGS
    -DCMAKE_BUILD_TYPE=Release
  INSTALL_COMMAND ""
  BUILD_ALWAYS ON
  LOG_CONFIGURE ON
  LOG_BUILD ON
  LOG_OUTPUT_ON_FAILURE ON
)
