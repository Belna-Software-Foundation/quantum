/**
 * @file System/Kernel/Testing/Host/Memory/TypesTests.cpp
 * @brief Implements tests for the kernel's strongly typed addresses and page
 *        frame numbers.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/Types.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief Satisfied if a `From` converts implicitly to a `To`.
   * @tparam From The source type.
   * @tparam To The destination type.
   */
  template<typename From, typename To>
  concept ImplicitlyConvertible =
    requires(void (*accept)(To), From from) { accept(from); };

  // Mixing address kinds must not compile.
  static_assert(!ImplicitlyConvertible<PhysicalAddress, VirtualAddress>);
  static_assert(!ImplicitlyConvertible<VirtualAddress, PhysicalAddress>);
  static_assert(!ImplicitlyConvertible<PageFrameNumber, PhysicalAddress>);
  static_assert(!ImplicitlyConvertible<PhysicalAddress, PageFrameNumber>);
  static_assert(!ImplicitlyConvertible<UIntPtr, PhysicalAddress>);
  static_assert(!ImplicitlyConvertible<UIntPtr, PageFrameNumber>);

  /**
   * @brief Satisfied if a `Left` and a `Right` can be compared with `==`.
   * @tparam Left The type of the left operand.
   * @tparam Right The type of the right operand.
   */
  template<typename Left, typename Right>
  concept EqualityComparable =
    requires(Left left, Right right) { left == right; };

  /**
   * @brief Satisfied if a `Right` can be subtracted from a `Left`.
   * @tparam Left The type of the left operand.
   * @tparam Right The type of the right operand.
   */
  template<typename Left, typename Right>
  concept Subtractable = requires(Left left, Right right) { left - right; };

  /**
   * @brief Satisfied if a `Left` and a `Right` can be compared with `<`.
   * @tparam Left The type of the left operand.
   * @tparam Right The type of the right operand.
   */
  template<typename Left, typename Right>
  concept Ordered = requires(Left left, Right right) { left < right; };

  /**
   * @brief Satisfied if an address of the given type can be turned into a
   *        pointer with @ref Kernel::Address::ToPointer.
   * @tparam AddressType The address type to check.
   */
  template<typename AddressType>
  concept Dereferenceable =
    requires(AddressType address) { address.template ToPointer<int>(); };

  static_assert(!EqualityComparable<PhysicalAddress, VirtualAddress>);
  static_assert(!Subtractable<PhysicalAddress, VirtualAddress>);
  static_assert(!Ordered<PhysicalAddress, PageFrameNumber>);
  static_assert(EqualityComparable<PhysicalAddress, PhysicalAddress>);

  // Only virtual addresses can be dereferenced.
  static_assert(!Dereferenceable<PhysicalAddress>);
  static_assert(Dereferenceable<VirtualAddress>);
}

TEST(PageFrameNumberConvertsToAndFromAddresses) {
  PageFrameNumber frame = PageFrameNumber::Containing(PhysicalAddress(0x5432));

  Expect(frame == PageFrameNumber(5));
  Expect(frame.ToAddress() == PhysicalAddress(0x5000));
}

TEST(PageFrameNumberArithmetic) {
  PageFrameNumber frame(8);

  Expect(frame + 4 == PageFrameNumber(12));
  Expect(frame - 3 == PageFrameNumber(5));
  Expect(PageFrameNumber(12) - frame == 4);
  Expect(frame.IsAligned(8));
  Expect(!frame.IsAligned(16));
}

TEST(AddressAlignment) {
  PhysicalAddress address(0x1234);

  Expect(address.AlignDown(PageSize) == PhysicalAddress(0x1000));
  Expect(address.AlignUp(PageSize) == PhysicalAddress(0x2000));
  Expect(!address.IsAligned(PageSize));
}

TEST(PageCountRoundsUpWithoutOverflowing) {
  Expect(GetPageCount(0) == 0);
  Expect(GetPageCount(1) == 1);
  Expect(GetPageCount(PageSize) == 1);
  Expect(GetPageCount(PageSize + 1) == 2);
  Expect(GetPageCount(~Size(0)) == (~Size(0) >> PageShift) + 1);
}
