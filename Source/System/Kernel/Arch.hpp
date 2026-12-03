#pragma once

// The only place that selects the target arch. Portable code includes this
// header and calls Arch::WriteSerial(...) without naming the CPU. The build
// defines one QUANTUM_ARCH_<arch> macro; see CMake/KernelOptions.cmake.
//
// Nothing is declared directly in Kernel::Arch: it only receives the selected
// arch's names, so lookups through it can never be ambiguous.

#if defined(QUANTUM_ARCH_X86)
#include <Arch/x86.hpp>

namespace Kernel::Arch {
  using namespace x86;
}
#else
#error "No supported QUANTUM_ARCH_* macro is defined for this build."
#endif
