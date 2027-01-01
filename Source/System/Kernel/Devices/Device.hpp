/**
 * @file System/Kernel/Devices/Device.hpp
 * @brief Declares the base class of everything that drives a device.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Devices/DeviceKind.hpp>
#include <Devices/DeviceState.hpp>
#include <Result.hpp>

namespace Kernel {
  /**
   * @brief A piece of hardware, and the code that drives it.
   * @details
   *   A driver is a class for one type of hardware, such as a serial port, and
   *   there is one object of it for each such device in the machine. Drivers
   *   don't extend this class directly, but the class for what the device does,
   *   such as @ref OutputDevice; see @ref DeviceKind. The rest of the kernel
   *   knows only that class, and finds its devices through
   *   @ref KernelDevices.
   *
   *   Creating the object does not touch the hardware; @ref Start does.
   *   Devices are never destroyed through this class, so its destructor is
   *   protected rather than virtual.
   */
  class Device {
    public:
      Device(const Device&) = delete;
      Device& operator=(const Device&) = delete;

      /**
       * @brief The next device of the @ref DeviceManager. Only for
       *        @ref LinkedList.
       */
      Device* Next = nullptr;

      /**
       * @brief The previous device of the @ref DeviceManager. Only for
       *        @ref LinkedList.
       */
      Device* Previous = nullptr;

      /**
       * @brief Returns the device's name.
       * @return The name, for people to read.
       */
      [[nodiscard]] const char* GetName() const {
        return Name;
      }

      /**
       * @brief Returns whether the device can be used.
       * @return The state.
       */
      [[nodiscard]] DeviceState GetState() const {
        return State;
      }

      /**
       * @brief Returns what the device does for the kernel.
       * @return The kind, which also tells the class that it can be cast to.
       */
      [[nodiscard]] DeviceKind GetKind() const {
        return Kind;
      }

      /**
       * @brief Sets up the hardware, and begins to use it.
       * @details
       *   The part of the kernel that needs the device calls this, once it has
       *   set what the device should do. A device that failed to start may be
       *   started again. Panics if the device is running.
       * @return Success, or why the device can't be used, such as
       *         @ref Error::NotFound if the machine does not have it.
       */
      [[nodiscard]] Result<void> Start();

    protected:
      /**
       * @brief Creates a device that is stopped.
       * @param kind What it does for the kernel. The object must extend the
       *             class of this kind.
       * @param name The name, which must outlive the device.
       */
      constexpr Device(DeviceKind kind, const char* name)
        : Kind(kind), Name(name) {}

      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~Device() = default;

      /**
       * @brief Panics if the device is running. For functions that set what it
       *        should do, which its interrupts must not see half done.
       */
      void RequireStopped() const;

    private:
      /**
       * @brief What the device does for the kernel.
       */
      DeviceKind Kind;

      /**
       * @brief The name, for people to read.
       */
      const char* Name;

      /**
       * @brief Whether the device can be used.
       */
      DeviceState State = DeviceState::Stopped;

      /**
       * @brief Does the work of @ref Start for one type of hardware.
       * @details A driver whose device raises an interrupt line sets the line's
       *          handler in @ref KernelInterrupts here.
       * @return Success, or why the device can't be used. Its interrupt line
       *         must have no handler then.
       */
      [[nodiscard]] virtual Result<void> Initialize() = 0;
  };
}
