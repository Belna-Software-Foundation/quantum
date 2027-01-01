/**
 * @file System/Kernel/Testing/Host/Processes/HandleTableTests.cpp
 * @brief Implements tests for the @ref Kernel::HandleTable.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <set>
#include <vector>

#include <Processes/HandleTable.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief An object without any operations.
   */
  class PlainObject final : public KernelObject {};

  /**
   * @brief An object created with `new`, which tells when it is destroyed.
   */
  class CountedObject final : public KernelObject {
    public:
      /**
       * @brief Creates the object.
       * @param isDestroyed Becomes `true` when it is destroyed.
       */
      explicit CountedObject(bool& isDestroyed) : IsDestroyed(isDestroyed) {}

    protected:
      void Destroy() override {
        IsDestroyed = true;

        delete this;
      }

    private:
      /**
       * @brief Where to tell it.
       */
      bool& IsDestroyed;
  };

  /**
   * @brief The right to write.
   */
  constexpr HandleRights WriteRights {
    .Write = true
  };
}

TEST(HandleTableFindsWhatWasAdded) {
  PlainObject first;
  PlainObject second;
  HandleTable table;
  Handle firstHandle = table.Add(first, WriteRights).GetValue();
  Handle secondHandle = table.Add(second, WriteRights).GetValue();

  Expect(firstHandle != Handle::None);
  Expect(firstHandle != secondHandle);
  Expect(
    table.Find(firstHandle, WriteRights).GetValue().Object.Get() == &first
  );
  Expect(
    table.Find(secondHandle, WriteRights).GetValue().Object.Get() == &second
  );
}

TEST(HandleTableChecksRights) {
  PlainObject object;
  HandleTable table;
  Handle weak = table.Add(object, {}).GetValue();
  Handle strong = table.Add(object, WriteRights).GetValue();

  Expect(table.Find(weak, {}).GetValue().Object.Get() == &object);
  Expect(table.Find(weak, WriteRights).GetError() == Error::AccessDenied);
  Expect(table.Find(strong, WriteRights).GetValue().Object.Get() == &object);
}

TEST(HandleTableRejectsNumbersItNeverGave) {
  PlainObject object;
  HandleTable table;
  Handle handle = table.Add(object, {}).GetValue();
  UInt32 number = static_cast<UInt32>(handle);
  UInt32 capacity = static_cast<UInt32>(HandleTable::Capacity);
  UInt32 wrong[] = {0, number + 1, number + capacity, number % capacity, ~0u};

  for (UInt32 value : wrong) {
    Handle guess = static_cast<Handle>(value);

    Expect(table.Find(guess, {}).GetError() == Error::NotFound);
    Expect(table.Remove(guess).GetError() == Error::NotFound);
  }

  Expect(table.Find(handle, {}).HasValue());
}

TEST(HandleTableDoesNotReuseAClosedHandle) {
  PlainObject object;
  HandleTable table;
  std::set<Handle> seen;

  for (int round = 0; round < 1000; ++round) {
    Handle handle = table.Add(object, {}).GetValue();

    Expect(seen.insert(handle).second);
    Expect(table.Remove(handle).HasValue());
    Expect(table.Remove(handle).GetError() == Error::NotFound);
    Expect(table.Find(handle, {}).GetError() == Error::NotFound);
  }
}

TEST(HandleTableHasALimit) {
  PlainObject object;
  HandleTable table;
  std::vector<Handle> handles;

  for (Size index = 0; index < HandleTable::Capacity; ++index) {
    handles.push_back(table.Add(object, {}).GetValue());
  }

  Expect(table.Add(object, {}).GetError() == Error::OutOfMemory);
  Expect(table.Remove(handles[20]).HasValue());
  Expect(table.Add(object, {}).HasValue());
  Expect(table.Add(object, {}).GetError() == Error::OutOfMemory);
}

TEST(HandleTableTellsReadingFromWriting) {
  PlainObject object;
  HandleTable table;
  constexpr HandleRights ReadRights {
    .Read = true
  };
  constexpr HandleRights BothRights {
    .Read = true,
    .Write = true
  };
  Handle reader = table.Add(object, ReadRights).GetValue();
  Handle both = table.Add(object, BothRights).GetValue();

  Expect(table.Find(reader, ReadRights).HasValue());
  Expect(table.Find(reader, WriteRights).GetError() == Error::AccessDenied);
  Expect(table.Find(reader, BothRights).GetError() == Error::AccessDenied);
  Expect(table.Find(both, BothRights).HasValue());

  // The result has all rights of the handle, not just those asked for.
  Expect(table.Find(both, ReadRights).GetValue().Rights.Write);
}

TEST(HandleTableKeepsObjectsAlive) {
  bool isDestroyed = false;
  auto* object = new CountedObject(isDestroyed);

  {
    HandleTable table;
    Handle first = table.Add(*object, {}).GetValue();
    Handle second = table.Add(*object, {}).GetValue();

    object->ReleaseReference();

    Expect(table.Remove(first).HasValue());
    Expect(!isDestroyed);

    {
      // Something is still being done with it while its handle is closed.
      Result<HandleTable::Entry> found = table.Find(second, {});

      Expect(table.Remove(second).HasValue());
      Expect(!isDestroyed);
    }

    Expect(isDestroyed);

    isDestroyed = false;
    object = new CountedObject(isDestroyed);

    Expect(table.Add(*object, {}).HasValue());

    object->ReleaseReference();

    Expect(!isDestroyed);
  }

  // Destroying the table closed the handle.
  Expect(isDestroyed);
}

TEST(KernelObjectPanicsWithoutItsLastReference) {
  PlainObject object;

  ExpectPanic(object.ReleaseReference());
}
