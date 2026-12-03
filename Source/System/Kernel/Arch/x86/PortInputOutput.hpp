#pragma once

#include <Macros.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  Q_ALWAYS_INLINE void WritePortByte(UInt16 port, UInt8 value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port) : "memory");
  }

  Q_ALWAYS_INLINE UInt8 ReadPortByte(UInt16 port) {
    UInt8 value;

    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port) : "memory");

    return value;
  }
}
