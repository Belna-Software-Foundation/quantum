/**
 * @file System/Kernel/CPU/CPULocal.hpp
 * @brief Implements @ref Kernel::CPULocal, which holds one copy of a value for
 *        each processor.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>
#include <CPU/PerCPU.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief One copy of a value for each processor.
   * @details
   *   For data that each processor mostly uses on its own, such as a cache of
   *   free objects, so that processors don't wait on each other for it. The
   *   copies are not protected: a copy that another processor may also reach
   *   (to drain a cache, say) needs a lock of its own inside `ValueType`.
   * @tparam ValueType The type of each copy.
   */
  template<typename ValueType>
  class CPULocal {
    public:
      /**
       * @brief The number of copies: one for each possible processor.
       */
      static constexpr UInt32 Count = MaximumCPUCount;

      /**
       * @brief Returns the copy of the processor this code is running on.
       * @details
       *   With interrupts enabled, the thread can lose the processor at any
       *   time, and may later continue on another one. The copy is then no
       *   longer the current processor's, and other threads may use it too. So
       *   either disable interrupts before the call, for as long as the copy is
       *   used, or give each copy a lock and take it: the copy may then be
       *   another processor's, which only costs time.
       * @return The current processor's copy.
       */
      [[nodiscard]] ValueType& GetCurrent() {
        return Values[Arch::GetCurrentCPU().Index];
      }

      /**
       * @brief Returns one processor's copy.
       * @param cpu The processor's index, below @ref Count. Not checked.
       * @return That processor's copy.
       */
      [[nodiscard]] constexpr ValueType& Get(UInt32 cpu) {
        return Values[cpu];
      }

      /**
       * @brief Returns one processor's copy, for reading.
       * @param cpu The processor's index, below @ref Count. Not checked.
       * @return That processor's copy.
       */
      [[nodiscard]] constexpr const ValueType& Get(UInt32 cpu) const {
        return Values[cpu];
      }

    private:
      /**
       * @brief The copies, indexed by processor.
       */
      ValueType Values[Count];
  };
}
