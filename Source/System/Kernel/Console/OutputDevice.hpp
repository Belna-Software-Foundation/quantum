/**
 * @file System/Kernel/Console/OutputDevice.hpp
 * @brief Implements the base class of the devices that the console writes to.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Console/IOutputSink.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceKind.hpp>

namespace Kernel {
  /**
   * @brief A device that shows or sends text, such as a display.
   * @details The kernel starts all of them first thing in the boot, before it
   *          manages memory, and then passes them to @ref AddOutputSink.
   */
  class OutputDevice : public Device, public IOutputSink {
    public:
      /**
       * @brief The kind of all these devices.
       */
      static constexpr DeviceKind Kind = DeviceKind::Output;

    protected:
      /**
       * @brief Creates a device that is stopped.
       * @param name The name, which must outlive the device.
       */
      constexpr explicit OutputDevice(const char* name) : Device(Kind, name) {}

      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~OutputDevice() = default;
  };
}
