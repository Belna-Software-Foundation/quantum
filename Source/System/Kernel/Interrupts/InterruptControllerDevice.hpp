/**
 * @file System/Kernel/Interrupts/InterruptControllerDevice.hpp
 * @brief Implements the base class of interrupt controllers.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Devices/Device.hpp>
#include <Devices/DeviceKind.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A device that has a line for each of a number of other devices, and
   *        interrupts the processor when one of them raises its line.
   * @details
   *   Starting it leaves every line masked, meaning that the controller holds
   *   the line's interrupts back. Only the @ref InterruptDispatcher uses it;
   *   other code sets handlers there.
   */
  class InterruptControllerDevice : public Device {
    public:
      /**
       * @brief The kind of all these devices.
       */
      static constexpr DeviceKind Kind = DeviceKind::InterruptController;

      /**
       * @brief Returns the number of lines. They are numbered from 0.
       * @return The number, which never changes.
       */
      [[nodiscard]] virtual UInt32 GetLineCount() const = 0;

      /**
       * @brief Stops a line from interrupting the processor.
       * @param line The line, below @ref GetLineCount.
       */
      virtual void Mask(UInt32 line) = 0;

      /**
       * @brief Lets a line interrupt the processor.
       * @param line The line, below @ref GetLineCount.
       */
      virtual void Unmask(UInt32 line) = 0;

      /**
       * @brief Notes that the kernel starts to handle a line's interrupt.
       * @details Called with interrupts disabled, before the line's handler.
       * @param line The line, below @ref GetLineCount.
       * @return
       *   `false` if the interrupt is spurious: the controller raised it, but
       *   no device did. The kernel then does nothing else for it, and does not
       *   call @ref EndInterrupt.
       */
      [[nodiscard]] virtual bool BeginInterrupt(UInt32 line) = 0;

      /**
       * @brief Tells the controller that a line's interrupt has been handled.
       * @details Called with interrupts disabled, after the line's handler.
       *          Until then, the controller may hold back other interrupts.
       * @param line The line, below @ref GetLineCount.
       */
      virtual void EndInterrupt(UInt32 line) = 0;

    protected:
      /**
       * @brief Creates a device that is stopped.
       * @param name The name, which must outlive the device.
       */
      constexpr explicit InterruptControllerDevice(const char* name)
        : Device(Kind, name) {}

      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~InterruptControllerDevice() = default;
  };
}
