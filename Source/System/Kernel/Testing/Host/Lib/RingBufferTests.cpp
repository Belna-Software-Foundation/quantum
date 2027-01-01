/**
 * @file System/Kernel/Testing/Host/Lib/RingBufferTests.cpp
 * @brief Implements tests for the @ref Kernel::RingBuffer.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <RingBuffer.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

TEST(RingBufferReturnsValuesInTheOrderTheyCame) {
  RingBuffer<int, 4> buffer;

  Expect(buffer.IsEmpty());

  // More rounds than there is room, so that the values wrap around.
  for (int round = 0; round < 10; ++round) {
    Expect(buffer.Add(round));
    Expect(buffer.Add(round + 100));
    Expect(buffer.GetCount() == 2);
    Expect(buffer.Take() == round);
    Expect(buffer.Take() == round + 100);
    Expect(buffer.IsEmpty());
  }
}

TEST(RingBufferTakesNoMoreThanItsCapacity) {
  RingBuffer<int, 3> buffer;

  Expect(buffer.Add(1));
  Expect(buffer.Add(2));
  Expect(!buffer.IsFull());
  Expect(buffer.Add(3));
  Expect(buffer.IsFull());
  Expect(!buffer.Add(4));
  Expect(buffer.Take() == 1);
  Expect(buffer.Add(5));
  Expect(buffer.Take() == 2);
  Expect(buffer.Take() == 3);
  Expect(buffer.Take() == 5);
  Expect(buffer.IsEmpty());
}
