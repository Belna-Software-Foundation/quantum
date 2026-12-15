/**
 * @file System/Kernel/Utility.hpp
 * @brief Implements small helpers for passing objects along: @ref Kernel::Move,
 *        @ref Kernel::Forward and @ref Kernel::AddressOf.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <TypeTraits.hpp>

namespace Kernel {
  /**
   * @brief Marks an object as one whose contents may be taken.
   * @details
   *   Only a cast: it moves nothing itself. It makes the compiler pick the move
   *   constructor or move assignment of whatever receives the result, which
   *   can take over what the object holds instead of copying it. Afterwards,
   *   don't rely on the object's value; only assign to it or destroy it.
   * @tparam ObjectType The deduced type of the argument.
   * @param object The object to give up.
   * @return `object` as an rvalue reference.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr RemoveReferenceType<ObjectType>&& Move(
    ObjectType&& object
  ) noexcept {
    return static_cast<RemoveReferenceType<ObjectType>&&>(object);
  }

  /**
   * @brief Passes a function template's argument on the way it came in.
   * @details
   *   For a parameter declared `ObjectType&&`, where `ObjectType` is a template
   *   parameter of the function: it accepts both an object the caller keeps (an
   *   lvalue) and one it gives up (an rvalue), but inside the function its name
   *   is always an lvalue. `Forward<ObjectType>(object)` restores the
   *   difference, so the next function copies from the first kind and moves
   *   from the second.
   *
   *   This overload takes the parameter by name, the usual case.
   * @tparam ObjectType
   *   The function's template parameter. It must be given explicitly; it holds
   *   which kind the caller passed.
   * @param object The parameter to pass on.
   * @return
   *   `object` as an lvalue reference if the caller passed an lvalue, otherwise
   *   as an rvalue reference.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType&& Forward(
    RemoveReferenceType<ObjectType>& object
  ) noexcept {
    return static_cast<ObjectType&&>(object);
  }

  /**
   * @brief Passes on an argument that is already an rvalue, such as the result
   *        of a call.
   * @details The overload of @ref Forward for anything other than a parameter's
   *          name.
   * @tparam ObjectType The function's template parameter, given explicitly.
   * @param object The object to pass on.
   * @return `object` as an rvalue reference.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType&& Forward(
    RemoveReferenceType<ObjectType>&& object
  ) noexcept {
    return static_cast<ObjectType&&>(object);
  }

  /**
   * @brief Returns an object's real address.
   * @details Unlike `&object`, works even if the object's type overloads
   *          `operator&` to do something else. For templates, which cannot know
   *          what type they are given.
   * @tparam ObjectType The object's type.
   * @param object The object.
   * @return The address of `object`.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType* AddressOf(ObjectType& object) noexcept {
    return __builtin_addressof(object);
  }
}
