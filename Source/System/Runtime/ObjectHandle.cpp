/**
 * @file System/Runtime/ObjectHandle.cpp
 * @brief Implements a handle to a kernel object, which closes itself.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <ObjectHandle.hpp>
#include <SystemCalls.hpp>

namespace Runtime {
  using Kernel::Error;
  using Kernel::Handle;
  using Kernel::Result;
  using Kernel::StringView;
  using Kernel::SystemCall;

  namespace {
    /**
     * @brief Returns an address in the form that system calls take.
     * @param pointer The address.
     * @return Its number.
     */
    UInt32 GetAddress(const void* pointer) {
      return reinterpret_cast<UIntPtr>(pointer);
    }
  }

  ObjectHandle::ObjectHandle(ObjectHandle&& other) : Number(other.Number) {
    other.Number = Handle::None;
  }

  ObjectHandle& ObjectHandle::operator=(ObjectHandle&& other) {
    Handle number = other.Number;

    // In this order, moving an object to itself changes nothing.
    other.Number = Handle::None;

    if (Number != Handle::None) {
      static_cast<void>(Close());
    }

    Number = number;

    return *this;
  }

  ObjectHandle::~ObjectHandle() {
    if (Number != Handle::None) {
      static_cast<void>(Close());
    }
  }

  Result<Size> ObjectHandle::Read(void* destination, Size size) const {
    Result<UInt32> read = CallKernel(
      SystemCall::Read,
      static_cast<UInt32>(Number),
      GetAddress(destination),
      size
    );

    return read
      ? Result<Size>::Success(read.GetValue())
      : Result<Size>::Failure(read.GetError());
  }

  Result<void> ObjectHandle::Write(StringView text) const {
    StringView rest = text;

    while (!rest.IsEmpty()) {
      Result<UInt32> written = CallKernel(
        SystemCall::Write,
        static_cast<UInt32>(Number),
        GetAddress(rest.GetData()),
        rest.GetLength()
      );

      if (!written) {
        return Result<void>::Failure(written.GetError());
      } else {
        rest = rest.GetRest(written.GetValue());
      }
    }

    return Result<void>::Success();
  }

  Result<ObjectHandle> ObjectHandle::Open(StringView path) const {
    Result<UInt32> opened = CallKernel(
      SystemCall::Open,
      static_cast<UInt32>(Number),
      GetAddress(path.GetData()),
      path.GetLength()
    );

    return opened
      ? Result<ObjectHandle>::Success(
          ObjectHandle(static_cast<Handle>(opened.GetValue()))
        )
      : Result<ObjectHandle>::Failure(opened.GetError());
  }

  Result<void> ObjectHandle::Close() {
    Result<UInt32> closed =
      CallKernel(SystemCall::CloseHandle, static_cast<UInt32>(Number));

    Number = Handle::None;

    return closed
      ? Result<void>::Success()
      : Result<void>::Failure(closed.GetError());
  }
}
