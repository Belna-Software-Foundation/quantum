/**
 * @file System/Kernel/Testing/Host/Core/BitmapTests.cpp
 * @brief Implements tests for @ref Bitmap.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Bitmap.hpp>
#include <Testing/Framework/Test.hpp>
#include <Types.hpp>

static_assert(Bitmap::GetWordCount(0) == 0);
static_assert(Bitmap::GetWordCount(1) == 1);
static_assert(Bitmap::GetWordCount(32) == 1);
static_assert(Bitmap::GetWordCount(33) == 2);

TEST(BitmapSetsAndClearsSingleBits) {
  UInt32 words[2] = {};
  Bitmap bitmap(words);

  bitmap.Set(0);
  bitmap.Set(31);
  bitmap.Set(32);
  bitmap.Set(45);

  Expect(words[0] == 0x8000'0001);
  Expect(words[1] == ((UInt32(1) << 13) | 1));
  Expect(bitmap.IsSet(0));
  Expect(bitmap.IsSet(31));
  Expect(bitmap.IsSet(32));
  Expect(bitmap.IsSet(45));
  Expect(!bitmap.IsSet(1));
  Expect(!bitmap.IsSet(33));

  bitmap.Clear(31);
  bitmap.Clear(32);

  Expect(words[0] == 1);
  Expect(words[1] == UInt32(1) << 13);
  Expect(!bitmap.IsSet(31));
  Expect(!bitmap.IsSet(32));
}

TEST(BitmapClearAllClearsEveryWordThatHoldsABit) {
  UInt32 words[3] = {~UInt32(0), ~UInt32(0), ~UInt32(0)};
  Bitmap bitmap(words);

  bitmap.ClearAll(33);

  Expect(words[0] == 0);
  Expect(words[1] == 0);
  Expect(words[2] == ~UInt32(0));
}

TEST(BitmapAtomicChangesReportTheBitBefore) {
  UInt32 words[2] = {};
  Bitmap bitmap(words);

  Expect(!bitmap.SetAtomically(37));
  Expect(bitmap.SetAtomically(37));
  Expect(bitmap.IsSet(37));
  Expect(words[1] == UInt32(1) << 5);
  Expect(bitmap.ClearAtomically(37));
  Expect(!bitmap.ClearAtomically(37));
  Expect(words[0] == 0);
  Expect(words[1] == 0);
}

TEST(BitmapFindsTheLastBit) {
  constexpr Size BitCount = 70;

  UInt32 words[Bitmap::GetWordCount(BitCount)] = {};
  Bitmap bitmap(words);

  Expect(bitmap.FindLast(BitCount) == BitCount);

  // Every new bit is after those before it.
  for (Size index = 0; index < BitCount; ++index) {
    bitmap.Set(index);

    Expect(bitmap.FindLast(BitCount) == index);
  }

  for (Size index = BitCount - 1; index > 0; --index) {
    bitmap.Clear(index);

    Expect(bitmap.FindLast(BitCount) == index - 1);
  }

  // Bits before the last one make no difference.
  bitmap.ClearAll(BitCount);
  bitmap.Set(3);
  bitmap.Set(40);

  Expect(bitmap.FindLast(BitCount) == 40);
}

TEST(BitmapCopiesShareTheirWords) {
  UInt32 words[1] = {};
  Bitmap bitmap(words);
  Bitmap copy = bitmap;

  copy.Set(3);

  Expect(bitmap.IsSet(3));
}
