/**
 * @file System/Kernel/Panic.cpp
 * @brief Kernel panic: report an unrecoverable error and halt.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Panic.hpp>

namespace Kernel {
  void Panic(const char* message) {
    Arch::DisableInterrupts();
    Arch::WriteSerial("PANIC: ");
    Arch::WriteSerial(message);
    Arch::WriteSerial("\n");
    Arch::HaltForever();
  }
}
