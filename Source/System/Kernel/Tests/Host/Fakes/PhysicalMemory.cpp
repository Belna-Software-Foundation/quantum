/**
 * @file System/Kernel/Tests/Host/Fakes/PhysicalMemory.cpp
 * @brief Host fake of the physical memory direct map, backed by an `mmap`
 *        arena.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <sys/mman.h>

#include <Arch/x86/PhysicalMemory.hpp>
#include <Panic.hpp>
#include <Tests/Host/Fakes/FakePhysicalMemory.hpp>

namespace {
  /**
   * @brief Reserves the arena as a private anonymous mapping.
   * @details Panics if the mapping fails.
   * @return The start of the arena.
   */
  UInt8* MapArena() {
    void* arena = mmap(
      nullptr,
      Testing::FakePhysicalMemorySize,
      PROT_READ | PROT_WRITE,
      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE,
      -1,
      0
    );

    if (arena == MAP_FAILED) {
      Kernel::Panic("fake physical memory: cannot map the arena");
    }

    return static_cast<UInt8*>(arena);
  }

  /**
   * @brief Returns the arena, mapping it on first use.
   * @return The start of the arena; physical address N is byte N.
   */
  UInt8* Arena() {
    static UInt8* const arena = MapArena();

    return arena;
  }

  /** @brief The first frame past the arena. */
  constexpr Kernel::PageFrameNumber ArenaEnd {
    Testing::FakePhysicalMemorySize >> Kernel::PageShift
  };

  /**
   * @brief The first frame outside the fake direct map; see
   *        `SetFakeDirectMapEnd()`.
   */
  Kernel::PageFrameNumber KDirectMapEnd = ArenaEnd;
}

namespace Kernel::Arch::x86 {
  VirtualAddress PhysicalMemory::ToVirtual(PhysicalAddress address) {
    if (PageFrameNumber::Containing(address) >= KDirectMapEnd) {
      Panic("ToVirtual: address is outside the fake direct map");
    } else {
      return VirtualAddress::FromPointer(Arena() + address.GetValue());
    }
  }

  PhysicalAddress PhysicalMemory::ToPhysical(VirtualAddress address) {
    UIntPtr arena = reinterpret_cast<UIntPtr>(Arena());
    UIntPtr value = address.GetValue();

    if (
      value < arena ||
      value - arena >= KDirectMapEnd.ToAddress().GetValue()
    ) {
      Panic("ToPhysical: address is outside the fake direct map");
    } else {
      return PhysicalAddress(value - arena);
    }
  }

  PageFrameNumber PhysicalMemory::GetDirectMapEnd() {
    return KDirectMapEnd;
  }

  PageFrameNumber PhysicalMemory::GetAddressableEnd() {
    return ArenaEnd;
  }
}

namespace Testing {
  void ResetFakePhysicalMemory() {
    // Dropping the pages makes them read back as zero on next touch.
    madvise(Arena(), FakePhysicalMemorySize, MADV_DONTNEED);
    KDirectMapEnd = ArenaEnd;
  }

  void SetFakeDirectMapEnd(Kernel::PageFrameNumber end) {
    KDirectMapEnd = end;
  }
}
