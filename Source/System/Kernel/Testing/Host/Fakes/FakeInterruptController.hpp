/**
 * @file System/Kernel/Testing/Host/Fakes/FakeInterruptController.hpp
 * @brief Implements an interrupt controller that only keeps its state.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Interrupts/InterruptControllerDevice.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief An interrupt controller without hardware, which the tests can look
   *        into.
   */
  class FakeInterruptController final : public InterruptControllerDevice {
    public:
      /**
       * @brief Creates the controller, with every line masked.
       * @param lineCount The number of lines.
       */
      explicit FakeInterruptController(UInt32 lineCount = 16)
        : InterruptControllerDevice("Fake interrupt controller"),
          LineCount(lineCount) {}

      /**
       * @brief Whether the controller starts.
       */
      bool IsPresent = true;

      /**
       * @brief Whether the next interrupts are spurious.
       */
      bool IsSpurious = false;

      /**
       * @brief The number of interrupts begun, spurious ones included.
       */
      int BeginCount = 0;

      /**
       * @brief The number of interrupts ended.
       */
      int EndCount = 0;

      [[nodiscard]] UInt32 GetLineCount() const override {
        return LineCount;
      }

      void Mask(UInt32 line) override {
        MaskedLines |= UInt64(1) << line;
      }

      void Unmask(UInt32 line) override {
        MaskedLines &= ~(UInt64(1) << line);
      }

      /**
       * @brief Tells whether a line is masked.
       * @param line The line.
       * @return `true` if it is.
       */
      [[nodiscard]] bool IsMasked(UInt32 line) const {
        return (MaskedLines & (UInt64(1) << line)) != 0;
      }

      [[nodiscard]] bool BeginInterrupt(UInt32) override {
        ++BeginCount;

        return !IsSpurious;
      }

      void EndInterrupt(UInt32) override {
        ++EndCount;
      }

    private:
      /**
       * @brief The number of lines.
       */
      UInt32 LineCount;

      /**
       * @brief A bit for each line, set while it is masked.
       */
      UInt64 MaskedLines = ~UInt64(0);

      [[nodiscard]] Result<void> Initialize() override {
        return IsPresent
          ? Result<void>::Success()
          : Result<void>::Failure(Error::NotFound);
      }
  };
}
