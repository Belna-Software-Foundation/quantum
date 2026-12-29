/**
 * @file System/Kernel/Testing/Host/Fakes/PhysicalMemory.cpp
 * @brief Implements the host fake of the physical memory direct map, backed by
 *        a shared memory file mapped as the arena.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <Arch/x86/Memory/PhysicalMemory.hpp>
#include <Panic.hpp>
#include <Testing/Host/Fakes/FakePhysicalMemory.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief Creates the shared memory file behind the arena, sized to fake
   *        physical memory.
   * @details Panics if the file cannot be created.
   * @return The file descriptor.
   */
  int CreateArenaFile() {
    int file = memfd_create("quantum-physical-memory", MFD_CLOEXEC);

    if (file < 0 || ftruncate(file, Testing::FakePhysicalMemorySize) != 0) {
      Panic("fake physical memory: cannot create the arena file");
    } else {
      return file;
    }
  }

  /**
   * @brief Returns the file behind the arena, creating it on first use.
   * @return The file descriptor.
   */
  int ArenaFile() {
    static const int file = CreateArenaFile();

    return file;
  }

  /**
   * @brief Maps the arena file.
   * @details Panics if the mapping fails.
   * @return The start of the arena.
   */
  UInt8* MapArena() {
    void* arena = mmap(
      nullptr,
      Testing::FakePhysicalMemorySize,
      PROT_READ | PROT_WRITE,
      MAP_SHARED | MAP_NORESERVE,
      ArenaFile(),
      0
    );

    if (arena == MAP_FAILED) {
      Panic("fake physical memory: cannot map the arena");
    } else {
      return static_cast<UInt8*>(arena);
    }
  }

  /**
   * @brief Returns the arena, mapping it on first use.
   * @return The start of the arena; physical address N is byte N.
   */
  UInt8* Arena() {
    static UInt8* const arena = MapArena();

    return arena;
  }

  /**
   * @brief The first frame past the arena.
   */
  constexpr PageFrameNumber ArenaEnd {
    Testing::FakePhysicalMemorySize >> PageShift
  };

  /**
   * @brief The first frame outside the fake direct map; see
   *        @ref Kernel::Testing::SetFakeDirectMapEnd.
   */
  PageFrameNumber DirectMapEnd = ArenaEnd;
}

namespace Kernel::Arch::x86 {
  VirtualAddress PhysicalMemory::ToVirtual(PhysicalAddress address) {
    if (PageFrameNumber::Containing(address) >= DirectMapEnd) {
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
      value - arena >= DirectMapEnd.ToAddress().GetValue()
    ) {
      Panic("ToPhysical: address is outside the fake direct map");
    } else {
      return PhysicalAddress(value - arena);
    }
  }

  PageFrameNumber PhysicalMemory::GetDirectMapEnd() {
    return DirectMapEnd;
  }

  PageFrameNumber PhysicalMemory::GetAddressableEnd() {
    return ArenaEnd;
  }
}

namespace Kernel::Testing {
  void ResetFakePhysicalMemory() {
    // Punching out the whole file makes every page read back as zero, in
    // the arena and in any other mapping of it.
    if (
      fallocate(
        ArenaFile(),
        FALLOC_FL_PUNCH_HOLE | FALLOC_FL_KEEP_SIZE,
        0,
        FakePhysicalMemorySize
      ) != 0
    ) {
      Panic("fake physical memory: cannot zero the arena");
    } else {
      DirectMapEnd = ArenaEnd;
    }
  }

  int GetFakePhysicalMemoryFile() {
    return ArenaFile();
  }

  void SetFakeDirectMapEnd(PageFrameNumber end) {
    DirectMapEnd = end;
  }
}
