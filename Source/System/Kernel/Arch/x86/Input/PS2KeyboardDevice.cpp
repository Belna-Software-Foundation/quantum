/**
 * @file System/Kernel/Arch/x86/Input/PS2KeyboardDevice.cpp
 * @brief Implements the keyboard controller: the PS/2 controller (an 8042).
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/CPU.hpp>
#include <Arch/x86/Input/PS2KeyboardDevice.hpp>
#include <Arch/x86/PortIO.hpp>
#include <Interrupts/InterruptDispatcher.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The port that data is read from and written to.
     */
    constexpr UInt16 DataPort = 0x60;

    /**
     * @brief The port that returns the status when read.
     */
    constexpr UInt16 StatusPort = 0x64;

    /**
     * @brief The port that takes a command when written.
     */
    constexpr UInt16 CommandPort = 0x64;

    /**
     * @brief Status: there is a byte to read.
     */
    constexpr UInt8 StatusOutputFull = 1 << 0;

    /**
     * @brief Status: the last byte written was not taken yet.
     */
    constexpr UInt8 StatusInputFull = 1 << 1;

    /**
     * @brief Status: the byte to read is from the mouse.
     */
    constexpr UInt8 StatusFromMouse = 1 << 5;

    /**
     * @brief Command: the configuration byte is returned as data.
     */
    constexpr UInt8 ReadConfiguration = 0x20;

    /**
     * @brief Command: the next data byte is the configuration.
     */
    constexpr UInt8 WriteConfiguration = 0x60;

    /**
     * @brief Command: turn off the mouse.
     */
    constexpr UInt8 DisableMouse = 0xA7;

    /**
     * @brief Command: turn off the keyboard.
     */
    constexpr UInt8 DisableKeyboard = 0xAD;

    /**
     * @brief Command: turn on the keyboard.
     */
    constexpr UInt8 EnableKeyboard = 0xAE;

    /**
     * @brief Configuration: raise the interrupt line for the keyboard.
     */
    constexpr UInt8 KeyboardInterrupt = 1 << 0;

    /**
     * @brief Configuration: raise the interrupt line for the mouse.
     */
    constexpr UInt8 MouseInterrupt = 1 << 1;

    /**
     * @brief Configuration: the keyboard is off.
     */
    constexpr UInt8 KeyboardDisabled = 1 << 4;

    /**
     * @brief Configuration: translate scan codes to set 1.
     */
    constexpr UInt8 TranslateScanCodes = 1 << 6;

    /**
     * @brief How often to read the status while waiting for the controller.
     * @details A read takes about 1 µs, and the controller answers within a few
     *          milliseconds.
     */
    constexpr UInt32 WaitLimit = 100'000;

    /**
     * @brief The most bytes that can be left from before. A controller that
     *        seems to hold more is not there.
     */
    constexpr UInt32 DropLimit = 64;

    /**
     * @brief Waits until some bits of the status have a value.
     * @param mask The bits.
     * @param value The value.
     * @return `false` if that took too long.
     */
    bool WaitForStatus(UInt8 mask, UInt8 value) {
      for (UInt32 tries = 0; tries < WaitLimit; ++tries) {
        if ((PortIO::ReadByte(StatusPort) & mask) == value) {
          return true;
        } else {
          SpinWaitHint();
        }
      }

      return false;
    }

    /**
     * @brief Writes a byte once the controller has taken the last one.
     * @param port The port.
     * @param value The byte.
     * @return `false` if the controller did not take the last one.
     */
    bool Write(UInt16 port, UInt8 value) {
      if (!WaitForStatus(StatusInputFull, 0)) {
        return false;
      } else {
        PortIO::WriteByte(port, value);

        return true;
      }
    }

    /**
     * @brief Drops the bytes that wait to be read.
     * @return `false` if they don't end, so there is no controller.
     */
    bool DropData() {
      for (UInt32 count = 0; count < DropLimit; ++count) {
        if ((PortIO::ReadByte(StatusPort) & StatusOutputFull) == 0) {
          return true;
        } else {
          static_cast<void>(PortIO::ReadByte(DataPort));
        }
      }

      return false;
    }

    /**
     * @brief Turns on the keyboard with its interrupt, and the mouse off.
     * @details Everything is off in between, so that the answer to a command
     *          can't be mistaken for a key.
     * @return `false` if the controller does not answer.
     */
    bool Configure() {
      if (
        !Write(CommandPort, DisableKeyboard) ||
        !Write(CommandPort, DisableMouse) ||
        !WaitForStatus(StatusInputFull, 0) ||
        !DropData() ||
        !Write(CommandPort, ReadConfiguration) ||
        !WaitForStatus(StatusOutputFull, StatusOutputFull)
      ) {
        return false;
      } else {
        UInt8 configuration = PortIO::ReadByte(DataPort);

        configuration |= KeyboardInterrupt | TranslateScanCodes;
        configuration &= static_cast<UInt8>(
          ~(MouseInterrupt | KeyboardDisabled)
        );

        return
          Write(CommandPort, WriteConfiguration) &&
          Write(DataPort, configuration) &&
          Write(CommandPort, EnableKeyboard);
      }
    }
  }

  void PS2KeyboardDevice::HandleInterrupt() {
    Result<UInt8> scanCode = ReadScanCode();

    if (scanCode) {
      KeyMovement movement = Decoder.Decode(scanCode.GetValue());

      if (movement.Code != Key::None) {
        ReportKey(movement);
      }
    }
  }

  Result<void> PS2KeyboardDevice::Initialize() {
    if (!Configure()) {
      return Result<void>::Failure(Error::NotFound);
    } else {
      // Not before, since the controller's answers to commands could be taken
      // for keys.
      KernelInterrupts.SetHandler(InterruptLine, *this);

      return Result<void>::Success();
    }
  }

  Result<UInt8> PS2KeyboardDevice::ReadScanCode() {
    UInt8 status = PortIO::ReadByte(StatusPort);

    if ((status & StatusOutputFull) == 0) {
      return Result<UInt8>::Failure(Error::NotFound);
    } else {
      // Reading also makes room for the next byte, so a stray one from the
      // mouse is read too.
      UInt8 data = PortIO::ReadByte(DataPort);

      return (status & StatusFromMouse) != 0
        ? Result<UInt8>::Failure(Error::NotFound)
        : Result<UInt8>::Success(data);
    }
  }
}
