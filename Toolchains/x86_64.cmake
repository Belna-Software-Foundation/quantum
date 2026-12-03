# Cross toolchain for 64-bit x86 (higher-half kernel, kernel code model).
# Selected by the x86_64-* presets; do not include this from project code.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(TargetTriple x86_64-unknown-none-elf)

if(NOT DEFINED CMAKE_CXX_COMPILER)
  set(CMAKE_CXX_COMPILER clang++)
endif()

if(NOT DEFINED CMAKE_ASM_COMPILER)
  set(CMAKE_ASM_COMPILER clang)
endif()

if(NOT DEFINED CMAKE_LINKER)
  set(CMAKE_LINKER ld.lld)
endif()

set(CMAKE_CXX_COMPILER_TARGET ${TargetTriple})
set(CMAKE_ASM_COMPILER_TARGET ${TargetTriple})

# The kernel never touches FPU or SIMD state; interrupts may clobber below the
# stack pointer, so no red zone; the kernel lives in the top 2 GiB.
string(
  JOIN " " CMAKE_CXX_FLAGS_INIT
  -march=x86-64
  -mno-red-zone
  -mcmodel=kernel
  -mno-sse
  -mno-mmx
  -mno-80387
)
set(CMAKE_ASM_FLAGS_INIT "-march=x86-64")

# Link with ld.lld directly. For *-none-elf x86 targets the clang driver hands
# linking to a GCC cross driver (and ignores -fuse-ld), which we do not have.
# Link options on kernel targets are therefore plain ld.lld options.
string(
  JOIN " " CMAKE_CXX_LINK_EXECUTABLE
  <CMAKE_LINKER>
  <LINK_FLAGS>
  <OBJECTS>
  -o <TARGET>
  <LINK_LIBRARIES>
)

# There is no C runtime to link a test executable against.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
