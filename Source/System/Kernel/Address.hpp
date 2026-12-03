#pragma once

#include <TypeTraits.hpp>
#include <Types.hpp>

namespace Kernel {
  struct PhysicalAddressSpace;
  struct VirtualAddressSpace;

  template<typename AddressSpaceType>
  class Address {
    public:
      constexpr Address() = default;

      constexpr explicit Address(UIntPtr value) : value(value) {}

      [[nodiscard]] static Address FromPointer(const volatile void* pointer)
        requires IsSame<AddressSpaceType, VirtualAddressSpace>
      {
        return Address(reinterpret_cast<UIntPtr>(pointer));
      }

      template<typename PointeeType>
      [[nodiscard]] PointeeType* ToPointer() const
        requires IsSame<AddressSpaceType, VirtualAddressSpace>
      {
        return reinterpret_cast<PointeeType*>(value);
      }

      [[nodiscard]] constexpr UIntPtr GetValue() const {
        return value;
      }

      [[nodiscard]] constexpr bool IsNull() const {
        return value == 0;
      }

      [[nodiscard]] constexpr bool IsAligned(Size alignment) const {
        return (value & (alignment - 1)) == 0;
      }

      [[nodiscard]] constexpr Address AlignDown(Size alignment) const {
        return Address(value & ~static_cast<UIntPtr>(alignment - 1));
      }

      [[nodiscard]] constexpr Address AlignUp(Size alignment) const {
        return Address(
          (value + alignment - 1) & ~static_cast<UIntPtr>(alignment - 1)
        );
      }

      constexpr Address& operator+=(Size byteCount) {
        value += byteCount;

        return *this;
      }

      constexpr Address& operator-=(Size byteCount) {
        value -= byteCount;

        return *this;
      }

      [[nodiscard]] friend constexpr Address operator+(
        Address address,
        Size byteCount
      ) {
        return address += byteCount;
      }

      [[nodiscard]] friend constexpr Address operator-(
        Address address,
        Size byteCount
      ) {
        return address -= byteCount;
      }

      [[nodiscard]] friend constexpr Offset operator-(
        Address left,
        Address right
      ) {
        return static_cast<Offset>(left.value - right.value);
      }

      [[nodiscard]] friend constexpr bool operator==(Address, Address) =
        default;

      [[nodiscard]] friend constexpr bool operator<(
        Address left,
        Address right
      ) {
        return left.value < right.value;
      }

      [[nodiscard]] friend constexpr bool operator<=(
        Address left,
        Address right
      ) {
        return left.value <= right.value;
      }

      [[nodiscard]] friend constexpr bool operator>(
        Address left,
        Address right
      ) {
        return left.value > right.value;
      }

      [[nodiscard]] friend constexpr bool operator>=(
        Address left,
        Address right
      ) {
        return left.value >= right.value;
      }

    private:
      UIntPtr value = 0;
  };

  using PhysicalAddress = Address<PhysicalAddressSpace>;
  using VirtualAddress = Address<VirtualAddressSpace>;
}
