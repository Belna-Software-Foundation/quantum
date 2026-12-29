/**
 * @file System/Kernel/Structures/LinkedStack.hpp
 * @brief Implements @ref Kernel::LinkedStack, a stack whose links are members
 *        of the objects on it.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>

namespace Kernel {
  /**
   * @brief A stack of objects that hold their own link: the object added last
   *        is the first one taken.
   * @details
   *   The stack allocates nothing. Each object on it has a `Next` member, which
   *   the stack uses for as long as the object is on it, so an object can be
   *   on only one stack at a time. Where objects have to leave from the middle,
   *   use a @ref LinkedList instead.
   *
   *   The stack does not own its objects and takes no lock; its user does both.
   * @tparam NodeType
   *   The type of the objects. It needs a public member `Next` of type
   *   `NodeType*`.
   */
  template<typename NodeType>
  class LinkedStack {
    public:
      /**
       * @brief Returns the object on top of the stack without taking it.
       * @details The rest follow through each object's `Next` member, which is
       *          `nullptr` in the bottom one.
       * @return The top object, or `nullptr` if the stack is empty.
       */
      [[nodiscard]] constexpr NodeType* GetFirst() const {
        return First;
      }

      /**
       * @brief Returns the number of objects on the stack.
       * @return The number of objects.
       */
      [[nodiscard]] constexpr Size GetCount() const {
        return Count;
      }

      /**
       * @brief Tells whether the stack has no objects.
       * @return `true` if the stack is empty.
       */
      [[nodiscard]] constexpr bool IsEmpty() const {
        return First == nullptr;
      }

      /**
       * @brief Puts an object on top of the stack.
       * @param node The object, which must not be on any stack. Its link is
       *             overwritten.
       */
      constexpr void Push(NodeType& node) {
        node.Next = First;
        First = &node;
        ++Count;
      }

      /**
       * @brief Takes the top object off the stack.
       * @return The object, with its link set to `nullptr`, or `nullptr` if
       *         the stack is empty.
       */
      [[nodiscard]] constexpr NodeType* Pop() {
        NodeType* node = First;

        if (node != nullptr) {
          First = node->Next;
          node->Next = nullptr;
          --Count;
        }

        return node;
      }

      /**
       * @brief Takes every object off the stack at once.
       * @return The object that was on top, still linked to the rest through
       *         `Next`, or `nullptr` if the stack was empty.
       */
      [[nodiscard]] constexpr NodeType* TakeAll() {
        NodeType* first = First;

        First = nullptr;
        Count = 0;

        return first;
      }

    private:
      /**
       * @brief The top object, or `nullptr` if the stack is empty.
       */
      NodeType* First = nullptr;

      /**
       * @brief The number of objects on the stack.
       */
      Size Count = 0;
  };
}
