/**
 * @file System/Kernel/Devices/DeviceKind.hpp
 * @brief Defines what devices can do for the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief What a device does for the kernel.
   * @details Each kind has one class that every device of that kind extends,
   *          and the kernel uses the device through that class alone.
   */
  enum class DeviceKind {
    /**
     * @brief It shows or sends the console's text. See @ref OutputDevice.
     */
    Output,

    /**
     * @brief It tells the processor when other devices need attention. See
     *        @ref InterruptControllerDevice.
     */
    InterruptController,

    /**
     * @brief It ticks at a steady rate. See @ref TimerDevice.
     */
    Timer,

    /**
     * @brief It reports the keys that someone presses. See
     *        @ref KeyboardDevice.
     */
    Keyboard
  };
}
