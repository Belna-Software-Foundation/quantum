# Core: the base that everything else is built on, the kernel and the programs
# alike. It has the vocabulary (types, errors, results), the data structures,
# and what the compiler and the standard library would otherwise provide. It
# needs nothing but the compiler.
#
# Core         the headers, which are included by name alone: <Result.hpp>
# CoreSupport  the functions that the compiler calls on its own. The kernel and
#              the Runtime kit each compile them with their own options: link it
#              to one library of each as PRIVATE.

add_library(Core INTERFACE)
target_include_directories(Core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(Core INTERFACE cxx_std_20)

# Debug builds add checks (Debug.hpp).
target_compile_definitions(Core INTERFACE $<$<CONFIG:Debug>:QUANTUM_DEBUG>)

add_library(CoreSupport INTERFACE)
target_sources(
  CoreSupport INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}/CompilerSupport.cpp
)
