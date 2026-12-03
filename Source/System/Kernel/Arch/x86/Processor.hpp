#pragma once

#include <Macros.hpp>

namespace Kernel::Arch::x86 {
  Q_ALWAYS_INLINE void DisableInterrupts() {
    asm volatile("cli" : : : "memory");
  }

  Q_ALWAYS_INLINE void EnableInterrupts() {
    asm volatile("sti" : : : "memory");
  }

  [[noreturn]] Q_ALWAYS_INLINE void HaltForever() {
    for (;;) {
      asm volatile("cli\n\thlt" : : : "memory");
    }
  }
}
