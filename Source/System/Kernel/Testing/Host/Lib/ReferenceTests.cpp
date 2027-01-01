/**
 * @file System/Kernel/Testing/Host/Lib/ReferenceTests.cpp
 * @brief Implements tests for @ref Kernel::Reference.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Reference.hpp>
#include <Testing/Framework/Test.hpp>
#include <Utility.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief An object that only counts its references.
   */
  struct Counter {
      /**
       * @brief The number of references, 1 for the creator.
       */
      int Count = 1;

      /**
       * @brief Counts one more.
       */
      void AddReference() {
        ++Count;
      }

      /**
       * @brief Counts one less.
       */
      void ReleaseReference() {
        --Count;
      }
  };
}

TEST(ReferenceCountsCopiesAndMoves) {
  Counter counter;

  {
    Reference<Counter> first(counter);

    Expect(counter.Count == 2);
    Expect(first.Get() == &counter);
    Expect(first->Count == 2);

    Reference<Counter> second = first;

    Expect(counter.Count == 3);

    Reference<Counter> third = Move(first);

    Expect(counter.Count == 3);
    Expect(!first);
    Expect(third.Get() == &counter);
  }

  Expect(counter.Count == 1);
}

TEST(ReferenceAssignmentGivesTheOldOneBack) {
  Counter one;
  Counter two;
  Reference<Counter> first(one);
  Reference<Counter> second(two);

  first = second;

  Expect(one.Count == 1);
  Expect(two.Count == 3);

  Reference<Counter>& same = first;

  first = same;

  Expect(two.Count == 3);

  first = Reference<Counter>();

  Expect(two.Count == 2);
  Expect(!first);

  second = Move(first);

  Expect(two.Count == 1);
  Expect(!second);
}

TEST(ReferenceAdoptTakesTheFirstOne) {
  Counter counter;

  {
    Reference<Counter> reference = Reference<Counter>::Adopt(&counter);

    Expect(counter.Count == 1);
  }

  Expect(counter.Count == 0);
  Expect(!Reference<Counter>::Adopt(nullptr));
}
