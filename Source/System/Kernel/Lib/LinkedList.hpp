/**
 * @file System/Kernel/Lib/LinkedList.hpp
 * @brief Implements @ref Kernel::LinkedList, a doubly linked list whose links
 *        are members of the objects on it.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A doubly linked list of objects that hold their own links.
   * @details
   *   The list allocates nothing. Each object on it has `Next` and `Previous`
   *   members, which the list uses for as long as the object is on it. An
   *   object can therefore be on only one list at a time, and it can be
   *   removed from anywhere in the list in constant time.
   *
   *   The list does not own its objects and takes no lock; its user does both.
   * @tparam NodeType
   *   The type of the objects. It needs public members `Next` and `Previous`
   *   of type `NodeType*`.
   */
  template<typename NodeType>
  class LinkedList {
    public:
      /**
       * @brief Returns the first object on the list.
       * @details The rest follow through each object's `Next` member, which is
       *          `nullptr` in the last one.
       * @return The first object, or `nullptr` if the list is empty.
       */
      [[nodiscard]] constexpr NodeType* GetFirst() const {
        return First;
      }

      /**
       * @brief Returns the number of objects on the list.
       * @return The number of objects.
       */
      [[nodiscard]] constexpr Size GetCount() const {
        return Count;
      }

      /**
       * @brief Tells whether the list has no objects.
       * @return `true` if the list is empty.
       */
      [[nodiscard]] constexpr bool IsEmpty() const {
        return First == nullptr;
      }

      /**
       * @brief Puts an object at the front of the list.
       * @param node The object, which must not be on any list. Its links are
       *             overwritten.
       */
      constexpr void AddFirst(NodeType& node) {
        node.Previous = nullptr;
        node.Next = First;

        if (First != nullptr) {
          First->Previous = &node;
        } else {
          Last = &node;
        }

        First = &node;
        ++Count;
      }

      /**
       * @brief Puts an object at the end of the list.
       * @param node The object, which must not be on any list. Its links are
       *             overwritten.
       */
      constexpr void AddLast(NodeType& node) {
        node.Previous = Last;
        node.Next = nullptr;

        if (Last != nullptr) {
          Last->Next = &node;
        } else {
          First = &node;
        }

        Last = &node;
        ++Count;
      }

      /**
       * @brief Puts an object right before another one.
       * @param node The object, which must not be on any list. Its links are
       *             overwritten.
       * @param next The object to put it before, which must be on this list.
       */
      constexpr void AddBefore(NodeType& node, NodeType& next) {
        if (next.Previous == nullptr) {
          AddFirst(node);
        } else {
          node.Previous = next.Previous;
          node.Next = &next;
          next.Previous->Next = &node;
          next.Previous = &node;
          ++Count;
        }
      }

      /**
       * @brief Takes an object off the list.
       * @param node The object, which must be on this list. Its links are
       *             `nullptr` afterwards.
       */
      constexpr void Remove(NodeType& node) {
        if (node.Previous != nullptr) {
          node.Previous->Next = node.Next;
        } else {
          First = node.Next;
        }

        if (node.Next != nullptr) {
          node.Next->Previous = node.Previous;
        } else {
          Last = node.Previous;
        }

        node.Next = nullptr;
        node.Previous = nullptr;
        --Count;
      }

    private:
      /**
       * @brief The first object, or `nullptr` if the list is empty.
       */
      NodeType* First = nullptr;

      /**
       * @brief The last object, or `nullptr` if the list is empty.
       */
      NodeType* Last = nullptr;

      /**
       * @brief The number of objects on the list.
       */
      Size Count = 0;
  };
}
