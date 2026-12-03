# KernelOptions: compile and link settings shared by every piece of
# kernel code. Architecture flags (-march, -mcmodel, ...) live in the toolchain
# files; everything here is about building freestanding C++ without a runtime.

add_library(KernelOptions INTERFACE)

target_compile_features(KernelOptions INTERFACE cxx_std_20)

# The kernel is its own codebase: includes are rooted at its folder, e.g.
# #include <Memory/PageAllocator.hpp>.
target_include_directories(
  KernelOptions INTERFACE
  ${PROJECT_SOURCE_DIR}/Source/System/Kernel
)

# QUANTUM_ARCH_<FAMILY> (QUANTUM_ARCH_X86) selects the arch in
# Source/System/Kernel/Arch.hpp; QUANTUM_ARCH_<VARIANT>
# (QUANTUM_ARCH_I586, QUANTUM_ARCH_X86_64) selects the variant within it.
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
    -fno-threadsafe-statics
    -nostdinc++
    -nostdlibinc
    -masm=intel  # Inline assembly is Intel syntax, like the .asm files.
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
