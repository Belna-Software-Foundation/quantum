/**
 * @file System/Kernel/Arch/x86/Devices.cpp
 * @brief Implements the list of the devices that a PC has.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/Console/NS16550Device.hpp>
#include <Arch/x86/Console/VGADevice.hpp>
#include <Arch/x86/Devices.hpp>
#include <Arch/x86/Input/PS2KeyboardDevice.hpp>
#include <Arch/x86/Interrupts/Intel8259Device.hpp>
#include <Arch/x86/Time/Intel8254Device.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The I/O port base of COM1.
     */
    constexpr UInt16 COM1BasePort = 0x3F8;

    /**
     * @brief The first serial port.
     */
    NS16550Device SerialCOM1("COM1 serial port", COM1BasePort);

    /**
     * @brief The screen.
     */
    VGADevice MachineDisplay;

    /**
     * @brief The interrupt controller.
     */
    Intel8259Device MachineInterruptController;

    /**
     * @brief The timer.
     */
    Intel8254Device MachineTimer;

    /**
     * @brief The keyboard controller.
     */
    PS2KeyboardDevice MachineKeyboardController;
  }

  void AddDevices(DeviceManager& devices) {
    devices.Add(SerialCOM1);
    devices.Add(MachineDisplay);
    devices.Add(MachineInterruptController);
    devices.Add(MachineTimer);
    devices.Add(MachineKeyboardController);
  }
}
