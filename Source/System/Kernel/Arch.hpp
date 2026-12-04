/**
 * @file System/Kernel/Arch.hpp
 * @brief Selects the target architecture and exposes it as `Kernel::Arch`.
 * @details The only place that selects the target arch. Portable code includes
 *          this header and calls `Arch::DisableInterrupts()`,
 *          `Arch::PhysicalMemory::ToVirtual()` and so on, so every use of
 *          arch-specific code is visible at the call site. The build defines
 *          one `QUANTUM_ARCH_<arch>` macro; see
 *          `System/Kernel/CMake/KernelOptions.cmake`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#if defined(QUANTUM_ARCH_X86)
#include <Arch/x86.hpp>

/**
 * @brief The architecture-specific code of the target arch, as seen by
 *        portable code.
 */
namespace Kernel::Arch {
  using namespace x86;
}
#else
#error "No supported QUANTUM_ARCH_* macro is defined for this build."
#endif
