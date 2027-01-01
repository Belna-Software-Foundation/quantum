/**
 * @file System/Runtime/ObjectHandle.hpp
 * @brief Declares a handle to a kernel object, which closes itself.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Processes/Handle.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Types.hpp>

namespace Runtime {
  /**
   * @brief A handle to an object in the kernel, such as a file, and what can be
   *        done with it.
   * @details
   *   What works depends on the object and on the rights of the handle. The
   *   errors are the kernel's: @ref Kernel::Error::NotSupported if the object
   *   can't do it, @ref Kernel::Error::AccessDenied if the handle lacks the
   *   right, @ref Kernel::Error::NotFound if there is no handle.
   *
   *   The handle is closed when this object is destroyed. It can be moved, but
   *   not copied.
   */
  class ObjectHandle {
    public:
      /**
       * @brief Creates one without a handle.
       */
      constexpr ObjectHandle() = default;

      /**
       * @brief Takes over a handle.
       * @param handle The handle, or @ref Kernel::Handle::None.
       */
      explicit constexpr ObjectHandle(Kernel::Handle handle)
        : Number(handle) {}

      /**
       * @brief Takes over the handle of another.
       * @param other The other one, which has none afterwards.
       */
      ObjectHandle(ObjectHandle&& other);

      /**
       * @brief Closes the handle and takes over the one of another.
       * @param other The other one, which has none afterwards.
       * @return This object.
       */
      ObjectHandle& operator=(ObjectHandle&& other);

      /**
       * @brief Closes the handle, if there is one.
       */
      ~ObjectHandle();

      /**
       * @brief Tells whether there is a handle.
       * @return `true` if there is.
       */
      [[nodiscard]] constexpr explicit operator bool() const {
        return Number != Kernel::Handle::None;
      }

      /**
       * @brief Returns the number of the handle.
       * @return The number, or @ref Kernel::Handle::None.
       */
      [[nodiscard]] constexpr Kernel::Handle GetNumber() const {
        return Number;
      }

      /**
       * @brief Reads bytes, such as the next ones of a file.
       * @param destination Where to store them.
       * @param size The most bytes to read.
       * @return How many bytes were read, 0 if there are no more.
       */
      [[nodiscard]] Kernel::Result<Size> Read(
        void* destination,
        Size size
      ) const;

      /**
       * @brief Writes text, all of it.
       * @param text The text.
       * @return Success, or the error that stopped it. Some of the text may be
       *         written then.
       */
      [[nodiscard]] Kernel::Result<void> Write(Kernel::StringView text) const;

      /**
       * @brief Opens a file or folder, if this is a folder.
       * @param path The path from the folder, at most
       *             @ref Kernel::MaximumPathLength characters.
       * @return The handle to it.
       */
      [[nodiscard]] Kernel::Result<ObjectHandle> Open(
        Kernel::StringView path
      ) const;

      /**
       * @brief Closes the handle now.
       * @return Success, or an error if there was none.
       */
      Kernel::Result<void> Close();

    private:
      /**
       * @brief The number of the handle.
       */
      Kernel::Handle Number = Kernel::Handle::None;
  };
}
