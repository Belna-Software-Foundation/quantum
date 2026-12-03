#pragma once

namespace Kernel {
  template<typename ObjectType>
  struct RemoveReference {
      using Type = ObjectType;
  };

  template<typename ObjectType>
  struct RemoveReference<ObjectType&> {
      using Type = ObjectType;
  };

  template<typename ObjectType>
  struct RemoveReference<ObjectType&&> {
      using Type = ObjectType;
  };

  template<typename ObjectType>
  using RemoveReferenceType = typename RemoveReference<ObjectType>::Type;

  template<typename FirstType, typename SecondType>
  inline constexpr bool IsSame = __is_same(FirstType, SecondType);

  template<typename ObjectType>
  inline constexpr bool IsTriviallyDestructible =
    __is_trivially_destructible(ObjectType);
}
