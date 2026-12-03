#pragma once

// Everything the x86 arch exposes to portable code, for both variants: i586
// and x86_64. The build defines exactly one QUANTUM_ARCH_<variant> macro.
// Port I/O is x86-only and deliberately not exposed here.

#include <Arch/x86/Processor.hpp>
#include <Arch/x86/Serial.hpp>

#if defined(QUANTUM_ARCH_X86_64)
#include <Arch/x86/x86_64/Layout.hpp>
#elif defined(QUANTUM_ARCH_I586)
#include <Arch/x86/i586/Layout.hpp>
#else
#error "No x86 variant macro (QUANTUM_ARCH_I586, QUANTUM_ARCH_X86_64)."
#endif
