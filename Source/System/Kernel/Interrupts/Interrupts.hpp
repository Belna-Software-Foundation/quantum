/**
 * @file System/Kernel/Interrupts/Interrupts.hpp
 * @brief Declares the kernel's interrupt handlers: setting them, and the entry
 *        the arch code calls.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Interrupts/InterruptDispatcher.hpp>

namespace Kernel {
  /**
   * @brief Sets up the interrupt controller with every line masked.
   * @details Call once, with interrupts disabled, after the arch code has set
   *          up the processor.
   */
  void InitializeInterrupts();

  /**
   * @brief Sets a line's handler and unmasks the line.
   * @details Panics if the line does not exist or already has a handler.
   * @param line The line.
   * @param handler The handler; runs with interrupts disabled.
   * @param context Passed to `handler` on every call.
   */
  void SetInterruptHandler(
    UInt32 line,
    InterruptHandler handler,
    void* context
  );

  /**
   * @brief Masks a line and removes its handler.
   * @details Panics if the line does not exist or has no handler.
   * @param line The line.
   */
  void ClearInterruptHandler(UInt32 line);

  /**
   * @brief Handles an interrupt on a line; called by the arch code.
   * @param line The line.
   */
  void HandleInterruptLine(UInt32 line);

  /**
   * @brief Returns the kernel's interrupt handlers, for their counts.
   * @return The dispatcher.
   */
  [[nodiscard]] const InterruptDispatcher& GetInterruptDispatcher();
}
