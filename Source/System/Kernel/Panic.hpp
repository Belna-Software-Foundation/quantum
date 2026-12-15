/**
 * @file System/Kernel/Panic.hpp
 * @brief Declares the kernel panic: report an unrecoverable error and halt.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Reports an unrecoverable kernel error and stops this processor.
   * @details Disables interrupts, writes `"PANIC: "` and the message to the
   *          console, then halts forever.
   * @param message The null-terminated reason for the panic.
   */
  [[noreturn]] void Panic(const char* message);
}
