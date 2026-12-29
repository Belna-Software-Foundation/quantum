/**
 * @file System/Kernel/Arch/x86/Serial.cpp
 * @brief Implements the serial port: polled, at 38400 baud 8N1.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/PortIO.hpp>
#include <Arch/x86/Serial.hpp>
#include <Base/Types.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The I/O port base of COM1.
     */
    constexpr UInt16 COM1BasePort = 0x3F8;

    /**
     * @brief Transmit/receive buffer register offset.
     */
    constexpr UInt16 DataRegister = 0;

    /**
     * @brief Interrupt enable register offset.
     */
    constexpr UInt16 InterruptEnableRegister = 1;

    /**
     * @brief Baud divisor low byte offset, while DLAB is set.
     */
    constexpr UInt16 DivisorLowRegister = 0;

    /**
     * @brief Baud divisor high byte offset, while DLAB is set.
     */
    constexpr UInt16 DivisorHighRegister = 1;

    /**
     * @brief FIFO control register offset.
     */
    constexpr UInt16 FifoControlRegister = 2;

    /**
     * @brief Line control register offset; bit 7 is DLAB.
     */
    constexpr UInt16 LineControlRegister = 3;

    /**
     * @brief Modem control register offset.
     */
    constexpr UInt16 ModemControlRegister = 4;

    /**
     * @brief Line status register offset.
     */
    constexpr UInt16 LineStatusRegister = 5;

    /**
     * @brief Line status bit: the transmit holding register is empty.
     */
    constexpr UInt8 LineStatusTransmitterEmpty = 1 << 5;
  }

  Serial SerialCOM1 {COM1BasePort};

  void Serial::Initialize() {
    PortIO::WriteByte(BasePort + InterruptEnableRegister, 0x00);
    PortIO::WriteByte(BasePort + LineControlRegister, 0x80);
    PortIO::WriteByte(BasePort + DivisorLowRegister, 0x03);
    PortIO::WriteByte(BasePort + DivisorHighRegister, 0x00);
    PortIO::WriteByte(BasePort + LineControlRegister, 0x03);
    PortIO::WriteByte(BasePort + FifoControlRegister, 0xC7);
    PortIO::WriteByte(BasePort + ModemControlRegister, 0x03);
  }

  void Serial::Put(char character) {
    if (character == '\n') {
      SendCharacter('\r');
    }

    SendCharacter(character);
  }

  void Serial::SendCharacter(char character) {
    while (
      (
        PortIO::ReadByte(BasePort + LineStatusRegister) &
        LineStatusTransmitterEmpty
      ) == 0
    ) {}

    PortIO::WriteByte(BasePort + DataRegister, static_cast<UInt8>(character));
  }
}
