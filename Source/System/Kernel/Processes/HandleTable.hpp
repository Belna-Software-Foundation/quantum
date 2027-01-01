/**
 * @file System/Kernel/Processes/HandleTable.hpp
 * @brief Declares the table of the kernel objects one program can use.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Processes/Handle.hpp>
#include <Processes/KernelObject.hpp>
#include <Reference.hpp>
#include <Result.hpp>
#include <Sync/Spinlock.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The kernel objects one program can use, and what it may do with
   *        each.
   * @details
   *   A program can only name objects by the handles in its own table, so it
   *   can't reach anything it was not given. There is no way to look for an
   *   object by name or number.
   *
   *   A closed handle is not reused: its place in the table is, but with
   *   another number. A program that uses a handle after closing it therefore
   *   gets an error instead of someone else's object. Only after a place was
   *   used some 16 million times do its numbers repeat.
   *
   *   A handle keeps its object alive. Destroying the table closes all
   *   handles.
   */
  class HandleTable {
    public:
      /**
       * @brief The most handles a program can have at a time.
       */
      static constexpr Size Capacity = 64;

      /**
       * @brief What a handle stands for.
       */
      struct Entry {
          /**
           * @brief The object, or nothing if there is no handle.
           */
          Reference<KernelObject> Object;

          /**
           * @brief What the program may do with the object.
           */
          HandleRights Rights;
      };

      /**
       * @brief Gives the program a handle to an object.
       * @param object The object.
       * @param rights What the program may do with it through this handle.
       * @return The handle, or @ref Error::OutOfMemory if the table is full.
       */
      [[nodiscard]] Result<Handle> Add(
        KernelObject& object,
        HandleRights rights
      );

      /**
       * @brief Looks up the object behind a handle, to do something with it.
       * @param handle The number the program passed, which can be anything.
       * @param needed The rights it takes to do that.
       * @return
       *   The object, which stays alive even if the handle is closed meanwhile,
       *   and all rights of the handle; @ref Error::NotFound if the program has
       *   no such handle, @ref Error::AccessDenied if the handle lacks one of
       *   the rights.
       */
      [[nodiscard]] Result<Entry> Find(
        Handle handle,
        HandleRights needed
      ) const;

      /**
       * @brief Takes a handle away from the program.
       * @details If nothing else refers to the object, it is destroyed.
       * @param handle The number the program passed, which can be anything.
       * @return Success, or @ref Error::NotFound if the program has no such
       *         handle.
       */
      [[nodiscard]] Result<void> Remove(Handle handle);

    private:
      /**
       * @brief A place in the table.
       */
      struct Slot {
          /**
           * @brief What the handle stands for. Without an object, the place is
           *        free.
           */
          Entry Target;

          /**
           * @brief The number of its latest handle, or @ref Handle::None if
           *        there was none yet.
           */
          Handle Number = Handle::None;
      };

      /**
       * @brief The places. A handle's lowest bits are its place's index.
       */
      Slot Slots[Capacity];

      /**
       * @brief Guards @ref Slots.
       */
      mutable Spinlock Lock;

      /**
       * @brief Finds the place of a handle.
       * @details The caller holds @ref Lock.
       * @param handle Any number.
       * @return The index of its place, or @ref Capacity if there is no such
       *         handle.
       */
      [[nodiscard]] Size FindIndex(Handle handle) const;
  };
}
