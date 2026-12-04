/**
 * @file System/Kernel/Arch/x86/Serial.hpp
 * @brief The early debug console: COM1.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel::Arch::x86 {
  /**
   * @brief Brings up the console port, polled (no interrupts).
   * @details Programs COM1 for 38400 baud 8N1 with FIFOs enabled.
   */
  void InitializeSerial();

  /**
   * @brief Waits until the transmitter is empty, then sends one character.
   * @details Sends the character as is; no newline translation.
   * @param character The character to send.
   */
  void WriteSerialCharacter(char character);

  /**
   * @brief Writes a null-terminated string, expanding `\n` to `\r\n`.
   * @param text The string to write.
   */
  void WriteSerial(const char* text);
}
