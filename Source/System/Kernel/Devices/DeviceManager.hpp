/**
 * @file System/Kernel/Devices/DeviceManager.hpp
 * @brief Declares the list of the machine's devices.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Devices/Device.hpp>
#include <Devices/DeviceKind.hpp>
#include <LinkedList.hpp>
#include <Panic.hpp>
#include <Sync/Spinlock.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Knows the machine's devices, and finds those that do a certain job.
   * @details
   *   Whoever knows that a device exists adds it. At boot that is the arch
   *   code, for the devices that every machine of its type has. The rest of
   *   the kernel asks for a class of devices, such as @ref TimerDevice, and
   *   never for a certain model.
   *
   *   Adding a device does not start it. It allocates no memory either, so the
   *   manager works from the first moment of the boot, when the console's
   *   devices are needed.
   *
   *   Devices are never removed, so one that was found stays valid.
   */
  class DeviceManager {
    public:
      /**
       * @brief Adds a device, behind those added before.
       * @param device The device. It must exist for as long as the manager, and
       *               must not have been added before.
       */
      void Add(Device& device);

      /**
       * @brief Returns the number of devices, started or not.
       * @return The number.
       */
      [[nodiscard]] Size GetCount() const;

      /**
       * @brief Returns the first device of any kind.
       * @return The device, or `nullptr` if there are none.
       */
      [[nodiscard]] Device* GetFirst() const;

      /**
       * @brief Returns the device that was added after another one.
       * @param previous The other device, which must be one of the manager's.
       * @return The device, or `nullptr` if `previous` is the last one.
       */
      [[nodiscard]] Device* GetNext(const Device& previous) const;

      /**
       * @brief Finds the first device of a class.
       * @tparam DeviceType The class of a @ref DeviceKind, such as
       *                    @ref TimerDevice.
       * @return The device, or `nullptr` if there is none.
       */
      template<typename DeviceType>
      [[nodiscard]] DeviceType* FindFirst() const {
        return Find<DeviceType>(GetFirst());
      }

      /**
       * @brief Finds the next device of the same class as another one.
       * @tparam DeviceType The class of a @ref DeviceKind, such as
       *                    @ref TimerDevice.
       * @param previous The other device, which must be one of the manager's.
       * @return The device, or `nullptr` if there are no more.
       */
      template<typename DeviceType>
      [[nodiscard]] DeviceType* FindNext(const DeviceType& previous) const {
        return Find<DeviceType>(GetNext(previous));
      }

      /**
       * @brief Finds the first device of a class that the kernel can't run
       *        without.
       * @details Panics if there is none.
       * @tparam DeviceType The class of a @ref DeviceKind, such as
       *                    @ref TimerDevice.
       * @return The device.
       */
      template<typename DeviceType>
      [[nodiscard]] DeviceType& GetRequired() const {
        DeviceType* device = FindFirst<DeviceType>();

        if (device == nullptr) {
          Panic("DeviceManager: the machine lacks a device the kernel needs");
        } else {
          return *device;
        }
      }

    private:
      /**
       * @brief Guards @ref Devices.
       */
      mutable Spinlock Lock;

      /**
       * @brief The devices, in the order they were added.
       */
      LinkedList<Device> Devices;

      /**
       * @brief Finds a device of a class, from some device on.
       * @tparam DeviceType The class.
       * @param device The first device to look at, or `nullptr` for none.
       * @return The device, or `nullptr` if there are no more.
       */
      template<typename DeviceType>
      [[nodiscard]] DeviceType* Find(Device* device) const {
        while (device != nullptr && device->GetKind() != DeviceType::Kind) {
          device = GetNext(*device);
        }

        // Every device of a kind extends the class of that kind.
        return static_cast<DeviceType*>(device);
      }
  };

  /**
   * @brief The machine's devices.
   * @details Constant initialized: no constructor runs for globals. Empty until
   *          the arch code adds them.
   */
  extern DeviceManager KernelDevices;
}
