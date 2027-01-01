/**
 * @file System/Kernel/Input/KeyboardDevice.hpp
 * @brief Implements the base class of the devices that have keys.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Devices/Device.hpp>
#include <Devices/DeviceKind.hpp>
#include <Input/IKeyListener.hpp>
#include <Input/KeyMovement.hpp>

namespace Kernel {
  /**
   * @brief A device that reports which keys move.
   * @details
   *   Set the listener, then start it. The driver turns whatever its hardware
   *   sends into keys, and only knows which key moved. What that means, such as
   *   the character it types, is up to the @ref KeyboardInput.
   */
  class KeyboardDevice : public Device {
    public:
      /**
       * @brief The kind of all these devices.
       */
      static constexpr DeviceKind Kind = DeviceKind::Keyboard;

      /**
       * @brief Sets what is told about each key.
       * @details Panics if the device is running.
       * @param listener The listener, which must outlive the device.
       */
      void SetListener(IKeyListener& listener) {
        RequireStopped();

        Listener = &listener;
      }

    protected:
      /**
       * @brief Creates a device that is stopped.
       * @param name The name, which must outlive the device.
       */
      constexpr explicit KeyboardDevice(const char* name)
        : Device(Kind, name) {}

      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~KeyboardDevice() = default;

      /**
       * @brief Tells the listener, if there is one, about a key.
       * @details The driver calls this from its interrupt handler.
       * @param movement The key, not @ref Key::None, and how it moved.
       */
      void ReportKey(const KeyMovement& movement) {
        if (Listener != nullptr) {
          Listener->HandleKey(movement);
        }
      }

    private:
      /**
       * @brief What is told about each key, or `nullptr`.
       */
      IKeyListener* Listener = nullptr;
  };
}
