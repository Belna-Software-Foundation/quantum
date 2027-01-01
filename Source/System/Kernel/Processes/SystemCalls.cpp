/**
 * @file System/Kernel/Processes/SystemCalls.cpp
 * @brief Implements the requests that programs can make to the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/Types.hpp>
#include <Processes/Handle.hpp>
#include <Processes/HandleTable.hpp>
#include <Processes/KernelObject.hpp>
#include <Processes/SystemCalls.hpp>
#include <Reference.hpp>
#include <StringView.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief How many bytes @ref WriteToHandle and @ref ReadFromHandle copy at
     *        a time. They are on the thread's kernel stack.
     */
    constexpr Size CopySize = 256;

    /**
     * @brief Does @ref SystemCall::Write.
     * @param process The program's process.
     * @param handle The handle to write to.
     * @param address The address of the bytes in the program's memory.
     * @param size The number of bytes.
     * @return The number of bytes written, or the error if there are none.
     */
    Result<UIntPtr> WriteToHandle(
      Process& process,
      Handle handle,
      VirtualAddress address,
      Size size
    ) {
      Result<HandleTable::Entry> entry = process.GetHandles().Find(
        handle,
        {
          .Write = true
        }
      );

      if (!entry) {
        return Result<UIntPtr>::Failure(entry.GetError());
      } else {
        UInt8 bytes[CopySize];
        Size written = 0;

        while (written < size) {
          Size left = size - written;
          Size count = left < CopySize ? left : CopySize;
          Result<void> copied =
            process.GetMemory().CopyFrom(address + written, bytes, count);
          Result<Size> result = copied
            ? entry.GetValue().Object->Write(bytes, count)
            : Result<Size>::Failure(copied.GetError());

          if (!result && written == 0) {
            return Result<UIntPtr>::Failure(result.GetError());
          } else if (!result) {
            break;
          } else {
            written += result.GetValue();

            // The object is full, or otherwise done for now.
            if (result.GetValue() < count) {
              break;
            }
          }
        }

        return Result<UIntPtr>::Success(written);
      }
    }

    /**
     * @brief Does @ref SystemCall::Read.
     * @param process The program's process.
     * @param handle The handle to read from.
     * @param address Where to store the bytes in the program's memory.
     * @param size The most bytes to read.
     * @return The number of bytes read, or the error if there are none.
     */
    Result<UIntPtr> ReadFromHandle(
      Process& process,
      Handle handle,
      VirtualAddress address,
      Size size
    ) {
      Result<HandleTable::Entry> entry = process.GetHandles().Find(
        handle,
        {
          .Read = true
        }
      );

      if (!entry) {
        return Result<UIntPtr>::Failure(entry.GetError());
      } else if (!process.GetMemory().CanWrite(address, size)) {
        // Checked first, since what was read could not be put back.
        return Result<UIntPtr>::Failure(Error::InvalidArgument);
      } else {
        UInt8 bytes[CopySize];
        Size done = 0;

        while (done < size) {
          Size left = size - done;
          Size count = left < CopySize ? left : CopySize;
          Result<Size> result =
            entry.GetValue().Object->Read(bytes, count);
          Result<void> copied = result
            ? process.GetMemory().CopyTo(
                address + done,
                bytes,
                result.GetValue()
              )
            : Result<void>::Failure(result.GetError());

          if (!copied && done == 0) {
            return Result<UIntPtr>::Failure(copied.GetError());
          } else if (!copied) {
            break;
          } else {
            done += result.GetValue();

            // There is no more, at least for now.
            if (result.GetValue() < count) {
              break;
            }
          }
        }

        return Result<UIntPtr>::Success(done);
      }
    }

    /**
     * @brief Does @ref SystemCall::Open.
     * @param process The program's process.
     * @param folder The handle to open something from.
     * @param address The address of the path in the program's memory.
     * @param length The number of characters in the path.
     * @return The new handle, or an error.
     */
    Result<UIntPtr> OpenFromHandle(
      Process& process,
      Handle folder,
      VirtualAddress address,
      Size length
    ) {
      HandleTable& handles = process.GetHandles();
      Result<HandleTable::Entry> entry = handles.Find(
        folder,
        {
          .Read = true
        }
      );

      if (!entry) {
        return Result<UIntPtr>::Failure(entry.GetError());
      } else if (length > MaximumPathLength) {
        return Result<UIntPtr>::Failure(Error::InvalidArgument);
      } else {
        char path[MaximumPathLength];
        Result<void> copied =
          process.GetMemory().CopyFrom(address, path, length);

        if (!copied) {
          return Result<UIntPtr>::Failure(copied.GetError());
        } else {
          Result<Reference<KernelObject>> opened =
            entry.GetValue().Object->Open(StringView(path, length));

          if (!opened) {
            return Result<UIntPtr>::Failure(opened.GetError());
          } else {
            Result<Handle> added = handles.Add(
              *opened.GetValue().Get(),
              entry.GetValue().Rights
            );

            return added
              ? Result<UIntPtr>::Success(
                  static_cast<UIntPtr>(added.GetValue())
                )
              : Result<UIntPtr>::Failure(added.GetError());
          }
        }
      }
    }
  }

  Result<UIntPtr> HandleSystemCall(
    Process& process,
    const SystemCallRequest& request
  ) {
    switch (static_cast<SystemCall>(request.Number)) {
      case SystemCall::Exit: {
        process.Exit(static_cast<UInt32>(request.Arguments[0]));
      }

      case SystemCall::Write: {
        return WriteToHandle(
          process,
          static_cast<Handle>(request.Arguments[0]),
          VirtualAddress(request.Arguments[1]),
          request.Arguments[2]
        );
      }

      case SystemCall::CloseHandle: {
        Result<void> removed = process.GetHandles().Remove(
          static_cast<Handle>(request.Arguments[0])
        );

        return removed
          ? Result<UIntPtr>::Success(0)
          : Result<UIntPtr>::Failure(removed.GetError());
      }

      case SystemCall::Read: {
        return ReadFromHandle(
          process,
          static_cast<Handle>(request.Arguments[0]),
          VirtualAddress(request.Arguments[1]),
          request.Arguments[2]
        );
      }

      case SystemCall::Open: {
        return OpenFromHandle(
          process,
          static_cast<Handle>(request.Arguments[0]),
          VirtualAddress(request.Arguments[1]),
          request.Arguments[2]
        );
      }

      default: {
        return Result<UIntPtr>::Failure(Error::NotImplemented);
      }
    }
  }
}
