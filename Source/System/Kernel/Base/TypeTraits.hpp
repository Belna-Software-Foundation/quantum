/**
 * @file System/Kernel/Base/TypeTraits.hpp
 * @brief Defines templates that answer questions about types, or turn one type
 *        into another, at compile time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Strips the reference from a type: @ref Type is `ObjectType` without
   *        its `&` or `&&`.
   * @details This is the case for a type that is not a reference, which stays
   *          as it is; the specializations below handle references. Use
   *          @ref RemoveReferenceType to get the result directly.
   * @tparam ObjectType The type to strip.
   */
  template<typename ObjectType>
  struct RemoveReference {
      /**
       * @brief `ObjectType`, which is not a reference.
       */
      using Type = ObjectType;
  };

  /**
   * @brief @ref RemoveReference for lvalue references (`ObjectType&`).
   * @tparam ObjectType The referenced type.
   */
  template<typename ObjectType>
  struct RemoveReference<ObjectType&> {
      /**
       * @brief The referenced type.
       */
      using Type = ObjectType;
  };

  /**
   * @brief @ref RemoveReference for rvalue references (`ObjectType&&`).
   * @tparam ObjectType The referenced type.
   */
  template<typename ObjectType>
  struct RemoveReference<ObjectType&&> {
      /**
       * @brief The referenced type.
       */
      using Type = ObjectType;
  };

  /**
   * @brief A type without its reference: `int`, `int&` and `int&&` all give
   *        `int`.
   * @tparam ObjectType The type to strip.
   */
  template<typename ObjectType>
  using RemoveReferenceType = typename RemoveReference<ObjectType>::Type;

  /**
   * @brief Holds a type unchanged, as @ref Type.
   * @details Use @ref NonDeducedType to get the result directly.
   * @tparam ObjectType The type.
   */
  template<typename ObjectType>
  struct TypeHolder {
      /**
       * @brief `ObjectType`.
       */
      using Type = ObjectType;
  };

  /**
   * @brief The type itself, but not used to work out a template parameter.
   * @details
   *   When a function template is called without naming its parameters, the
   *   compiler works them out from the arguments, which must all agree. A
   *   parameter declared with this is left out of that and converted instead.
   *   It lets a function take an @ref UInt64 variable and the `int` value `1`.
   * @tparam ObjectType The type.
   */
  template<typename ObjectType>
  using NonDeducedType = typename TypeHolder<ObjectType>::Type;

  /**
   * @brief `true` if both are exactly the same type.
   * @details `const` and references count: `int`, `const int` and `int&` are
   *          three different types.
   * @tparam FirstType The first type.
   * @tparam SecondType The second type.
   */
  template<typename FirstType, typename SecondType>
  inline constexpr bool IsSame = __is_same(FirstType, SecondType);

  /**
   * @brief `true` if destroying an object of the type runs no code.
   * @details True of integers, pointers, and classes whose members are all like
   *          that and that declare no destructor of their own. Such an object
   *          can be dropped without calling its destructor.
   * @tparam ObjectType The type to test.
   */
  template<typename ObjectType>
  inline constexpr bool IsTriviallyDestructible =
    __is_trivially_destructible(ObjectType);
}
