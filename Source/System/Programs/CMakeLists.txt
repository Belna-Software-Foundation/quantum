# The programs that come with the system, one folder each.

list(
  APPEND CMAKE_MODULE_PATH
  ${CMAKE_CURRENT_SOURCE_DIR}/../../Libraries/Runtime/CMake
)
include(AddProgram)

add_subdirectory(Hello)
