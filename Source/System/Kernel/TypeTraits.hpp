/**
 * @file System/Kernel/TypeTraits.hpp
 * @brief Compile-time type queries and transformations, like `<type_traits>`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Equivalent of `std::remove_reference`: `Type` is `ObjectType`
   *        without any reference.
   * @tparam ObjectType The type to strip.
   */
  template<typename ObjectType>
  struct RemoveReference {
      /** @brief `ObjectType`, which is not a reference. */
      using Type = ObjectType;
  };

  /**
   * @brief `RemoveReference` for lvalue references.
   * @tparam ObjectType The referenced type.
   */
  template<typename ObjectType>
  struct RemoveReference<ObjectType&> {
      /** @brief The referenced type. */
      using Type = ObjectType;
  };

  /**
   * @brief `RemoveReference` for rvalue references.
   * @tparam ObjectType The referenced type.
   */
  template<typename ObjectType>
  struct RemoveReference<ObjectType&&> {
      /** @brief The referenced type. */
      using Type = ObjectType;
  };

  /**
   * @brief Equivalent of `std::remove_reference_t`.
   * @tparam ObjectType The type to strip.
   */
  template<typename ObjectType>
  using RemoveReferenceType = typename RemoveReference<ObjectType>::Type;

  /**
   * @brief Equivalent of `std::is_same_v`: `true` if both are the same type.
   * @tparam FirstType The first type.
   * @tparam SecondType The second type.
   */
  template<typename FirstType, typename SecondType>
  inline constexpr bool IsSame = __is_same(FirstType, SecondType);

  /**
   * @brief Equivalent of `std::is_trivially_destructible_v`.
   * @tparam ObjectType The type to test.
   */
  template<typename ObjectType>
  inline constexpr bool IsTriviallyDestructible =
    __is_trivially_destructible(ObjectType);
}
