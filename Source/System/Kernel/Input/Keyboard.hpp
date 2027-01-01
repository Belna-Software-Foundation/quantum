/**
 * @file System/Kernel/Input/Keyboard.hpp
 * @brief Declares the keyboard that threads read keys from.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Bitmap.hpp>
#include <Input/Key.hpp>
#include <Input/KeyboardLayout.hpp>
#include <Input/KeyEvent.hpp>
#include <Input/ScanCodeDecoder.hpp>
#include <Interrupts/IInterruptHandler.hpp>
#include <Result.hpp>
#include <RingBuffer.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/WaitQueue.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The keys pressed and released on the machine's keyboard.
   * @details
   *   The keyboard handles its interrupt itself: it turns what the hardware
   *   sent into a @ref KeyEvent and stores that until a thread reads it. Each
   *   event goes to one thread only.
   *
   *   It has room for @ref EventCapacity events. While it is full, further ones
   *   are lost, but it still notices which keys are held, so the modifiers of
   *   later events are right.
   */
  class Keyboard final : public IInterruptHandler {
    public:
      /**
       * @brief The most events that are stored.
       */
      static constexpr Size EventCapacity = 64;

      /**
       * @brief Creates the keyboard, without touching the hardware.
       * @param layout What the keys type. It must outlive the keyboard.
       */
      constexpr explicit Keyboard(const KeyboardLayout& layout)
        : Layout(layout) {}

      Keyboard(const Keyboard&) = delete;
      Keyboard& operator=(const Keyboard&) = delete;

      /**
       * @brief Turns on the arch keyboard controller, with this object handling
       *        its interrupts.
       * @details
       *   Call once, after the interrupt controller is set up. Keys arrive once
       *   interrupts are enabled. Panics if the keyboard's interrupt line
       *   already has a handler.
       * @return Success, or @ref Error::NotFound if there is no keyboard
       *         controller. No keys arrive then.
       */
      [[nodiscard]] Result<void> Start();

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
       * @brief Handles the keyboard's interrupt by storing what happened.
       */
      void HandleInterrupt() override;

    private:
      /**
       * @brief What the keys type.
       */
      const KeyboardLayout& Layout;

      /**
       * @brief Turns scan codes into keys. Only for @ref HandleInterrupt.
       */
      ScanCodeDecoder Decoder;

      /**
       * @brief The words of @ref HeldKeys.
       */
      UInt32 HeldKeyWords[Bitmap::GetWordCount(KeyCount)] = {};

      /**
       * @brief Which keys are down, by @ref Key. Only for @ref HandleInterrupt.
       */
      Bitmap HeldKeys {HeldKeyWords};

      /**
       * @brief Whether Caps Lock is on. Only for @ref HandleInterrupt.
       */
      bool CapsLock = false;

      /**
       * @brief Whether Num Lock is on. Only for @ref HandleInterrupt.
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
       * @brief Notes that a key moved, and fills in the rest of its event.
       * @param event The event, with the key and whether it was pressed.
       */
      void Complete(KeyEvent& event);

      /**
       * @brief Tells whether a key is down.
       * @param key The key.
       * @return `true` if it was pressed and not released since.
       */
      [[nodiscard]] bool IsHeld(Key key) const;
  };

  /**
   * @brief The machine's keyboard, with the US layout.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern Keyboard KernelKeyboard;
}
