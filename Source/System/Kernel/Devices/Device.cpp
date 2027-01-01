/**
 * @file System/Kernel/Devices/Device.cpp
 * @brief Implements the base class of everything that drives a device.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Devices/Device.hpp>
#include <Panic.hpp>

namespace Kernel {
  Result<void> Device::Start() {
    RequireStopped();

    Result<void> initialized = Initialize();

    State = initialized ? DeviceState::Running : DeviceState::Failed;

    return initialized;
  }

  void Device::RequireStopped() const {
    if (State == DeviceState::Running) {
      Panic("Device: it is running already");
    }
  }
}
