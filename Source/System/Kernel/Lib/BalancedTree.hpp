/**
 * @file System/Kernel/Lib/BalancedTree.hpp
 * @brief Implements @ref Kernel::BalancedTree, a sorted tree whose links are
 *        members of the objects in it.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A sorted collection of objects that hold their own links, in which
   *        finding, adding and removing one stays fast however many there are.
   * @details
   *   Each object has up to two children: everything below the left one comes
   *   before the object, and everything below the right one after it. A search
   *   starts at @ref GetRoot and goes left or right at each object. The tree
   *   keeps the heights of both sides within 1 of each other (an AVL tree), so
   *   that a search among a million objects takes at most 28 steps.
   *
   *   An object can also keep a summary of everything below it, such as the
   *   largest of some value, to guide searches for something other than the
   *   order. The tree calls the object's `Update()` whenever something below
   *   it changed, children before their parents.
   *
   *   The tree allocates nothing. It does not own its objects and takes no
   *   lock; its user does both.
   * @tparam NodeType
   *   The type of the objects. It needs these public members, of which the
   *   tree sets the variables:
   *   - `Left`, `Right` and `Parent` of type `NodeType*`, and `Height` of type
   *     `UInt32`.
   *   - `bool IsBefore(const NodeType& other) const`, which gives the order.
   *   - `void Update()`, which computes the summary from the object itself and
   *     the summaries of `Left` and `Right`, either of which may be `nullptr`.
   */
  template<typename NodeType>
  class BalancedTree {
    public:
      /**
       * @brief Returns the object at the top, where searches start.
       * @return The object, or `nullptr` if the tree is empty.
       */
      [[nodiscard]] constexpr NodeType* GetRoot() const {
        return Root;
      }

      /**
       * @brief Returns the number of objects in the tree.
       * @return The number of objects.
       */
      [[nodiscard]] constexpr Size GetCount() const {
        return Count;
      }

      /**
       * @brief Tells whether the tree has no objects.
       * @return `true` if the tree is empty.
       */
      [[nodiscard]] constexpr bool IsEmpty() const {
        return Root == nullptr;
      }

      /**
       * @brief Returns the first object in order.
       * @return The object, or `nullptr` if the tree is empty.
       */
      [[nodiscard]] constexpr NodeType* GetFirst() const {
        return Root == nullptr ? nullptr : &GetLeftmost(*Root);
      }

      /**
       * @brief Returns the object that comes after another in order.
       * @param node The object, which must be in a tree.
       * @return The next object, or `nullptr` if `node` is the last one.
       */
      [[nodiscard]] static constexpr NodeType* GetNext(const NodeType& node) {
        if (node.Right != nullptr) {
          return &GetLeftmost(*node.Right);
        } else {
          // The next one is the first object above that has this one on its
          // left side.
          const NodeType* child = &node;
          NodeType* parent = node.Parent;

          while (parent != nullptr && parent->Right == child) {
            child = parent;
            parent = parent->Parent;
          }

          return parent;
        }
      }

      /**
       * @brief Puts an object in the tree, at its place in the order.
       * @param node The object, which must not be in any tree. Its links are
       *             overwritten.
       */
      constexpr void Add(NodeType& node) {
        NodeType* parent = nullptr;
        NodeType** link = &Root;

        while (*link != nullptr) {
          parent = *link;
          link = node.IsBefore(*parent) ? &parent->Left : &parent->Right;
        }

        node.Left = nullptr;
        node.Right = nullptr;
        node.Parent = parent;

        *link = &node;
        ++Count;

        Rebalance(&node);
      }

      /**
       * @brief Takes an object out of the tree.
       * @param node The object, which must be in this tree. Its links are
       *             `nullptr` afterwards.
       */
      constexpr void Remove(NodeType& node) {
        // The lowest object that loses something below it.
        NodeType* changed = node.Parent;

        if (node.Left == nullptr) {
          Replace(node, node.Right);
        } else if (node.Right == nullptr) {
          Replace(node, node.Left);
        } else {
          // The next object in order has no left child, so it can leave its
          // place and take this one.
          NodeType& next = GetLeftmost(*node.Right);

          if (next.Parent == &node) {
            changed = &next;
          } else {
            changed = next.Parent;

            Replace(next, next.Right);

            next.Right = node.Right;
            next.Right->Parent = &next;
          }

          next.Left = node.Left;
          next.Left->Parent = &next;

          Replace(node, &next);
        }

        node.Left = nullptr;
        node.Right = nullptr;
        node.Parent = nullptr;
        --Count;

        Rebalance(changed);
      }

      /**
       * @brief Checks the links, the order, the heights and the count.
       * @details Goes through every object. Does not check the summaries.
       * @return `true` if everything is right.
       */
      [[nodiscard]] constexpr bool IsValid() const {
        const NodeType* node = GetFirst();
        Size found = 0;

        if (Root != nullptr && Root->Parent != nullptr) {
          return false;
        }

        while (node != nullptr && found < Count) {
          const NodeType* next = GetNext(*node);
          UInt32 left = GetHeight(node->Left);
          UInt32 right = GetHeight(node->Right);

          if (
            (node->Left != nullptr && node->Left->Parent != node) ||
            (node->Right != nullptr && node->Right->Parent != node) ||
            (next != nullptr && next->IsBefore(*node)) ||
            left > right + 1 ||
            right > left + 1 ||
            node->Height != (left > right ? left : right) + 1
          ) {
            return false;
          }

          node = next;
          ++found;
        }

        return node == nullptr && found == Count;
      }

    private:
      /**
       * @brief The object at the top, or `nullptr` if the tree is empty.
       */
      NodeType* Root = nullptr;

      /**
       * @brief The number of objects in the tree.
       */
      Size Count = 0;

      /**
       * @brief Returns the first object in order of a part of the tree.
       * @param top The object at the top of the part.
       * @return The object, which has no left child.
       */
      [[nodiscard]] static constexpr NodeType& GetLeftmost(NodeType& top) {
        NodeType* node = &top;

        while (node->Left != nullptr) {
          node = node->Left;
        }

        return *node;
      }

      /**
       * @brief Returns the height of a part of the tree.
       * @param top The object at the top of the part, or `nullptr`.
       * @return The most objects on a way down from `top`, itself included.
       */
      [[nodiscard]] static constexpr UInt32 GetHeight(const NodeType* top) {
        return top == nullptr ? 0 : top->Height;
      }

      /**
       * @brief Computes an object's height and summary from its children.
       * @param node The object.
       */
      static constexpr void Refresh(NodeType& node) {
        UInt32 left = GetHeight(node.Left);
        UInt32 right = GetHeight(node.Right);

        node.Height = (left > right ? left : right) + 1;

        node.Update();
      }

      /**
       * @brief Puts another object, with everything below it, in the place of
       *        one.
       * @param node The object to replace. Its own links stay as they are.
       * @param other The object to put there, or `nullptr` to leave the place
       *              empty.
       */
      constexpr void Replace(NodeType& node, NodeType* other) {
        if (node.Parent == nullptr) {
          Root = other;
        } else if (node.Parent->Left == &node) {
          node.Parent->Left = other;
        } else {
          node.Parent->Right = other;
        }

        if (other != nullptr) {
          other->Parent = node.Parent;
        }
      }

      /**
       * @brief Moves an object down to the left, and its right child up into
       *        its place. The order stays the same.
       * @param node The object, which must have a right child.
       * @return The child, now above `node`.
       */
      constexpr NodeType& RotateLeft(NodeType& node) {
        NodeType& child = *node.Right;

        Replace(node, &child);

        node.Right = child.Left;

        if (node.Right != nullptr) {
          node.Right->Parent = &node;
        }

        child.Left = &node;
        node.Parent = &child;

        Refresh(node);
        Refresh(child);

        return child;
      }

      /**
       * @brief Moves an object down to the right, and its left child up into
       *        its place. The order stays the same.
       * @param node The object, which must have a left child.
       * @return The child, now above `node`.
       */
      constexpr NodeType& RotateRight(NodeType& node) {
        NodeType& child = *node.Left;

        Replace(node, &child);

        node.Left = child.Right;

        if (node.Left != nullptr) {
          node.Left->Parent = &node;
        }

        child.Right = &node;
        node.Parent = &child;

        Refresh(node);
        Refresh(child);

        return child;
      }

      /**
       * @brief Restores the balance, the heights and the summaries after a
       *        change.
       * @param changed The lowest object with a change below it, or `nullptr`
       *                if there is none. Everything above it is refreshed too.
       */
      constexpr void Rebalance(NodeType* changed) {
        for (NodeType* node = changed; node != nullptr; node = node->Parent) {
          UInt32 left = GetHeight(node->Left);
          UInt32 right = GetHeight(node->Right);

          if (left > right + 1) {
            // Moving the left child up helps only if its outer side is the
            // higher one.
            if (
              GetHeight(node->Left->Left) < GetHeight(node->Left->Right)
            ) {
              RotateLeft(*node->Left);
            }

            node = &RotateRight(*node);
          } else if (right > left + 1) {
            if (
              GetHeight(node->Right->Right) < GetHeight(node->Right->Left)
            ) {
              RotateRight(*node->Right);
            }

            node = &RotateLeft(*node);
          } else {
            Refresh(*node);
          }
        }
      }
  };
}
