/**
 * @file System/Kernel/Arch/x86/Interrupts/InterruptController.hpp
 * @brief Declares the interrupt controller: the two cascaded 8259 PICs.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The interrupt controller: two 8259 PICs, the second one connected
   *        to line 2 of the first.
   * @details
   *   Devices raise the controller's lines, and the controller interrupts the
   *   processor for each line that is not masked. Portable code sets handlers
   *   through @ref Kernel::InterruptDispatcher, which masks and unmasks the
   *   lines here.
   */
  class InterruptController {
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
       * @brief Programs both PICs and masks every line.
       * @details
       *   Moves the lines to vectors 32 to 47; the BIOS leaves them on 8 to
       *   15, where they would look like CPU exceptions. Call once, with
       *   interrupts disabled, after @ref InitializeCPU.
       */
      void Initialize();

      /**
       * @brief Stops a line from interrupting the processor.
       * @details Panics if `line` is not below @ref LineCount.
       * @param line The line.
       */
      void Mask(UInt32 line);

      /**
       * @brief Lets a line interrupt the processor.
       * @details Panics if `line` is not below @ref LineCount.
       * @param line The line.
       */
      void Unmask(UInt32 line);

      /**
       * @brief Tells whether a line is masked.
       * @param line The line, below @ref LineCount. Not checked.
       * @return `true` if the line cannot interrupt the processor.
       */
      [[nodiscard]] bool IsMasked(UInt32 line) const {
        return (MaskedLines & (1 << line)) != 0;
      }

      /**
       * @brief Handles an interrupt from one of the lines.
       * @details
       *   The interrupt entry code calls this, with interrupts disabled.
       *   Ignores a spurious interrupt on line 7 or 15. Otherwise has
       *   @ref Kernel::KernelInterrupts dispatch it to the line's handler,
       *   then tells the PICs the interrupt is done. Last, lets
       *   @ref Kernel::KernelScheduler switch threads if the handler made one
       *   ready, so this may return much later.
       * @param line The line.
       */
      void HandleInterrupt(UInt32 line);

      /**
       * @brief Counts the spurious interrupts ignored so far.
       * @return The count.
       */
      [[nodiscard]] Size GetSpuriousCount() const {
        return SpuriousInterrupts;
      }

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
       * @brief The number of spurious interrupts ignored.
       */
      Size SpuriousInterrupts = 0;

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

  /**
   * @brief The machine's interrupt controller.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern InterruptController KernelInterruptController;
}
