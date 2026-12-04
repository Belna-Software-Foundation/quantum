# Cross toolchain for 32-bit x86, Pentium (P5) baseline.
# Selected by the i586-* presets; do not include this from project code.

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR i586)

set(TargetTriple i586-unknown-none-elf)

if(NOT DEFINED CMAKE_CXX_COMPILER)
  set(CMAKE_CXX_COMPILER clang++)
endif()

if(NOT DEFINED CMAKE_ASM_COMPILER)
  set(CMAKE_ASM_COMPILER clang)
endif()

if(NOT DEFINED CMAKE_LINKER)
  set(CMAKE_LINKER ld.lld)
endif()

# LTO puts LLVM bitcode in static libraries; only llvm-ar indexes it.
set(CMAKE_AR llvm-ar)
set(CMAKE_RANLIB llvm-ranlib)

set(CMAKE_CXX_COMPILER_TARGET ${TargetTriple})
set(CMAKE_ASM_COMPILER_TARGET ${TargetTriple})

# The kernel never touches FPU or SIMD state.
set(CMAKE_CXX_FLAGS_INIT "-march=pentium -mno-sse -mno-mmx -mno-80387")
set(CMAKE_ASM_FLAGS_INIT "-march=pentium")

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
