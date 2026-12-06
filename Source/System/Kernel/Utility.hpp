/**
 * @file System/Kernel/Utility.hpp
 * @brief `Move`, `Forward` and `AddressOf`, like `<utility>` and `<memory>`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <TypeTraits.hpp>

namespace Kernel {
  /**
   * @brief Equivalent of `std::move`.
   * @tparam ObjectType The deduced type of the argument.
   * @param object The object to cast.
   * @return `object` as an rvalue reference.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr RemoveReferenceType<ObjectType>&& Move(
    ObjectType&& object
  ) noexcept {
    return static_cast<RemoveReferenceType<ObjectType>&&>(object);
  }

  /**
   * @brief Equivalent of `std::forward`.
   * @details The overload for lvalues.
   * @tparam ObjectType The forwarding reference's template argument, given
   *                    explicitly.
   * @param object The object to forward.
   * @return `object` as an rvalue reference if `ObjectType` is not an lvalue
   *         reference, otherwise as an lvalue reference.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType&& Forward(
    RemoveReferenceType<ObjectType>& object
  ) noexcept {
    return static_cast<ObjectType&&>(object);
  }

  /**
   * @brief Equivalent of `std::forward`.
   * @details The overload for rvalues.
   * @tparam ObjectType The forwarding reference's template argument, given
   *                    explicitly.
   * @param object The object to forward.
   * @return `object` as an rvalue reference.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType&& Forward(
    RemoveReferenceType<ObjectType>&& object
  ) noexcept {
    return static_cast<ObjectType&&>(object);
  }

  /**
   * @brief Equivalent of `std::addressof`.
   * @details Ignores any overloaded `operator&`.
   * @tparam ObjectType The object's type.
   * @param object The object.
   * @return The address of `object`.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType* AddressOf(ObjectType& object) noexcept {
    return __builtin_addressof(object);
  }
}
