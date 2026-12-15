/**
 * @file System/Kernel/Arch/x86/Serial.hpp
 * @brief Declares the early debug console: COM1.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <IOutputSink.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The early debug console: COM1, polled (no interrupts).
   */
  class Serial final : public IOutputSink {
    public:
      /**
       * @brief Brings up the port; call before the first @ref Put.
       * @details Programs COM1 for 38400 baud 8N1 with FIFOs enabled.
       */
      void Initialize();

      /**
       * @brief Sends one character, and `\r` before it if it is `\n`.
       * @details Waits until the transmitter is empty before each character it
       *          sends, so it returns only once the port has taken it.
       * @param character The character to send.
       */
      void Put(char character) override;
  };

  /**
   * @brief The kernel's serial port, COM1.
   * @details Constant initialized: no constructor runs for globals. Pass it to
   *          @ref AddOutputSink to have the console write to it.
   */
  extern Serial KernelSerial;
}
