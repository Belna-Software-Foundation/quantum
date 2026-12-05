/**
 * @file System/Kernel/Tests/Host/Fakes/KernelMappings.cpp
 * @brief Host fake of `KernelMappings`, mapping pages of the fake physical
 *        memory file into a reserved area.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <mutex>
#include <optional>
#include <sys/mman.h>

#include <Arch/x86/KernelMappings.hpp>
#include <Panic.hpp>
#include <Tests/Host/Fakes/FakeKernelMappings.hpp>
#include <Tests/Host/Fakes/FakePhysicalMemory.hpp>

namespace {
  using Kernel::PageSize;
  using Kernel::PhysicalAddress;
  using Kernel::VirtualAddress;

  /** @brief The number of pages in the fake mapping area. */
  constexpr Size AreaPageCount = Testing::FakeMappingAreaSize / PageSize;

  /** @brief Guards `KMappedFrames` and the area's mappings. */
  std::mutex KLock;

  /** @brief The frame each page of the area maps, if any. */
  std::optional<PhysicalAddress> KMappedFrames[AreaPageCount];

  /**
   * @brief Reserves the area as inaccessible memory.
   * @details Panics if the reservation fails.
   * @return The start of the area.
   */
  UInt8* ReserveArea() {
    void* area = mmap(
      nullptr,
      Testing::FakeMappingAreaSize,
      PROT_NONE,
      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE,
      -1,
      0
    );

    if (area == MAP_FAILED) {
      Kernel::Panic("fake KernelMappings: cannot reserve the area");
    } else {
      return static_cast<UInt8*>(area);
    }
  }

  /**
   * @brief Returns the area, reserving it on first use.
   * @return The start of the area.
   */
  UInt8* Area() {
    static UInt8* const area = ReserveArea();

    return area;
  }

  /**
   * @brief Returns the index of the area page holding an address.
   * @details Panics if the address is outside the area, as the kernel does.
   * @param address The address.
   * @return The index of its page.
   */
  Size IndexOf(VirtualAddress address) {
    VirtualAddress start = VirtualAddress::FromPointer(Area());

    if (address < start || !(address < start + Testing::FakeMappingAreaSize)) {
      Kernel::Panic("KernelMappings: the address is outside the mapping area");
    } else {
      return Size(address - start) / PageSize;
    }
  }

  /**
   * @brief Makes a page of the area inaccessible again.
   * @details Panics if the kernel would not let it go.
   * @param index The index of the page.
   */
  void ReleasePage(Size index) {
    void* result = mmap(
      Area() + index * PageSize,
      PageSize,
      PROT_NONE,
      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED,
      -1,
      0
    );

    if (result == MAP_FAILED) {
      Kernel::Panic("fake KernelMappings: cannot unmap a page");
    } else {
      KMappedFrames[index].reset();
    }
  }
}

namespace Kernel::Arch::x86 {
  void KernelMappings::Initialize(PageAllocator&) {
    static_cast<void>(Area());
  }

  VirtualAddress KernelMappings::GetAreaStart() {
    return VirtualAddress::FromPointer(Area());
  }

  VirtualAddress KernelMappings::GetAreaEnd() {
    return GetAreaStart() + Testing::FakeMappingAreaSize;
  }

  void KernelMappings::Map(
    VirtualAddress address,
    PhysicalAddress physical,
    KernelMappingOptions options
  ) {
    std::lock_guard guard(KLock);
    Size index = IndexOf(address);

    if (!address.IsAligned(PageSize) || !physical.IsAligned(PageSize)) {
      Panic("KernelMappings::Map: the addresses are not page-aligned");
    } else if (KMappedFrames[index].has_value()) {
      Panic("KernelMappings::Map: the address is already mapped");
    } else if (physical.GetValue() >= Testing::FakePhysicalMemorySize) {
      Panic("fake KernelMappings: the frame is outside fake physical memory");
    } else {
      void* result = mmap(
        address.ToPointer<void>(),
        PageSize,
        options.Writable ? PROT_READ | PROT_WRITE : PROT_READ,
        MAP_SHARED | MAP_FIXED,
        Testing::GetFakePhysicalMemoryFile(),
        static_cast<off_t>(physical.GetValue())
      );

      if (result == MAP_FAILED) {
        Panic("fake KernelMappings: cannot map a page");
      } else {
        KMappedFrames[index] = physical;
      }
    }
  }

  void KernelMappings::Unmap(VirtualAddress address) {
    std::lock_guard guard(KLock);
    Size index = IndexOf(address);

    if (!address.IsAligned(PageSize)) {
      Panic("KernelMappings::Unmap: the address is not page-aligned");
    } else if (!KMappedFrames[index].has_value()) {
      Panic("KernelMappings::Unmap: the address is not mapped");
    } else {
      ReleasePage(index);
    }
  }

  Result<PhysicalAddress> KernelMappings::Translate(VirtualAddress address) {
    std::lock_guard guard(KLock);
    Size index = IndexOf(address);

    if (!KMappedFrames[index].has_value()) {
      return Result<PhysicalAddress>::Failure(Error::NotFound);
    } else {
      return Result<PhysicalAddress>::Success(
        *KMappedFrames[index] + address.GetValue() % PageSize
      );
    }
  }
}

namespace Testing {
  void ResetFakeKernelMappings() {
    std::lock_guard guard(KLock);

    for (Size index = 0; index < AreaPageCount; ++index) {
      if (KMappedFrames[index].has_value()) {
        ReleasePage(index);
      }
    }
  }

  Size GetFakeMappedPageCount() {
    std::lock_guard guard(KLock);
    Size count = 0;

    for (const std::optional<PhysicalAddress>& frame : KMappedFrames) {
      count += frame.has_value() ? 1 : 0;
    }

    return count;
  }
}
