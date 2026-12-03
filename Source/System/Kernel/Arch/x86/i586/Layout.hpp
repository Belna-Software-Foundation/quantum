#pragma once

#include <Address.hpp>

namespace Kernel::Arch::x86 {
  // Must match i586/Kernel.ld and i586/Entry.asm.
  inline constexpr PhysicalAddress KernelPhysicalBase{0x0010'0000};
  inline constexpr VirtualAddress KernelVirtualBase{0xC000'0000};
}
