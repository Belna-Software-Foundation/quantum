/**
 * @file System/Kernel/Devices/DeviceState.hpp
 * @brief Defines the states a device can be in.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Whether a device can be used.
   */
  enum class DeviceState {
    /**
     * @brief Nobody has started it.
     */
    Stopped,

    /**
     * @brief It was started, and works.
     */
    Running,

    /**
     * @brief It did not start: it is missing, or does not work as expected.
     */
    Failed
  };
}
