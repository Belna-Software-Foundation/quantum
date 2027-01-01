/**
 * @file System/Kernel/Time/TimerDevice.hpp
 * @brief Implements the base class of timers.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Devices/Device.hpp>
#include <Devices/DeviceKind.hpp>
#include <Time/ITickListener.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A device that ticks at a steady rate.
   * @details Set the rate and the listener, then start it. Starting it fails
   *          with @ref Error::InvalidArgument if it can't tick at that rate.
   */
  class TimerDevice : public Device {
    public:
      /**
       * @brief The kind of all these devices.
       */
      static constexpr DeviceKind Kind = DeviceKind::Timer;

      /**
       * @brief Sets what is told about each tick.
       * @details Panics if the timer is running.
       * @param listener The listener, which must outlive the timer.
       */
      void SetListener(ITickListener& listener) {
        RequireStopped();

        Listener = &listener;
      }

      /**
       * @brief Sets the rate.
       * @details Panics if the timer is running.
       * @param frequency The ticks per second wanted. A timer that can't do
       *                  exactly that uses the nearest rate it can.
       */
      void SetFrequency(UInt32 frequency) {
        RequireStopped();

        Frequency = frequency;
      }

      /**
       * @brief Returns the rate that was set.
       * @return The ticks per second wanted, or 0 before @ref SetFrequency.
       */
      [[nodiscard]] UInt32 GetFrequency() const {
        return Frequency;
      }

    protected:
      /**
       * @brief Creates a device that is stopped.
       * @param name The name, which must outlive the device.
       */
      constexpr explicit TimerDevice(const char* name) : Device(Kind, name) {}

      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~TimerDevice() = default;

      /**
       * @brief Tells the listener, if there is one, about a tick.
       * @details The driver calls this from its interrupt handler.
       */
      void ReportTick() {
        if (Listener != nullptr) {
          Listener->HandleTick();
        }
      }

    private:
      /**
       * @brief What is told about each tick, or `nullptr`.
       */
      ITickListener* Listener = nullptr;

      /**
       * @brief The ticks per second wanted.
       */
      UInt32 Frequency = 0;
  };
}
