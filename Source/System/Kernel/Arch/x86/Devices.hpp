/**
 * @file System/Kernel/Arch/x86/Devices.hpp
 * @brief Declares the list of the devices that a PC has.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Devices/DeviceManager.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief Adds the devices that every PC has, at addresses that never change.
   * @details
   *   These are the serial port COM1, the VGA display, the 8259 interrupt
   *   controller, the 8254 timer and the PS/2 keyboard controller. It touches
   *   no hardware and allocates nothing, so it can be the first thing the
   *   kernel does. Call once.
   *
   *   A device that is not at a fixed address has to be looked for, and is
   *   added by the code that finds it.
   * @param devices Where to add them.
   */
  void AddDevices(DeviceManager& devices);
}
