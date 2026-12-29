/**
 * @file System/Kernel/Sync/Atomic.hpp
 * @brief Implements atomic operations on ordinary variables.
 * @details The variable must be aligned to its size. That is always so, except
 *          for 8-byte integers on 32-bit x86: declare those `alignas(8)`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Macros.hpp>
#include <Base/TypeTraits.hpp>

namespace Kernel {
  namespace Detail {
    /**
     * @brief Names a type with the alignment atomic operations need.
     * @details On 32-bit x86, a @ref UInt64 is only aligned to 4 bytes unless
     *          its declaration asks for more, and a reference to it does not
     *          say that it did. Without knowing, the compiler calls a runtime
     *          library that the kernel lacks.
     * @tparam ValueType The type.
     */
    template<typename ValueType>
    struct AtomicAlignment {
        /**
         * @brief `ValueType`, aligned to its size.
         */
        using Type [[gnu::aligned(sizeof(ValueType))]] = ValueType;
    };

    /**
     * @brief Returns the address of a variable for an atomic operation.
     * @tparam ValueType The variable's type.
     * @param object The variable, aligned to its size.
     * @return Its address.
     */
    template<typename ValueType>
    [[nodiscard]] Q_ALWAYS_INLINE typename AtomicAlignment<ValueType>::Type*
    GetAtomicAddress(ValueType& object) {
      return reinterpret_cast<typename AtomicAlignment<ValueType>::Type*>(
        &object
      );
    }
  }

  /**
   * @brief What an atomic operation promises about the memory accesses around
   *        it.
   * @details
   *   An atomic operation happens all at once: no other processor, thread or
   *   interrupt handler sees it half done. That says nothing about the order in
   *   which others see the accesses before and after it, which the compiler and
   *   the processor may change. The order limits that.
   */
  enum class MemoryOrder : int {
    /**
     * @brief No promise. For values that stand alone, such as counters.
     */
    Relaxed = __ATOMIC_RELAXED,

    /**
     * @brief Accesses after this operation stay after it. For reading a value
     *        that says other data is ready, or for taking a lock.
     * @details Everything done before the @ref MemoryOrder::Release that wrote
     *          the value is then visible. Not for @ref AtomicStore.
     */
    Acquire = __ATOMIC_ACQUIRE,

    /**
     * @brief Accesses before this operation stay before it. For writing a value
     *        that says other data is ready, or for releasing a lock.
     * @details Not for @ref AtomicLoad.
     */
    Release = __ATOMIC_RELEASE
  };

  /**
   * @brief Reads a variable atomically.
   * @tparam ValueType The variable's type: an integer, `bool` or a pointer.
   * @param object The variable.
   * @param order The order: relaxed or acquire.
   * @return Its value.
   */
  template<typename ValueType>
  [[nodiscard]] Q_ALWAYS_INLINE ValueType AtomicLoad(
    const ValueType& object,
    MemoryOrder order
  ) {
    return __atomic_load_n(
      Detail::GetAtomicAddress(object),
      static_cast<int>(order)
    );
  }

  /**
   * @brief Writes a variable atomically.
   * @tparam ValueType The variable's type: an integer, `bool` or a pointer.
   * @param object The variable.
   * @param value The value to write.
   * @param order The order: relaxed or release.
   */
  template<typename ValueType>
  Q_ALWAYS_INLINE void AtomicStore(
    ValueType& object,
    NonDeducedType<ValueType> value,
    MemoryOrder order
  ) {
    __atomic_store_n(
      Detail::GetAtomicAddress(object),
      value,
      static_cast<int>(order)
    );
  }

  /**
   * @brief Writes a variable and returns what it held, as one atomic step.
   * @tparam ValueType The variable's type: an integer, `bool` or a pointer.
   * @param object The variable.
   * @param value The value to write.
   * @param order The order.
   * @return The value before.
   */
  template<typename ValueType>
  [[nodiscard]] Q_ALWAYS_INLINE ValueType AtomicExchange(
    ValueType& object,
    NonDeducedType<ValueType> value,
    MemoryOrder order
  ) {
    return __atomic_exchange_n(
      Detail::GetAtomicAddress(object),
      value,
      static_cast<int>(order)
    );
  }

  /**
   * @brief Adds to a variable atomically.
   * @tparam ValueType The variable's type, an integer.
   * @param object The variable.
   * @param value The number to add.
   * @param order The order.
   * @return The value before.
   */
  template<typename ValueType>
  Q_ALWAYS_INLINE ValueType AtomicAdd(
    ValueType& object,
    NonDeducedType<ValueType> value,
    MemoryOrder order
  ) {
    return __atomic_fetch_add(
      Detail::GetAtomicAddress(object),
      value,
      static_cast<int>(order)
    );
  }

  /**
   * @brief Sets bits of a variable atomically.
   * @tparam ValueType The variable's type, an integer.
   * @param object The variable.
   * @param bits The bits to set; the others keep their value.
   * @param order The order.
   * @return The value before.
   */
  template<typename ValueType>
  Q_ALWAYS_INLINE ValueType AtomicOr(
    ValueType& object,
    NonDeducedType<ValueType> bits,
    MemoryOrder order
  ) {
    return __atomic_fetch_or(
      Detail::GetAtomicAddress(object),
      bits,
      static_cast<int>(order)
    );
  }

  /**
   * @brief Clears bits of a variable atomically.
   * @tparam ValueType The variable's type, an integer.
   * @param object The variable.
   * @param mask The bits to keep; the others are cleared.
   * @param order The order.
   * @return The value before.
   */
  template<typename ValueType>
  Q_ALWAYS_INLINE ValueType AtomicAnd(
    ValueType& object,
    NonDeducedType<ValueType> mask,
    MemoryOrder order
  ) {
    return __atomic_fetch_and(
      Detail::GetAtomicAddress(object),
      mask,
      static_cast<int>(order)
    );
  }
}
