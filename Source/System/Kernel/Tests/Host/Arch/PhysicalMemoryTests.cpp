/**
 * @file System/Kernel/Tests/Host/Arch/PhysicalMemoryTests.cpp
 * @brief Tests for the host fake of physical memory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Tests/Framework/Test.hpp>
#include <Tests/Host/Fakes/FakePhysicalMemory.hpp>

using namespace Kernel;

TEST(PhysicalMemoryRoundTrips) {
  PhysicalAddress physical(0x12'3000);
  VirtualAddress virtualAddress = Arch::PhysicalMemory::ToVirtual(physical);

  Expect(Arch::PhysicalMemory::ToPhysical(virtualAddress) == physical);
}

TEST(PhysicalMemoryIsReadableAndWritable) {
  auto* bytes = Arch::PhysicalMemory::ToVirtual(PhysicalAddress(0x40'0000))
                  .ToPointer<UInt8>();

  bytes[0] = 0xA5;
  bytes[4095] = 0x5A;

  Expect(bytes[0] == 0xA5);
  Expect(bytes[4095] == 0x5A);
}

TEST(PhysicalMemoryResetZeroFills) {
  auto* word = Arch::PhysicalMemory::ToVirtual(PhysicalAddress(0x1000))
                 .ToPointer<UInt32>();

  *word = 0xDEAD'BEEF;
  Testing::ResetFakePhysicalMemory();

  Expect(*word == 0);
}

TEST(PhysicalMemoryRejectsAddressesOutsideTheArena) {
  PhysicalAddress pastEnd(Testing::FakePhysicalMemorySize);
  UInt32 local = 0;

  ExpectPanic(static_cast<void>(Arch::PhysicalMemory::ToVirtual(pastEnd)));
  ExpectPanic(
    static_cast<void>(
      Arch::PhysicalMemory::ToPhysical(VirtualAddress::FromPointer(&local))
    )
  );
}
