/**
 * @file System/Kernel/Testing/Host/Lib/LinkedListTests.cpp
 * @brief Implements tests for @ref Kernel::LinkedList.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <LinkedList.hpp>
#include <Testing/Framework/Test.hpp>
#include <Types.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief An object that can be on a @ref Kernel::LinkedList.
   */
  struct ListNode {
      /**
       * @brief The next node on the list.
       */
      ListNode* Next = nullptr;

      /**
       * @brief The previous node on the list.
       */
      ListNode* Previous = nullptr;
  };

  // A list in a global object must need no constructor call.
  constinit LinkedList<ListNode> ConstantInitializedList;
}

TEST(LinkedListStartsEmpty) {
  Expect(ConstantInitializedList.IsEmpty());
  Expect(ConstantInitializedList.GetCount() == 0);
  Expect(ConstantInitializedList.GetFirst() == nullptr);
}

TEST(LinkedListAddsAtTheFront) {
  LinkedList<ListNode> list;
  ListNode first;
  ListNode second;

  list.AddFirst(first);
  list.AddFirst(second);

  Expect(!list.IsEmpty());
  Expect(list.GetCount() == 2);
  Expect(list.GetFirst() == &second);
  Expect(second.Previous == nullptr);
  Expect(second.Next == &first);
  Expect(first.Previous == &second);
  Expect(first.Next == nullptr);
}

TEST(LinkedListAddsAtTheEnd) {
  LinkedList<ListNode> list;
  ListNode nodes[3];

  list.AddLast(nodes[1]);
  list.AddLast(nodes[2]);
  list.AddFirst(nodes[0]);

  Expect(list.GetCount() == 3);
  Expect(list.GetFirst() == &nodes[0]);
  Expect(nodes[0].Next == &nodes[1]);
  Expect(nodes[1].Next == &nodes[2]);
  Expect(nodes[2].Next == nullptr);
  Expect(nodes[2].Previous == &nodes[1]);
  Expect(nodes[1].Previous == &nodes[0]);
}

TEST(LinkedListAddsBeforeANode) {
  LinkedList<ListNode> list;
  ListNode nodes[4];

  list.AddLast(nodes[1]);
  list.AddLast(nodes[3]);
  list.AddBefore(nodes[2], nodes[3]);
  list.AddBefore(nodes[0], nodes[1]);

  Expect(list.GetCount() == 4);
  Expect(list.GetFirst() == &nodes[0]);
  Expect(nodes[0].Previous == nullptr);
  Expect(nodes[3].Next == nullptr);

  for (int index = 0; index < 3; ++index) {
    Expect(nodes[index].Next == &nodes[index + 1]);
    Expect(nodes[index + 1].Previous == &nodes[index]);
  }
}

TEST(LinkedListKeepsItsEndWhenTheLastNodeIsRemoved) {
  LinkedList<ListNode> list;
  ListNode nodes[3];

  // Adding at the front of an empty list sets the end as well.
  list.AddFirst(nodes[0]);
  list.AddLast(nodes[1]);
  list.Remove(nodes[1]);
  list.AddLast(nodes[2]);

  Expect(nodes[0].Next == &nodes[2]);
  Expect(nodes[2].Previous == &nodes[0]);

  list.Remove(nodes[0]);
  list.Remove(nodes[2]);

  Expect(list.IsEmpty());

  list.AddLast(nodes[1]);

  Expect(list.GetFirst() == &nodes[1]);
  Expect(nodes[1].Previous == nullptr);
}

TEST(LinkedListRemovesFromAnywhere) {
  LinkedList<ListNode> list;
  ListNode nodes[4];

  for (ListNode& node : nodes) {
    list.AddFirst(node);
  }

  // The list is now 3, 2, 1, 0. Take one from the middle.
  list.Remove(nodes[2]);

  Expect(list.GetCount() == 3);
  Expect(nodes[3].Next == &nodes[1]);
  Expect(nodes[1].Previous == &nodes[3]);
  Expect(nodes[2].Next == nullptr);
  Expect(nodes[2].Previous == nullptr);

  // Then the first and the last.
  list.Remove(nodes[3]);
  list.Remove(nodes[0]);

  Expect(list.GetCount() == 1);
  Expect(list.GetFirst() == &nodes[1]);
  Expect(nodes[1].Next == nullptr);
  Expect(nodes[1].Previous == nullptr);

  list.Remove(nodes[1]);

  Expect(list.IsEmpty());
  Expect(list.GetCount() == 0);
}

TEST(LinkedListTakesBackARemovedNode) {
  LinkedList<ListNode> list;
  ListNode kept;
  ListNode moved;

  list.AddFirst(kept);
  list.AddFirst(moved);
  list.Remove(moved);
  list.AddFirst(moved);

  Expect(list.GetCount() == 2);
  Expect(list.GetFirst() == &moved);
  Expect(moved.Next == &kept);
  Expect(kept.Previous == &moved);
}
