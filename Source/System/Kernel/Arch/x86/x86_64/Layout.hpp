#pragma once

#include <Address.hpp>

namespace Kernel::Arch::x86 {
  // Must match x86_64/Kernel.ld and x86_64/Entry.asm. -mcmodel=kernel requires
  // the image to live in the top 2 GiB of the address space.
  inline constexpr PhysicalAddress KernelPhysicalBase{0x0010'0000};
  inline constexpr VirtualAddress KernelVirtualBase{0xFFFF'FFFF'8000'0000};
}
