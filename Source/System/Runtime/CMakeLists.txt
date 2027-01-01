# The Runtime kit: what every program is linked with. It starts the program and
# makes its system calls.
#
# RuntimeOptions  how programs and their libraries are compiled
# Runtime         the library
# AddProgram()    links a program with it (CMake/AddProgram.cmake)

# Programs use only the headers of the kernel that are meant for both sides:
# those in Lib/, Processes/Handle.hpp and Processes/SystemCall.hpp.
cmake_path(
  SET KernelDirectory
  NORMALIZE ${CMAKE_CURRENT_SOURCE_DIR}/../Kernel
)

add_library(RuntimeOptions INTERFACE)
target_include_directories(
  RuntimeOptions INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${KernelDirectory}
  ${KernelDirectory}/Lib
)
target_compile_options(
  RuntimeOptions INTERFACE
  $<$<COMPILE_LANGUAGE:CXX>:
    -ffreestanding
    -fno-builtin
    -fno-exceptions
    -fno-rtti
    -fno-c++-static-destructors  # Nothing runs after a program's end.
    -fno-threadsafe-statics
    -nostdinc++
    -nostdlibinc
    -masm=intel
    -fpie  # A program must work at any address.
    -fvisibility=hidden
  >
  -fno-stack-protector
  -fno-asynchronous-unwind-tables
  -fno-unwind-tables
  -Wall
  -Wextra
)

add_library(
  Runtime STATIC
  Arch/${Architecture}/Relocations.cpp
  Arch/${Architecture}/Start.asm
  Arch/${Architecture}/SystemCalls.asm
  ObjectHandle.cpp
  Start.cpp
  SystemCalls.cpp
  # The compiler calls these functions in programs too.
  ${KernelDirectory}/Lib/CompilerSupport.cpp
)
target_link_libraries(Runtime PUBLIC RuntimeOptions)

set(
  ProgramLinkerScript
  ${CMAKE_CURRENT_SOURCE_DIR}/Arch/${Architecture}/Program.ld
  CACHE INTERNAL "The linker script of every program."
)
