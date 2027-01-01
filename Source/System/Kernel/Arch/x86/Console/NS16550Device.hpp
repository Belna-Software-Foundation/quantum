/**
 * @file System/Kernel/Arch/x86/Console/NS16550Device.hpp
 * @brief Declares the serial port: a 16550 UART.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Console/OutputDevice.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief A serial port that sends the console's text to another computer. Its
   *        chip is a 16550 UART, first made by National Semiconductor.
   * @details Polled: it waits for the port instead of using its interrupt.
   */
  class NS16550Device final : public OutputDevice {
    public:
      /**
       * @brief Creates the object for the port at an I/O port base, without
       *        touching the hardware.
       * @param name The port's name, which must outlive the object.
       * @param basePort The first of the port's eight I/O ports, such as
       *                 `0x3F8` for COM1.
       */
      constexpr NS16550Device(const char* name, UInt16 basePort)
        : OutputDevice(name), BasePort(basePort) {}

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
       * @brief Programs the port for 38400 baud 8N1 with FIFOs enabled.
       * @return Success. It can't tell whether there is a port: without one,
       *         what it sends goes nowhere.
       */
      [[nodiscard]] Result<void> Initialize() override;

      /**
       * @brief Waits until the transmitter is empty, then sends one character.
       * @details Sends the character as is; no newline translation.
       * @param character The character to send.
       */
      void SendCharacter(char character);
  };
}
