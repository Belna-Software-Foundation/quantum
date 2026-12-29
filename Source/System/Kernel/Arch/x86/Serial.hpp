/**
 * @file System/Kernel/Arch/x86/Serial.hpp
 * @brief Declares the serial port, which is the early debug console.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Console/IOutputSink.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief A serial port (a 16550 UART), used as the early debug console.
   * @details Polled: it waits for the port instead of using its interrupt.
   */
  class Serial final : public IOutputSink {
    public:
      /**
       * @brief Creates the object for the port at an I/O port base, without
       *        touching the hardware.
       * @param basePort The first of the port's eight I/O ports, such as
       *                 `0x3F8` for COM1.
       */
      constexpr explicit Serial(UInt16 basePort) : BasePort(basePort) {}

      /**
       * @brief Brings up the port; call before the first @ref Put.
       * @details Programs it for 38400 baud 8N1 with FIFOs enabled.
       */
      void Initialize();

      /**
       * @brief Sends one character, and `\r` before it if it is `\n`.
       * @details Waits until the transmitter is empty before each character it
       *          sends, so it returns only once the port has taken it.
       * @param character The character to send.
       */
      void Put(char character) override;

    private:
      /**
       * @brief The first of the port's I/O ports; its registers are at fixed
       *        offsets from it.
       */
      UInt16 BasePort;

      /**
       * @brief Waits until the transmitter is empty, then sends one character.
       * @details Sends the character as is; no newline translation.
       * @param character The character to send.
       */
      void SendCharacter(char character);
  };

  /**
   * @brief The kernel's serial port, COM1.
   * @details Constant initialized: no constructor runs for globals. Pass it to
   *          @ref AddOutputSink to have the console write to it.
   */
  extern Serial SerialCOM1;
}
