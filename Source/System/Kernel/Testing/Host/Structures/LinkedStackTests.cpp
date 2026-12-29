/**
 * @file System/Kernel/Testing/Host/Structures/LinkedStackTests.cpp
 * @brief Implements tests for @ref Kernel::LinkedStack.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Base/Types.hpp>
#include <Structures/LinkedStack.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief An object that can be on a @ref Kernel::LinkedStack.
   */
  struct StackNode {
      /**
       * @brief The node below this one on the stack.
       */
      StackNode* Next = nullptr;
  };

  // A stack in a global object must need no constructor call.
  constinit LinkedStack<StackNode> ConstantInitializedStack;
}

TEST(LinkedStackStartsEmpty) {
  Expect(ConstantInitializedStack.IsEmpty());
  Expect(ConstantInitializedStack.GetCount() == 0);
  Expect(ConstantInitializedStack.GetFirst() == nullptr);
  Expect(ConstantInitializedStack.Pop() == nullptr);
  Expect(ConstantInitializedStack.TakeAll() == nullptr);
}

TEST(LinkedStackPopsTheNodePushedLast) {
  LinkedStack<StackNode> stack;
  StackNode nodes[3];

  for (StackNode& node : nodes) {
    stack.Push(node);
  }

  Expect(stack.GetCount() == 3);
  Expect(stack.GetFirst() == &nodes[2]);
  Expect(nodes[2].Next == &nodes[1]);
  Expect(nodes[0].Next == nullptr);

  StackNode* top = stack.Pop();

  Expect(top == &nodes[2]);
  Expect(top->Next == nullptr);
  Expect(stack.GetCount() == 2);
  Expect(stack.Pop() == &nodes[1]);
  Expect(stack.Pop() == &nodes[0]);
  Expect(stack.Pop() == nullptr);
  Expect(stack.IsEmpty());
  Expect(stack.GetCount() == 0);
}

TEST(LinkedStackTakeAllLeavesTheNodesLinked) {
  LinkedStack<StackNode> stack;
  StackNode nodes[3];

  for (StackNode& node : nodes) {
    stack.Push(node);
  }

  StackNode* taken = stack.TakeAll();

  Expect(stack.IsEmpty());
  Expect(stack.GetCount() == 0);
  Expect(taken == &nodes[2]);
  Expect(taken->Next == &nodes[1]);
  Expect(taken->Next->Next == &nodes[0]);
  Expect(taken->Next->Next->Next == nullptr);

  // The stack is usable again afterwards.
  stack.Push(nodes[1]);

  Expect(stack.GetCount() == 1);
  Expect(stack.GetFirst() == &nodes[1]);
  Expect(nodes[1].Next == nullptr);
}
