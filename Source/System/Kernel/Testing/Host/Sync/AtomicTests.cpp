/**
 * @file System/Kernel/Testing/Host/Sync/AtomicTests.cpp
 * @brief Implements tests for the atomic operations.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Base/Types.hpp>
#include <Sync/Atomic.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

TEST(AtomicLoadAndStoreKeepTheWholeValue) {
  alignas(8) UInt64 number = 0;
  bool flag = false;
  int* pointer = nullptr;
  int target = 0;

  AtomicStore(number, 0x0123'4567'89AB'CDEF, MemoryOrder::Release);
  AtomicStore(flag, true, MemoryOrder::Relaxed);
  AtomicStore(pointer, &target, MemoryOrder::Release);

  Expect(AtomicLoad(number, MemoryOrder::Acquire) == 0x0123'4567'89AB'CDEF);
  Expect(AtomicLoad(flag, MemoryOrder::Relaxed));
  Expect(AtomicLoad(pointer, MemoryOrder::Acquire) == &target);
}

TEST(AtomicUpdatesReturnTheValueBefore) {
  UInt32 value = 0b1100;

  Expect(AtomicExchange(value, 0b0101, MemoryOrder::Acquire) == 0b1100);
  Expect(AtomicAdd(value, 1, MemoryOrder::Relaxed) == 0b0101);
  Expect(AtomicOr(value, 0b1001, MemoryOrder::Relaxed) == 0b0110);
  Expect(AtomicAnd(value, 0b0011, MemoryOrder::Relaxed) == 0b1111);
  Expect(value == 0b0011);
}
