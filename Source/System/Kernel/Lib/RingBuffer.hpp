/**
 * @file System/Kernel/Lib/RingBuffer.hpp
 * @brief Implements @ref Kernel::RingBuffer, a queue of values with a fixed
 *        size.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Macros.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A queue of values that holds a fixed number of them.
   * @details
   *   The values are stored in the object itself, so it never allocates memory
   *   and an interrupt handler can use it. Not safe to use from two places at
   *   once; the user locks.
   * @tparam ValueType The type of the values, which can be created without
   *                   arguments and copied.
   * @tparam Capacity The most values the queue holds.
   */
  template<typename ValueType, Size Capacity>
  class RingBuffer {
    public:
      static_assert(Capacity > 0, "a queue needs room for a value");

      /**
       * @brief Tells whether there are no values.
       * @return `true` if the queue is empty.
       */
      [[nodiscard]] constexpr bool IsEmpty() const {
        return Count == 0;
      }

      /**
       * @brief Tells whether there is no room for another value.
       * @return `true` if the queue is full.
       */
      [[nodiscard]] constexpr bool IsFull() const {
        return Count == Capacity;
      }

      /**
       * @brief Returns the number of values in the queue.
       * @return The number, at most `Capacity`.
       */
      [[nodiscard]] constexpr Size GetCount() const {
        return Count;
      }

      /**
       * @brief Adds a value behind the others, if there is room.
       * @param value The value, which is copied.
       * @return `false` if the queue is full. It is then left as it was.
       */
      [[nodiscard]] constexpr bool Add(const ValueType& value) {
        if (IsFull()) {
          return false;
        } else {
          Values[(First + Count) % Capacity] = value;
          ++Count;

          return true;
        }
      }

      /**
       * @brief Takes the value that was added first. Traps if the queue is
       *        empty.
       * @return The value.
       */
      [[nodiscard]] constexpr ValueType Take() {
        if (IsEmpty()) {
          Q_TRAP();
        } else {
          ValueType value = Values[First];

          First = (First + 1) % Capacity;
          --Count;

          return value;
        }
      }

    private:
      /**
       * @brief The values, of which those from @ref First on, wrapping around
       *        at the end, are in the queue.
       */
      ValueType Values[Capacity] = {};

      /**
       * @brief The index of the value that was added first.
       */
      Size First = 0;

      /**
       * @brief The number of values in the queue.
       */
      Size Count = 0;
  };
}
