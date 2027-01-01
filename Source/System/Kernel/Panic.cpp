/**
 * @file System/Kernel/Panic.cpp
 * @brief Implements the kernel panic: report an unrecoverable error and halt.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Console/Console.hpp>
#include <Panic.hpp>

namespace Kernel {
  void Panic(const char* message) {
    Arch::DisableInterrupts();
    BeginEmergencyOutput();
    PrintLine("PANIC: %s", message);
    Arch::HaltForever();
  }
}

extern "C" {
  /**
   * @brief Panics. Stands in for the pure virtual functions of an interface
   *        while an object that implements it is still being constructed.
   */
  [[noreturn]] void __cxa_pure_virtual() {
    Kernel::Panic("a pure virtual function was called");
  }
}
