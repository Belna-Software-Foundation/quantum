/**
 * @file System/Kernel/Testing/Host/Lib/BalancedTreeTests.cpp
 * @brief Implements tests for @ref Kernel::BalancedTree.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <algorithm>
#include <random>
#include <set>
#include <vector>

#include <BalancedTree.hpp>
#include <Testing/Framework/Test.hpp>
#include <Types.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief An object that can be in a @ref Kernel::BalancedTree, with the sum
   *        of the values below it as its summary.
   */
  struct TreeNode {
      /**
       * @brief The node below this one that comes before it.
       */
      TreeNode* Left = nullptr;

      /**
       * @brief The node below this one that comes after it.
       */
      TreeNode* Right = nullptr;

      /**
       * @brief The node above this one.
       */
      TreeNode* Parent = nullptr;

      /**
       * @brief The height of the tree from this node down.
       */
      UInt32 Height = 0;

      /**
       * @brief What the nodes are sorted by.
       */
      UInt32 Value = 0;

      /**
       * @brief The sum of this node's value and all values below it.
       */
      UInt64 Sum = 0;

      /**
       * @brief Tells whether this node comes before another.
       * @param other The other node.
       * @return `true` if its value is lower.
       */
      bool IsBefore(const TreeNode& other) const {
        return Value < other.Value;
      }

      /**
       * @brief Computes @ref Sum.
       */
      void Update() {
        Sum = UInt64(Value) +
          (Left == nullptr ? 0 : Left->Sum) +
          (Right == nullptr ? 0 : Right->Sum);
      }
  };

  // A tree in a global object must need no constructor call.
  constinit BalancedTree<TreeNode> ConstantInitializedTree;

  /**
   * @brief Creates nodes with the values 0, 1, 2 and so on.
   * @param count The number of nodes.
   * @return The nodes, in order.
   */
  std::vector<TreeNode> CreateNodes(Size count) {
    std::vector<TreeNode> nodes(count);

    for (Size index = 0; index < count; ++index) {
      nodes[index].Value = UInt32(index);
    }

    return nodes;
  }

  /**
   * @brief Lists the values in a tree in order.
   * @param tree The tree.
   * @return The values.
   */
  std::vector<UInt32> GetValues(const BalancedTree<TreeNode>& tree) {
    std::vector<UInt32> values;

    for (
      const TreeNode* node = tree.GetFirst();
      node != nullptr;
      node = tree.GetNext(*node)
    ) {
      values.push_back(node->Value);
    }

    return values;
  }

  /**
   * @brief Checks a tree, and that every node's summary is up to date.
   * @param tree The tree.
   */
  void Check(const BalancedTree<TreeNode>& tree) {
    Expect(tree.IsValid());

    for (
      const TreeNode* node = tree.GetFirst();
      node != nullptr;
      node = tree.GetNext(*node)
    ) {
      TreeNode expected = *node;

      expected.Update();

      Expect(node->Sum == expected.Sum);
    }
  }
}

TEST(BalancedTreeStartsEmpty) {
  Expect(ConstantInitializedTree.IsEmpty());
  Expect(ConstantInitializedTree.GetCount() == 0);
  Expect(ConstantInitializedTree.GetRoot() == nullptr);
  Expect(ConstantInitializedTree.GetFirst() == nullptr);
  Expect(ConstantInitializedTree.IsValid());
}

TEST(BalancedTreeSortsEveryOrderOfAddingAndRemoving) {
  constexpr Size NodeCount = 6;

  std::vector<Size> added = {0, 1, 2, 3, 4, 5};

  // All 720 orders of adding, each with all 720 orders of removing.
  do {
    std::vector<Size> removed = {0, 1, 2, 3, 4, 5};

    do {
      std::vector<TreeNode> nodes = CreateNodes(NodeCount);
      BalancedTree<TreeNode> tree;

      for (Size index : added) {
        tree.Add(nodes[index]);
      }

      bool isValid = tree.IsValid() && tree.GetRoot()->Sum == 15;
      UInt64 sum = 15;

      for (Size index : removed) {
        tree.Remove(nodes[index]);

        sum -= index;
        isValid = isValid &&
          tree.IsValid() &&
          (tree.IsEmpty() ? 0 : tree.GetRoot()->Sum) == sum;
      }

      Assert(isValid && tree.IsEmpty());
    } while (std::next_permutation(removed.begin(), removed.end()));
  } while (std::next_permutation(added.begin(), added.end()));
}

TEST(BalancedTreeStaysLowWhenAddedToInOrder) {
  constexpr Size NodeCount = 100'000;

  std::vector<TreeNode> nodes = CreateNodes(NodeCount);
  BalancedTree<TreeNode> tree;

  for (TreeNode& node : nodes) {
    tree.Add(node);
  }

  Expect(tree.GetCount() == NodeCount);
  Expect(tree.GetRoot()->Height == 17);

  Check(tree);

  // Taking out one side must not leave the other one high.
  for (Size index = 0; index < NodeCount - 100; ++index) {
    tree.Remove(nodes[index]);
  }

  Expect(tree.GetCount() == 100);
  Expect(tree.GetRoot()->Height <= 9);
  Expect(tree.GetFirst() == &nodes[NodeCount - 100]);

  Check(tree);
}

TEST(BalancedTreeClearsTheLinksOfRemovedNodes) {
  std::vector<TreeNode> nodes = CreateNodes(3);
  BalancedTree<TreeNode> tree;

  tree.Add(nodes[1]);
  tree.Add(nodes[0]);
  tree.Add(nodes[2]);
  tree.Remove(nodes[1]);

  Expect(nodes[1].Left == nullptr);
  Expect(nodes[1].Right == nullptr);
  Expect(nodes[1].Parent == nullptr);
  Expect(GetValues(tree) == std::vector<UInt32>({0, 2}));
}

TEST(BalancedTreeNoticesDamage) {
  std::vector<TreeNode> nodes = CreateNodes(7);
  BalancedTree<TreeNode> tree;

  for (TreeNode& node : nodes) {
    tree.Add(node);
  }

  TreeNode& root = *tree.GetRoot();

  root.Height = 7;

  Expect(!tree.IsValid());

  root.Height = 3;

  Expect(tree.IsValid());

  root.Left->Value = 100;

  Expect(!tree.IsValid());

  root.Left->Value = 1;
  root.Left = nullptr;

  Expect(!tree.IsValid());
}

TEST(BalancedTreeMatchesASetUnderRandomUse) {
  std::vector<TreeNode> nodes = CreateNodes(500);
  BalancedTree<TreeNode> tree;
  std::set<UInt32> model;
  std::mt19937 random(4321);

  for (int step = 0; step < 5000; ++step) {
    UInt32 value = random() % 500;

    if (model.erase(value) != 0) {
      tree.Remove(nodes[value]);
    } else {
      model.insert(value);
      tree.Add(nodes[value]);
    }

    Expect(tree.GetCount() == model.size());

    if (step % 20 == 0) {
      Expect(
        GetValues(tree) == std::vector<UInt32>(model.begin(), model.end())
      );

      Check(tree);
    }
  }
}
