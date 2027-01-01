# KernelOptions: compile and link settings shared by every piece of
# kernel code. Architecture flags (-march, -mcmodel, ...) live in the toolchain
# files; everything here is about building freestanding C++ without a runtime.

add_library(KernelOptions INTERFACE)

# The kernel is its own codebase: includes are rooted at its folder, e.g.
# #include <Memory/PageAllocator.hpp>. The only libraries it uses are Core and
# KernelInterface.
cmake_path(SET KernelDirectory NORMALIZE ${CMAKE_CURRENT_LIST_DIR}/..)
target_include_directories(KernelOptions INTERFACE ${KernelDirectory})
target_link_libraries(KernelOptions INTERFACE Core KernelInterface)

# QUANTUM_ARCH_<FAMILY> (QUANTUM_ARCH_X86) selects the arch in Arch.hpp;
# QUANTUM_ARCH_<VARIANT> (QUANTUM_ARCH_I586) selects the variant within it.
string(TOUPPER "${ArchitectureFamily}" ArchitectureFamilyUpper)
string(TOUPPER "${Architecture}" ArchitectureUpper)
target_compile_definitions(
  KernelOptions INTERFACE
  QUANTUM_ARCH_${ArchitectureFamilyUpper}
  QUANTUM_ARCH_${ArchitectureUpper}
)

target_compile_options(
  KernelOptions INTERFACE
  $<$<COMPILE_LANGUAGE:CXX>:
    -ffreestanding
    -fno-builtin
    -fno-exceptions
    -fno-rtti
    -fno-c++-static-destructors  # Globals live as long as the kernel runs.
    -fno-threadsafe-statics
    -nostdinc++
    -nostdlibinc
    -masm=intel  # Inline assembly is Intel syntax, like the .asm files.
    -flto        # So hot arch primitives defined in .cpp files inline.
  >
  -fno-pic
  -fno-pie
  -fno-stack-protector
  -fno-asynchronous-unwind-tables
  -fno-unwind-tables
  -Wall
  -Wextra
)

# Passed straight to ld.lld (see CMAKE_CXX_LINK_EXECUTABLE in the toolchain
# files).
target_link_options(
  KernelOptions INTERFACE
  -nostdlib
  -static
  -z max-page-size=0x1000
  --build-id=none
)
