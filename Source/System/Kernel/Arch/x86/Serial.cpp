/**
 * @file System/Kernel/Arch/x86/Serial.cpp
 * @brief The early debug console: COM1, polled, at 38400 baud 8N1.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/PortInputOutput.hpp>
#include <Arch/x86/Serial.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /** @brief The I/O port base of COM1. */
    constexpr UInt16 Com1Base = 0x3F8;

    /** @brief Transmit/receive buffer register offset. */
    constexpr UInt16 DataRegister = 0;

    /** @brief Interrupt enable register offset. */
    constexpr UInt16 InterruptEnableRegister = 1;

    /** @brief Baud divisor low byte offset, while DLAB is set. */
    constexpr UInt16 DivisorLowRegister = 0;

    /** @brief Baud divisor high byte offset, while DLAB is set. */
    constexpr UInt16 DivisorHighRegister = 1;

    /** @brief FIFO control register offset. */
    constexpr UInt16 FifoControlRegister = 2;

    /** @brief Line control register offset; bit 7 is DLAB. */
    constexpr UInt16 LineControlRegister = 3;

    /** @brief Modem control register offset. */
    constexpr UInt16 ModemControlRegister = 4;

    /** @brief Line status register offset. */
    constexpr UInt16 LineStatusRegister = 5;

    /** @brief Line status bit: the transmit holding register is empty. */
    constexpr UInt8 LineStatusTransmitterEmpty = 1 << 5;
  }

  void InitializeSerial() {
    WritePortByte(Com1Base + InterruptEnableRegister, 0x00);
    WritePortByte(Com1Base + LineControlRegister, 0x80);
    WritePortByte(Com1Base + DivisorLowRegister, 0x03);
    WritePortByte(Com1Base + DivisorHighRegister, 0x00);
    WritePortByte(Com1Base + LineControlRegister, 0x03);
    WritePortByte(Com1Base + FifoControlRegister, 0xC7);
    WritePortByte(Com1Base + ModemControlRegister, 0x03);
  }

  void WriteSerialCharacter(char character) {
    while (
      (
        ReadPortByte(Com1Base + LineStatusRegister) &
        LineStatusTransmitterEmpty
      ) == 0
    ) {}

    WritePortByte(Com1Base + DataRegister, static_cast<UInt8>(character));
  }

  void WriteSerial(const char* text) {
    for (; *text != '\0'; ++text) {
      if (*text == '\n') {
        WriteSerialCharacter('\r');
      }

      WriteSerialCharacter(*text);
    }
  }
}
