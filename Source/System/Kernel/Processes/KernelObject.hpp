/**
 * @file System/Kernel/Processes/KernelObject.hpp
 * @brief Declares the base of everything a program can have a handle to.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Reference.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Something in the kernel that programs use through a handle.
   * @details
   *   Each function here is an operation that a program can ask for with a
   *   system call. An object overrides those that make sense for it; the others
   *   return @ref Error::NotSupported.
   *
   *   By the time a function is called, the @ref HandleTable has checked that
   *   the program may do this, and memory was copied to or from the program, so
   *   objects never see its addresses. Every function is called by a thread,
   *   with interrupts enabled, and may wait.
   *
   *   An object counts the references to it, which are usually
   *   @ref Reference objects. It starts with one, for whoever creates it. When
   *   the last one is given back, it is destroyed with @ref Destroy, so an
   *   object that is part of the kernel image just keeps its first one. The
   *   destructor is protected, since nothing else may destroy an object.
   */
  class KernelObject {
    public:
      KernelObject(const KernelObject&) = delete;
      KernelObject& operator=(const KernelObject&) = delete;

      /**
       * @brief Counts one more reference.
       * @details The caller must have one already, or know that someone else
       *          keeps one until this returns.
       */
      void AddReference();

      /**
       * @brief Gives a reference back, and destroys the object if it was the
       *        last one.
       * @details Destroying an object may wait, so no spinlock may be held.
       */
      void ReleaseReference();

      /**
       * @brief Reads bytes from the object.
       * @param destination Where to store them, in kernel memory.
       * @param size The most bytes to read, at least 1.
       * @return How many bytes were read, 0 if there are no more, or an error.
       */
      [[nodiscard]] virtual Result<Size> Read(void* destination, Size size);

      /**
       * @brief Writes bytes to the object.
       * @param data The bytes, in kernel memory.
       * @param size The number of bytes, at least 1.
       * @return How many bytes were written, which may be fewer than `size`, or
       *         an error.
       */
      [[nodiscard]] virtual Result<Size> Write(const void* data, Size size);

      /**
       * @brief Opens another object that this one leads to, such as a file in a
       *        folder.
       * @param path Which one, in kernel memory.
       * @return The object, or an error.
       */
      [[nodiscard]] virtual Result<Reference<KernelObject>> Open(
        StringView path
      );

    protected:
      /**
       * @brief Creates an object with one reference, the caller's.
       */
      constexpr KernelObject() = default;

      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~KernelObject() = default;

      /**
       * @brief Destroys the object, after its last reference is gone.
       * @details Panics unless a derived class overrides it. One whose objects
       *          are created with `new` uses `delete this`.
       */
      virtual void Destroy();

    private:
      /**
       * @brief The number of references. Accessed atomically.
       */
      UInt32 ReferenceCount = 1;
  };
}
