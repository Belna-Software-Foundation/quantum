/**
 * @file System/Kernel/Processes/HandleTable.cpp
 * @brief Implements the table of the kernel objects one program can use.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Processes/HandleTable.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Utility.hpp>

namespace Kernel {
  Result<Handle> HandleTable::Add(KernelObject& object, HandleRights rights) {
    SpinlockGuard guard(Lock);

    for (Size index = 0; index < Capacity; ++index) {
      Slot& slot = Slots[index];

      if (!slot.Target.Object) {
        // The first number of a place is its index plus the capacity, and the
        // next ones follow in steps of the capacity. When they start over, 0
        // is left out.
        UInt32 previous = slot.Number == Handle::None
          ? static_cast<UInt32>(index)
          : static_cast<UInt32>(slot.Number);
        UInt32 number = previous + static_cast<UInt32>(Capacity);

        slot.Number = static_cast<Handle>(
          number == 0 ? static_cast<UInt32>(Capacity) : number
        );
        slot.Target = {
          .Object = Reference<KernelObject>(object),
          .Rights = rights
        };

        return Result<Handle>::Success(slot.Number);
      }
    }

    return Result<Handle>::Failure(Error::OutOfMemory);
  }

  Result<HandleTable::Entry> HandleTable::Find(
    Handle handle,
    HandleRights needed
  ) const {
    SpinlockGuard guard(Lock);
    Size index = FindIndex(handle);

    if (index == Capacity) {
      return Result<Entry>::Failure(Error::NotFound);
    } else if (!Slots[index].Target.Rights.Include(needed)) {
      return Result<Entry>::Failure(Error::AccessDenied);
    } else {
      return Result<Entry>::Success(Slots[index].Target);
    }
  }

  Result<void> HandleTable::Remove(Handle handle) {
    // Destroyed after the guard, since that may destroy the object, which must
    // not happen with the lock held.
    Reference<KernelObject> object;
    SpinlockGuard guard(Lock);
    Size index = FindIndex(handle);

    if (index == Capacity) {
      return Result<void>::Failure(Error::NotFound);
    } else {
      object = Move(Slots[index].Target.Object);

      return Result<void>::Success();
    }
  }

  Size HandleTable::FindIndex(Handle handle) const {
    Size index = static_cast<UInt32>(handle) % Capacity;
    const Slot& slot = Slots[index];

    return slot.Target.Object && slot.Number == handle ? index : Capacity;
  }
}
