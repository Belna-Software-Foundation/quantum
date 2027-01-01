/**
 * @file System/Kernel/Devices/DeviceManager.cpp
 * @brief Implements the list of the machine's devices.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Devices/DeviceManager.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  DeviceManager KernelDevices;

  void DeviceManager::Add(Device& device) {
    SpinlockGuard guard(Lock);

    Devices.AddLast(device);
  }

  Size DeviceManager::GetCount() const {
    SpinlockGuard guard(Lock);

    return Devices.GetCount();
  }

  Device* DeviceManager::GetFirst() const {
    SpinlockGuard guard(Lock);

    return Devices.GetFirst();
  }

  Device* DeviceManager::GetNext(const Device& previous) const {
    SpinlockGuard guard(Lock);

    return previous.Next;
  }
}
