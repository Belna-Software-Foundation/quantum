/**
 * @file System/Kernel/Lib/Reference.hpp
 * @brief Implements @ref Kernel::Reference, a pointer that keeps its object
 *        alive.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <TypeTraits.hpp>
#include <Utility.hpp>

namespace Kernel {
  /**
   * @brief A pointer to an object that counts its references, which keeps the
   *        object alive.
   * @details
   *   The object counts how many references there are to it, and is destroyed
   *   when the last one is gone. Copying a @ref Reference adds one, and
   *   destroying it gives one back, so nothing has to be done by hand.
   * @tparam ObjectType The type of the object. It needs public functions
   *                    `AddReference()` and `ReleaseReference()`.
   */
  template<typename ObjectType>
  class Reference {
    public:
      /**
       * @brief Creates a reference to nothing.
       */
      constexpr Reference() = default;

      /**
       * @brief Creates another reference to an object.
       * @param object The object, which something else keeps alive until this
       *               returns.
       */
      explicit Reference(ObjectType& object) : Object(&object) {
        object.AddReference();
      }

      /**
       * @brief Copies a reference.
       * @param other The reference to copy.
       */
      Reference(const Reference& other) : Object(other.Object) {
        if (Object != nullptr) {
          Object->AddReference();
        }
      }

      /**
       * @brief Takes over a reference.
       * @param other The reference, which refers to nothing afterwards.
       */
      constexpr Reference(Reference&& other) : Object(other.Object) {
        other.Object = nullptr;
      }

      /**
       * @brief Gives the reference back, if there is one.
       */
      ~Reference() {
        if (Object != nullptr) {
          Object->ReleaseReference();
        }
      }

      /**
       * @brief Gives the reference back and takes over or copies another.
       * @param other The other reference; copied or moved by the caller.
       * @return This reference.
       */
      Reference& operator=(Reference other) {
        ObjectType* object = Object;

        // `other` gives back the old one when it is destroyed.
        Object = other.Object;
        other.Object = object;

        return *this;
      }

      /**
       * @brief Takes over the reference that a new object starts with.
       * @param object The object, or `nullptr` if there was no memory for it.
       * @return The reference, to nothing if `object` is `nullptr`.
       */
      [[nodiscard]] static constexpr Reference Adopt(ObjectType* object) {
        Reference reference;

        reference.Object = object;

        return reference;
      }

      /**
       * @brief Returns the object.
       * @return The object, or `nullptr` if this refers to nothing.
       */
      [[nodiscard]] constexpr ObjectType* Get() const {
        return Object;
      }

      /**
       * @brief Accesses a member of the object, which there must be.
       * @return The object.
       */
      [[nodiscard]] constexpr ObjectType* operator->() const {
        return Object;
      }

      /**
       * @brief Tells whether there is an object.
       * @return `false` if this refers to nothing.
       */
      [[nodiscard]] constexpr explicit operator bool() const {
        return Object != nullptr;
      }

    private:
      /**
       * @brief The object, or `nullptr`.
       */
      ObjectType* Object = nullptr;
  };
}
