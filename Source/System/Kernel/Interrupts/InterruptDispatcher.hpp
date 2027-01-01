/**
 * @file System/Kernel/Interrupts/InterruptDispatcher.hpp
 * @brief Declares the table of handlers for the interrupt controller's lines.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Interrupts/IInterruptHandler.hpp>
#include <Interrupts/InterruptControllerDevice.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief
   *   Calls the handler set for each interrupt line, and counts the interrupts.
   * @details
   *   A line is one input of the interrupt controller, which a device raises
   *   to interrupt the processor. Every line starts masked, meaning the
   *   controller holds its interrupts back. Setting a handler unmasks the
   *   line, and clearing the handler masks it again.
   *
   *   Setting and clearing happen with interrupts disabled, so they never run
   *   in the middle of @ref HandleInterrupt on the same processor.
   */
  class InterruptDispatcher {
    public:
      /**
       * @brief The most lines that an interrupt controller can have.
       */
      static constexpr UInt32 MaximumLineCount = 32;

      /**
       * @brief Starts the controller, and uses its lines from then on.
       * @details
       *   Call once, with interrupts disabled. There are no lines before.
       *   Panics if the controller does not start, or if it has more than
       *   @ref MaximumLineCount lines.
       * @param controller The controller, which must outlive this object.
       */
      void Start(InterruptControllerDevice& controller);

      /**
       * @brief Returns the number of lines.
       * @return The number, or 0 before @ref Start.
       */
      [[nodiscard]] UInt32 GetLineCount() const {
        return LineCount;
      }

      /**
       * @brief Sets a line's handler and unmasks the line.
       * @details Panics if the line does not exist or already has a handler.
       * @param line The line.
       * @param handler
       *   The handler, which is called for each of the line's interrupts until
       *   @ref ClearHandler removes it. It must stay alive until then.
       */
      void SetHandler(UInt32 line, IInterruptHandler& handler);

      /**
       * @brief Masks a line and removes its handler.
       * @details Panics if the line does not exist or has no handler.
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
       * @details
       *   The arch interrupt entry code calls this, with interrupts disabled.
       *   Once the controller knows that the interrupt is handled, it lets
       *   @ref KernelScheduler switch threads if the handler made one ready, so
       *   this may return much later. Panics if the line does not exist.
       * @param line The line.
       */
      void HandleInterrupt(UInt32 line);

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

      /**
       * @brief Counts the interrupts that no device had raised.
       * @return The count, over all lines.
       */
      [[nodiscard]] Size GetSpuriousCount() const;

    private:
      /**
       * @brief What is set for one line.
       */
      struct Line {
          /**
           * @brief The handler, or `nullptr`.
           */
          IInterruptHandler* Handler = nullptr;

          /**
           * @brief The interrupts handled.
           */
          Size HandledCount = 0;
      };

      /**
       * @brief The controller, or `nullptr` before @ref Start.
       */
      InterruptControllerDevice* Controller = nullptr;

      /**
       * @brief The number of lines the controller has.
       */
      UInt32 LineCount = 0;

      /**
       * @brief Each line's handler and count.
       */
      Line Lines[MaximumLineCount];

      /**
       * @brief The interrupts that came on a line with no handler.
       */
      Size UnhandledCount = 0;

      /**
       * @brief The interrupts that no device had raised.
       */
      Size SpuriousCount = 0;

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

  /**
   * @brief The kernel's interrupt handlers.
   * @details Constant initialized: no constructor runs for globals. Every line
   *          starts with no handler.
   */
  extern InterruptDispatcher KernelInterrupts;
}
