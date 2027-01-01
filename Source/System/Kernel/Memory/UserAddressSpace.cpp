/**
 * @file System/Kernel/Memory/UserAddressSpace.cpp
 * @brief Implements a program's memory: an address space of its own.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/UserAddressSpace.hpp>
#include <Sync/MutexGuard.hpp>
#include <Utility.hpp>

namespace Kernel {
  UserAddressSpace::~UserAddressSpace() {
    Destroy();
  }

  Result<void> UserAddressSpace::Initialize(
    KernelAddressSpace& kernelSpace,
    PageCache& pageCache
  ) {
    Result<void> created = Table.Create(pageCache.GetAllocator());

    if (!created) {
      return created;
    } else {
      KernelMemory = &kernelSpace;

      return AddressSpace::Initialize(
        Table,
        pageCache,
        kernelSpace.GetRecordCache()
      );
    }
  }

  Result<VirtualAddress> UserAddressSpace::Allocate(Size bytes) {
    MutexGuard guard(ChangeLock);

    // Frames may hold what another program or the kernel left in them.
    return AllocateRange(
      GetPageCount(bytes),
      {},
      [this](Page& page) {
        return KernelMemory->ClearPage(page);
      }
    );
  }

  Result<void> UserAddressSpace::MakeReadOnly(
    VirtualAddress start,
    Size pageCount
  ) {
    MutexGuard guard(ChangeLock);

    if (
      !start.IsAligned(PageSize) ||
      pageCount > CountMappedBytes(start) / PageSize
    ) {
      return Result<void>::Failure(Error::InvalidArgument);
    } else {
      for (Size index = 0; index < pageCount; ++index) {
        VirtualAddress address = start + index * PageSize;
        PhysicalAddress frame = Table.Translate(address).GetValue();

        UnmapFrame(address);
        MapFrame(
          address,
          frame,
          {
            .Writable = false
          }
        );
      }

      return Result<void>::Success();
    }
  }

  Result<void> UserAddressSpace::Free(VirtualAddress start) {
    MutexGuard guard(ChangeLock);
    Result<Size> pageCount = FindMappedPageCount(start);

    if (!pageCount) {
      return Result<void>::Failure(Error::InvalidArgument);
    } else {
      FreeRange(start, pageCount.GetValue());

      return Result<void>::Success();
    }
  }

  Result<void> UserAddressSpace::CopyFrom(
    VirtualAddress address,
    void* destination,
    Size size
  ) {
    return ForEachPart(
      address,
      size,
      false,
      [&](const UInt8* memory, Size offset, Size count) {
        CopyMemory(static_cast<UInt8*>(destination) + offset, memory, count);
      }
    );
  }

  Result<void> UserAddressSpace::CopyTo(
    VirtualAddress address,
    const void* source,
    Size size
  ) {
    return ForEachPart(
      address,
      size,
      true,
      [&](UInt8* memory, Size offset, Size count) {
        CopyMemory(memory, static_cast<const UInt8*>(source) + offset, count);
      }
    );
  }

  bool UserAddressSpace::CanWrite(VirtualAddress address, Size size) {
    MutexGuard guard(ChangeLock);

    return Includes(address, size, true);
  }

  bool UserAddressSpace::Includes(
    VirtualAddress address,
    Size size,
    bool writable
  ) const {
    if (size > CountMappedBytes(address)) {
      return false;
    } else {
      VirtualAddress end = address + size;
      VirtualAddress page = address.AlignDown(PageSize);

      while (writable && page < end && Table.IsWritable(page)) {
        page = page + PageSize;
      }

      return !writable || page >= end;
    }
  }

  template<typename ActionType>
  Result<void> UserAddressSpace::ForEachPart(
    VirtualAddress address,
    Size size,
    bool writable,
    ActionType action
  ) {
    // Holding this keeps the pages from being freed meanwhile.
    MutexGuard guard(ChangeLock);

    if (!Includes(address, size, writable)) {
      return Result<void>::Failure(Error::InvalidArgument);
    } else {
      Size done = 0;

      while (done < size) {
        VirtualAddress position = address + done;
        VirtualAddress pageStart = position.AlignDown(PageSize);
        Size skipped = Size(position - pageStart);
        Size left = size - done;
        Size count = left < PageSize - skipped ? left : PageSize - skipped;
        void* memory = KernelMemory->MapPage(*GetMappedPage(pageStart));

        if (memory == nullptr) {
          return Result<void>::Failure(Error::OutOfMemory);
        } else {
          action(static_cast<UInt8*>(memory) + skipped, done, count);

          KernelMemory->Unmap(memory);

          done += count;
        }
      }

      return Result<void>::Success();
    }
  }
}
