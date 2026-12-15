/**
 * @file System/Kernel/Interrupts/InterruptDispatcher.hpp
 * @brief Declares the table of handlers for the interrupt controller's lines.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Handles an interrupt.
   * @details Runs with interrupts disabled; it must be short and must not
   *          sleep.
   * @param context The context given with the handler.
   */
  using InterruptHandler = void (*)(void* context);

  /**
   * @brief
   *   Calls the handler set for each interrupt line, and counts the interrupts.
   * @details
   *   Bookkeeping only: masking lines is the caller's job (see
   *   @ref SetInterruptHandler). Setting and clearing must not race with
   *   @ref Dispatch; the kernel does both with interrupts disabled.
   */
  class InterruptDispatcher {
    public:
      /**
       * @brief The number of lines.
       */
      static constexpr UInt32 LineCount = Arch::InterruptLineCount;

      /**
       * @brief Sets a line's handler.
       * @details Panics if the line does not exist or already has one.
       * @param line The line.
       * @param handler The handler.
       * @param context Passed to `handler` on every call.
       */
      void SetHandler(UInt32 line, InterruptHandler handler, void* context);

      /**
       * @brief Removes a line's handler.
       * @details Panics if the line does not exist or has none.
       * @param line The line.
       */
      void ClearHandler(UInt32 line);

      /**
       * @brief Tells whether a line has a handler.
       * @details Panics if the line does not exist.
       * @param line The line.
       * @return `true` if it has one.
       */
      [[nodiscard]] bool HasHandler(UInt32 line) const;

      /**
       * @brief Handles an interrupt on a line: calls its handler, if it has
       *        one, and counts the interrupt.
       * @details Panics if the line does not exist.
       * @param line The line.
       */
      void Dispatch(UInt32 line);

      /**
       * @brief Counts the interrupts a line's handlers have handled.
       * @details Panics if the line does not exist.
       * @param line The line.
       * @return The count.
       */
      [[nodiscard]] Size GetHandledCount(UInt32 line) const;

      /**
       * @brief Counts the interrupts that came on a line with no handler.
       * @return The count, over all lines.
       */
      [[nodiscard]] Size GetUnhandledCount() const;

    private:
      /**
       * @brief What is set for one line.
       */
      struct Line {
          /**
           * @brief The handler, or `nullptr`.
           */
          InterruptHandler Handler = nullptr;

          /**
           * @brief The handler's context.
           */
          void* Context = nullptr;

          /**
           * @brief The interrupts handled.
           */
          Size HandledCount = 0;
      };

      /**
       * @brief Each line's handler and count.
       */
      Line Lines[LineCount];

      /**
       * @brief The interrupts that came on a line with no handler.
       */
      Size UnhandledCount = 0;

      /**
       * @brief Returns a line's entry.
       * @details Panics if the line does not exist.
       * @param line The line.
       * @return Its entry.
       */
      [[nodiscard]] Line& GetLine(UInt32 line);

      /**
       * @copydoc GetLine
       */
      [[nodiscard]] const Line& GetLine(UInt32 line) const;
  };
}
