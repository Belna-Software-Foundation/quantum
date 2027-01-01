/**
 * @file System/Kernel/Arch/x86/Interrupts/Intel8259Device.hpp
 * @brief Declares the interrupt controller: the two cascaded 8259 PICs.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Interrupts/InterruptControllerDevice.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The interrupt controller: two 8259 PICs, the second one connected
   *        to line 2 of the first.
   * @details
   *   Starting it moves the lines to vectors 32 to 47; the BIOS leaves them on
   *   8 to 15, where they would look like CPU exceptions. Start it with
   *   interrupts disabled, after @ref InitializeCPU.
   */
  class Intel8259Device final : public InterruptControllerDevice {
    public:
      /**
       * @brief The number of interrupt lines: 8 on each PIC.
       */
      static constexpr UInt32 LineCount = 16;

      /**
       * @brief The vector of interrupt line 0; line `n` is vector 32 + `n`.
       */
      static constexpr UInt32 FirstVector = 32;

      /**
       * @brief Creates the object, without touching the hardware.
       */
      constexpr Intel8259Device()
        : InterruptControllerDevice("8259 interrupt controller") {}

      /**
       * @brief Returns the number of lines.
       * @return @ref LineCount.
       */
      [[nodiscard]] UInt32 GetLineCount() const override {
        return LineCount;
      }

      /**
       * @brief Stops a line from interrupting the processor.
       * @details Panics if `line` is not below @ref LineCount.
       * @param line The line.
       */
      void Mask(UInt32 line) override;

      /**
       * @brief Lets a line interrupt the processor.
       * @details Panics if `line` is not below @ref LineCount.
       * @param line The line.
       */
      void Unmask(UInt32 line) override;

      /**
       * @brief Tells whether a line's interrupt is real.
       * @details Only those on line 7 and 15, the last of each PIC, can be
       *          spurious.
       * @param line The line.
       * @return `false` if it is spurious.
       */
      [[nodiscard]] bool BeginInterrupt(UInt32 line) override;

      /**
       * @brief Tells the PICs that a line's interrupt is done.
       * @details Until then, they hold back the line, and all lines with a
       *          lower priority.
       * @param line The line.
       */
      void EndInterrupt(UInt32 line) override;

    private:
      /**
       * @brief The first PIC's line that the second PIC is connected to.
       */
      static constexpr UInt32 CascadeLine = 2;

      /**
       * @brief The lines currently masked, the first PIC's in the low byte.
       * @details Starts with everything masked but @ref CascadeLine.
       */
      UInt16 MaskedLines = 0xFFFF & ~(1 << CascadeLine);

      /**
       * @brief Programs both PICs and masks every line.
       * @return Success. Every PC has the PICs, or something that acts like
       *         them.
       */
      [[nodiscard]] Result<void> Initialize() override;

      /**
       * @brief Sets or clears a line's mask bit and writes it to the PICs.
       * @details Panics if the line does not exist.
       * @param line The line.
       * @param masked Whether to mask it.
       */
      void SetLineMasked(UInt32 line, bool masked);

      /**
       * @brief Writes @ref MaskedLines to both PICs.
       */
      void WriteMasks() const;
  };
}
