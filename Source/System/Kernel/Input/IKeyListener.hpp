/**
 * @file System/Kernel/Input/IKeyListener.hpp
 * @brief Declares the interface of code that a keyboard device calls.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/KeyMovement.hpp>

namespace Kernel {
  /**
   * @brief Something that a @ref KeyboardDevice tells about its keys.
   * @details Never destroyed through this interface, so its destructor is
   *          protected rather than virtual.
   */
  class IKeyListener {
    public:
      /**
       * @brief Handles a key that moved.
       * @details Runs in an interrupt handler, so the rules of
       *          @ref IInterruptHandler::HandleInterrupt apply.
       * @param movement The key, never @ref Key::None, and how it moved.
       */
      virtual void HandleKey(const KeyMovement& movement) = 0;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~IKeyListener() = default;
  };
}
