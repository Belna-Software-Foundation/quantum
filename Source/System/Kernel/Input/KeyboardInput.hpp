/**
 * @file System/Kernel/Input/KeyboardInput.hpp
 * @brief Declares the keyboard input that threads read.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Bitmap.hpp>
#include <Input/IKeyListener.hpp>
#include <Input/Key.hpp>
#include <Input/KeyboardDevice.hpp>
#include <Input/KeyboardLayout.hpp>
#include <Input/KeyEvent.hpp>
#include <Input/KeyMovement.hpp>
#include <Result.hpp>
#include <RingBuffer.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/WaitQueue.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief What is typed on the machine's keyboards, for threads to read.
   * @details
   *   Each @ref KeyboardDevice attached to it tells it which keys move. It
   *   makes a @ref KeyEvent of that, and stores it until a thread reads it.
   *   Each event goes to one thread only.
   *
   *   It has room for @ref EventCapacity events. While it is full, further ones
   *   are lost, but it still notices which keys are held, so the modifiers of
   *   later events are right.
   */
  class KeyboardInput final : public IKeyListener {
    public:
      /**
       * @brief The most events that are stored.
       */
      static constexpr Size EventCapacity = 64;

      /**
       * @brief Creates the input, without any device.
       * @param layout What the keys type. It must outlive this object.
       */
      constexpr explicit KeyboardInput(const KeyboardLayout& layout)
        : Layout(layout) {}

      KeyboardInput(const KeyboardInput&) = delete;
      KeyboardInput& operator=(const KeyboardInput&) = delete;

      /**
       * @brief Starts a device, and takes its keys from then on.
       * @details
       *   Call it after @ref KernelInterrupts has started. Keys arrive once
       *   interrupts are enabled. Several devices act as one keyboard: Shift on
       *   one applies to the letters of the other.
       * @param device The device.
       * @return Success, or why the device did not start. No keys arrive from
       *         it then.
       */
      [[nodiscard]] Result<void> Attach(KeyboardDevice& device);

      /**
       * @brief Takes the oldest event, waiting until there is one.
       * @details Panics if interrupts are disabled, or if the scheduler has not
       *          started.
       * @return The event.
       */
      [[nodiscard]] KeyEvent Read();

      /**
       * @brief Takes the oldest event, if there is one.
       * @details Never waits.
       * @return The event, or @ref Error::NotFound if there is none.
       */
      [[nodiscard]] Result<KeyEvent> TryRead();

      /**
       * @brief Handles a key that moved, by storing what happened.
       * @param movement The key, and how it moved.
       */
      void HandleKey(const KeyMovement& movement) override;

    private:
      /**
       * @brief What the keys type.
       */
      const KeyboardLayout& Layout;

      /**
       * @brief The words of @ref HeldKeys.
       */
      UInt32 HeldKeyWords[Bitmap::GetWordCount(KeyCount)] = {};

      /**
       * @brief Which keys are down, by @ref Key. Only for @ref HandleKey.
       */
      Bitmap HeldKeys {HeldKeyWords};

      /**
       * @brief Whether Caps Lock is on. Only for @ref HandleKey.
       */
      bool CapsLock = false;

      /**
       * @brief Whether Num Lock is on. Only for @ref HandleKey.
       */
      bool NumLock = true;

      /**
       * @brief Guards @ref Events.
       */
      Spinlock Lock;

      /**
       * @brief The threads that wait for an event.
       */
      WaitQueue NotEmpty {Lock};

      /**
       * @brief The events nobody has read.
       */
      RingBuffer<KeyEvent, EventCapacity> Events;

      /**
       * @brief Notes that a key moved, and works out what that means.
       * @details Only for @ref HandleKey.
       * @param movement The key, and how it moved.
       * @return The event for it.
       */
      [[nodiscard]] KeyEvent Interpret(const KeyMovement& movement);

      /**
       * @brief Tells whether a key is down.
       * @param key The key.
       * @return `true` if it was pressed and not released since.
       */
      [[nodiscard]] bool IsHeld(Key key) const;
  };

  /**
   * @brief The input from all of the machine's keyboards, with the US layout.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern KeyboardInput KernelKeyboard;
}
