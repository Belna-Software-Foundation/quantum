#pragma once

#include <TypeTraits.hpp>

namespace Kernel {
  /**
   * @brief Equivalent of `std::move`.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr RemoveReferenceType<ObjectType>&& Move(
    ObjectType&& object
  ) noexcept {
    return static_cast<RemoveReferenceType<ObjectType>&&>(object);
  }

  /**
   * @brief Equivalent of `std::forward`.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType&& Forward(
    RemoveReferenceType<ObjectType>& object
  ) noexcept {
    return static_cast<ObjectType&&>(object);
  }

  /**
   * @brief Equivalent of `std::forward`.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType&& Forward(
    RemoveReferenceType<ObjectType>&& object
  ) noexcept {
    return static_cast<ObjectType&&>(object);
  }

  /**
   * @brief Equivalent of `std::addressof`.
   */
  template<typename ObjectType>
  [[nodiscard]] constexpr ObjectType* AddressOf(ObjectType& object) noexcept {
    return __builtin_addressof(object);
  }
}
