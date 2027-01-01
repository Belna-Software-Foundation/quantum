/**
 * @file System/Kernel/Arch/x86/Time/Intel8254Device.cpp
 * @brief Implements the periodic timer: channel 0 of the 8254 PIT.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/PortIO.hpp>
#include <Arch/x86/Time/Intel8254Device.hpp>
#include <Interrupts/InterruptDispatcher.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The frequency of the PIT's input clock, in Hz.
     */
    constexpr UInt32 TimerClockFrequency = 1'193'182;

    /**
     * @brief Channel 0's data port.
     */
    constexpr UInt16 ChannelZeroPort = 0x40;

    /**
     * @brief The mode/command port.
     */
    constexpr UInt16 CommandPort = 0x43;

    /**
     * @brief Command: channel 0, low byte then high byte, mode 2 (rate
     *        generator), binary.
     */
    constexpr UInt8 ChannelZeroRateGenerator = 0x34;

    /**
     * @brief The largest divisor; written as 0.
     */
    constexpr UInt32 MaximumDivisor = 65536;
  }

  void Intel8254Device::HandleInterrupt() {
    ReportTick();
  }

  Result<void> Intel8254Device::Initialize() {
    UInt32 frequency = GetFrequency();
    UInt32 divisor = frequency == 0
      ? 0
      : (TimerClockFrequency + frequency / 2) / frequency;

    if (divisor == 0 || divisor > MaximumDivisor) {
      return Result<void>::Failure(Error::InvalidArgument);
    } else {
      KernelInterrupts.SetHandler(InterruptLine, *this);

      PortIO::WriteByte(CommandPort, ChannelZeroRateGenerator);
      PortIO::WriteByte(ChannelZeroPort, static_cast<UInt8>(divisor & 0xFF));
      PortIO::WriteByte(
        ChannelZeroPort,
        static_cast<UInt8>((divisor >> 8) & 0xFF)
      );

      return Result<void>::Success();
    }
  }
}
