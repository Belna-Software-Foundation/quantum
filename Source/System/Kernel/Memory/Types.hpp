/**
 * @file System/Kernel/Memory/Types.hpp
 * @brief Implements strong types for memory addresses.
 * @details Physical addresses, virtual addresses and page frame numbers are
 *          distinct types: mixing them does not compile.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Base/TypeTraits.hpp>

namespace Kernel {
  /**
   * @brief The bit shift between addresses and frames: log2 of @ref PageSize.
   */
  inline constexpr Size PageShift = 12;

  /**
   * @brief The size of a page in bytes (4 KiB).
   */
  inline constexpr Size PageSize = Size(1) << PageShift;

  /**
   * @brief Returns the number of pages needed to hold a number of bytes.
   * @details Rounds up, and cannot overflow however large `bytes` is.
   * @param bytes The number of bytes.
   * @return The number of pages, which is 0 for 0 bytes.
   */
  [[nodiscard]] constexpr Size GetPageCount(Size bytes) {
    return bytes / PageSize + (bytes % PageSize != 0 ? 1 : 0);
  }

  /**
   * @brief Tag type for addresses in the physical address space.
   */
  struct PhysicalAddressSpace;

  /**
   * @brief Tag type for addresses in the virtual address space.
   */
  struct VirtualAddressSpace;

  /**
   * @brief A byte address in one address space.
   * @details Addresses in different spaces are different types, so they cannot
   *          be mixed without an explicit conversion.
   * @tparam AddressSpaceType `PhysicalAddressSpace` or `VirtualAddressSpace`.
   */
  template<typename AddressSpaceType>
  class Address {
    public:
      /**
       * @brief Creates the null address.
       */
      constexpr Address() = default;

      /**
       * @brief Creates an address from its numeric value.
       * @param value The address.
       */
      constexpr explicit Address(UIntPtr value) : Value(value) {}

      /**
       * @brief Creates a virtual address from a pointer. Virtual addresses
       *        only.
       * @param pointer The pointer.
       * @return The address `pointer` points to.
       */
      [[nodiscard]] static Address FromPointer(const volatile void* pointer)
        requires IsSame<AddressSpaceType, VirtualAddressSpace>
      {
        return Address(reinterpret_cast<UIntPtr>(pointer));
      }

      /**
       * @brief Converts a virtual address to a pointer. Virtual addresses
       *        only.
       * @tparam PointeeType The type the pointer points to.
       * @return A pointer to this address.
       */
      template<typename PointeeType>
      [[nodiscard]] PointeeType* ToPointer() const
        requires IsSame<AddressSpaceType, VirtualAddressSpace>
      {
        return reinterpret_cast<PointeeType*>(Value);
      }

      /**
       * @brief Returns the address's numeric value.
       * @return The address.
       */
      [[nodiscard]] constexpr UIntPtr GetValue() const {
        return Value;
      }

      /**
       * @brief Tells whether this is address `0`.
       * @return `true` if the address is `0`.
       */
      [[nodiscard]] constexpr bool IsNull() const {
        return Value == 0;
      }

      /**
       * @brief Tells whether the address is a multiple of `alignment`.
       * @param alignment The alignment in bytes; must be a power of two.
       * @return `true` if the address is aligned.
       */
      [[nodiscard]] constexpr bool IsAligned(Size alignment) const {
        return (Value & (alignment - 1)) == 0;
      }

      /**
       * @brief Rounds the address down to a multiple of `alignment`.
       * @param alignment The alignment in bytes; must be a power of two.
       * @return The highest aligned address not above this one.
       */
      [[nodiscard]] constexpr Address AlignDown(Size alignment) const {
        return Address(Value & ~static_cast<UIntPtr>(alignment - 1));
      }

      /**
       * @brief Rounds the address up to a multiple of `alignment`.
       * @param alignment The alignment in bytes; must be a power of two.
       * @return The lowest aligned address not below this one. Wraps if
       *         that is past the top of the address space.
       */
      [[nodiscard]] constexpr Address AlignUp(Size alignment) const {
        return Address(
          (Value + alignment - 1) & ~static_cast<UIntPtr>(alignment - 1)
        );
      }

      /**
       * @brief Advances the address.
       * @param byteCount The number of bytes to add.
       * @return This address.
       */
      constexpr Address& operator+=(Size byteCount) {
        Value += byteCount;

        return *this;
      }

      /**
       * @brief Moves the address back.
       * @param byteCount The number of bytes to subtract.
       * @return This address.
       */
      constexpr Address& operator-=(Size byteCount) {
        Value -= byteCount;

        return *this;
      }

      /**
       * @brief Adds a byte count to an address.
       * @param address The address.
       * @param byteCount The number of bytes to add.
       * @return The address `byteCount` bytes above `address`.
       */
      [[nodiscard]] friend constexpr Address operator+(
        Address address,
        Size byteCount
      ) {
        return address += byteCount;
      }

      /**
       * @brief Subtracts a byte count from an address.
       * @param address The address.
       * @param byteCount The number of bytes to subtract.
       * @return The address `byteCount` bytes below `address`.
       */
      [[nodiscard]] friend constexpr Address operator-(
        Address address,
        Size byteCount
      ) {
        return address -= byteCount;
      }

      /**
       * @brief Returns the distance between two addresses.
       * @param left The address to measure to.
       * @param right The address to measure from.
       * @return `left` minus `right`, in bytes.
       */
      [[nodiscard]] friend constexpr Offset operator-(
        Address left,
        Address right
      ) {
        return static_cast<Offset>(left.Value - right.Value);
      }

      /**
       * @brief Tells whether two addresses are equal.
       * @return `true` if both addresses have the same value.
       */
      [[nodiscard]] friend constexpr bool operator==(Address, Address) =
        default;

      /**
       * @brief Tells whether `left` is below `right`.
       * @param left The first address.
       * @param right The second address.
       * @return `true` if `left < right`.
       */
      [[nodiscard]] friend constexpr bool operator<(
        Address left,
        Address right
      ) {
        return left.Value < right.Value;
      }

      /**
       * @brief Tells whether `left` is at or below `right`.
       * @param left The first address.
       * @param right The second address.
       * @return `true` if `left <= right`.
       */
      [[nodiscard]] friend constexpr bool operator<=(
        Address left,
        Address right
      ) {
        return left.Value <= right.Value;
      }

      /**
       * @brief Tells whether `left` is above `right`.
       * @param left The first address.
       * @param right The second address.
       * @return `true` if `left > right`.
       */
      [[nodiscard]] friend constexpr bool operator>(
        Address left,
        Address right
      ) {
        return left.Value > right.Value;
      }

      /**
       * @brief Tells whether `left` is at or above `right`.
       * @param left The first address.
       * @param right The second address.
       * @return `true` if `left >= right`.
       */
      [[nodiscard]] friend constexpr bool operator>=(
        Address left,
        Address right
      ) {
        return left.Value >= right.Value;
      }

    private:
      /**
       * @brief The address.
       */
      UIntPtr Value = 0;
  };

  /**
   * @brief An address in the physical address space.
   */
  using PhysicalAddress = Address<PhysicalAddressSpace>;

  /**
   * @brief An address in the virtual address space.
   */
  using VirtualAddress = Address<VirtualAddressSpace>;

  /**
   * @brief A physical page frame: a physical address divided by @ref PageSize.
   * @details Frame numbers stay representable where the frame's end address
   *          would not (the frame limit of a 32-bit machine is 4 GiB).
   */
  class PageFrameNumber {
    public:
      /**
       * @brief Creates frame 0.
       */
      constexpr PageFrameNumber() = default;

      /**
       * @brief Creates a frame from its number.
       * @param value The frame number.
       */
      constexpr explicit PageFrameNumber(UIntPtr value) : Value(value) {}

      /**
       * @brief Returns the frame that contains `address`.
       * @param address The physical address.
       * @return The frame containing `address`.
       */
      [[nodiscard]] static constexpr PageFrameNumber Containing(
        PhysicalAddress address
      ) {
        return PageFrameNumber(address.GetValue() >> PageShift);
      }

      /**
       * @brief Returns the frame's start address.
       * @details Not representable for frames at or above 4 GiB on 32-bit
       *          machines.
       * @return The physical address of the frame's first byte.
       */
      [[nodiscard]] constexpr PhysicalAddress ToAddress() const {
        return PhysicalAddress(Value << PageShift);
      }

      /**
       * @brief Returns the frame number.
       * @return The frame number.
       */
      [[nodiscard]] constexpr UIntPtr GetValue() const {
        return Value;
      }

      /**
       * @brief Tells whether the frame number is a multiple of `frameCount`.
       * @param frameCount The alignment in frames; must be a power of two.
       * @return `true` if the frame is aligned.
       */
      [[nodiscard]] constexpr bool IsAligned(Size frameCount) const {
        return (Value & (frameCount - 1)) == 0;
      }

      /**
       * @brief Advances the frame number.
       * @param frameCount The number of frames to add.
       * @return This frame.
       */
      constexpr PageFrameNumber& operator+=(Size frameCount) {
        Value += frameCount;

        return *this;
      }

      /**
       * @brief Adds a frame count to a frame.
       * @param frame The frame.
       * @param frameCount The number of frames to add.
       * @return The frame `frameCount` frames above `frame`.
       */
      [[nodiscard]] friend constexpr PageFrameNumber operator+(
        PageFrameNumber frame,
        Size frameCount
      ) {
        return frame += frameCount;
      }

      /**
       * @brief Subtracts a frame count from a frame.
       * @param frame The frame.
       * @param frameCount The number of frames to subtract.
       * @return The frame `frameCount` frames below `frame`.
       */
      [[nodiscard]] friend constexpr PageFrameNumber operator-(
        PageFrameNumber frame,
        Size frameCount
      ) {
        return PageFrameNumber(frame.Value - frameCount);
      }

      /**
       * @brief Returns the number of frames from `right` up to `left`.
       * @param left The higher frame.
       * @param right The lower frame.
       * @return `left` minus `right`, in frames.
       */
      [[nodiscard]] friend constexpr Size operator-(
        PageFrameNumber left,
        PageFrameNumber right
      ) {
        return left.Value - right.Value;
      }

      /**
       * @brief Tells whether two frames are equal.
       * @return `true` if both frame numbers are the same.
       */
      [[nodiscard]] friend constexpr bool operator==(
        PageFrameNumber,
        PageFrameNumber
      ) = default;

      /**
       * @brief Tells whether `left` is below `right`.
       * @param left The first frame.
       * @param right The second frame.
       * @return `true` if `left < right`.
       */
      [[nodiscard]] friend constexpr bool operator<(
        PageFrameNumber left,
        PageFrameNumber right
      ) {
        return left.Value < right.Value;
      }

      /**
       * @brief Tells whether `left` is at or below `right`.
       * @param left The first frame.
       * @param right The second frame.
       * @return `true` if `left <= right`.
       */
      [[nodiscard]] friend constexpr bool operator<=(
        PageFrameNumber left,
        PageFrameNumber right
      ) {
        return left.Value <= right.Value;
      }

      /**
       * @brief Tells whether `left` is above `right`.
       * @param left The first frame.
       * @param right The second frame.
       * @return `true` if `left > right`.
       */
      [[nodiscard]] friend constexpr bool operator>(
        PageFrameNumber left,
        PageFrameNumber right
      ) {
        return left.Value > right.Value;
      }

      /**
       * @brief Tells whether `left` is at or above `right`.
       * @param left The first frame.
       * @param right The second frame.
       * @return `true` if `left >= right`.
       */
      [[nodiscard]] friend constexpr bool operator>=(
        PageFrameNumber left,
        PageFrameNumber right
      ) {
        return left.Value >= right.Value;
      }

    private:
      /**
       * @brief The frame number.
       */
      UIntPtr Value = 0;
  };
}
