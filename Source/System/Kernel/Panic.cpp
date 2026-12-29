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
