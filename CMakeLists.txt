cmake_minimum_required(VERSION 3.28)

if(NOT CMAKE_TOOLCHAIN_FILE)
  message(
    FATAL_ERROR
    "No cross toolchain selected. "
    "Configure with a preset, e.g. `cmake --preset i586-Debug`."
  )
endif()

project(Quantum VERSION 0.1.0 LANGUAGES CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# No C++ modules: skip the dependency scan CMake runs on C++20 by default.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# clang assembles .asm without the preprocessor, then warns that CMake's -D,
# -M and -O flags go unused. Preprocess it, as it would a .S file.
string(APPEND CMAKE_ASM_FLAGS " -x assembler-with-cpp")

set(Architecture ${CMAKE_SYSTEM_PROCESSOR})
set(SupportedArchitectures i586)

if(NOT Architecture IN_LIST SupportedArchitectures)
  message(
    FATAL_ERROR
    "Unsupported architecture '${Architecture}'. "
    "Supported: ${SupportedArchitectures}."
  )
endif()

# The arch family names the folder under Source/System/Kernel/Arch/ and the
# Kernel::Arch namespace; Architecture names the variant within it.
if(Architecture STREQUAL i586)
  set(ArchitectureFamily x86)
endif()

# CMake/ holds helpers for the whole tree; each project keeps its own
# helpers in its own CMake/ folder.
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/CMake)
include(HostTools)

# One CMakeLists.txt per project. Source/Tools is a separate host-side
# project, built through CMake/HostTools.cmake.
add_subdirectory(Source/Libraries/Core)
add_subdirectory(Source/Libraries/KernelInterface)
add_subdirectory(Source/Libraries/Runtime)
add_subdirectory(Source/System/Kernel)
add_subdirectory(Source/System/Programs)
add_subdirectory(Source/System/Boot)
