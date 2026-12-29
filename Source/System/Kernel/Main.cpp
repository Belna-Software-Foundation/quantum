/**
 * @file System/Kernel/Main.cpp
 * @brief Implements the kernel's C++ entry point.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Base/Debug.hpp>
#include <Base/Types.hpp>
#include <Boot/Multiboot2Information.hpp>
#include <Console/Console.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Memory/Memory.hpp>
#include <Panic.hpp>
#include <Time/Clock.hpp>

extern "C" {
  /**
   * @brief The first byte of the kernel image, from the linker script.
   */
  extern char KernelImageStart[];

  /**
   * @brief One past the kernel image's last byte, from the linker script.
   */
  extern char KernelImageEnd[];
}

namespace Kernel {
  namespace {
    /**
     * @brief The name of each @ref MemoryZone, in order, for the report.
     */
    constexpr const char* ZoneNames[MemoryZoneCount] = {
      "DMA",
      "Normal",
      "HighMem"
    };

    /**
     * @brief The value @ref CheckKernelPageTable writes through a mapping.
     * @details "QUAN" in ASCII.
     */
    constexpr UInt32 MappingCheckValue = 0x5155'414E;

    /**
     * @brief How long @ref CheckClock spins waiting for the first tick.
     * @details Far longer than one tick (1 ms) takes on any machine.
     */
    constexpr Size ClockCheckSpinLimit = 100'000'000;

    /**
     * @brief How long @ref CheckClock sleeps, in milliseconds.
     */
    constexpr UInt64 ClockCheckSleep = 10;

    /**
     * @brief Returns the physical address of a byte of the kernel image.
     * @param byte The byte.
     * @return Its physical address.
     */
    PhysicalAddress PhysicalAddressOf(const char* byte) {
      return Arch::PhysicalMemory::ToPhysical(
        VirtualAddress::FromPointer(byte)
      );
    }

    /**
     * @brief Builds the boot memory map: the bootloader's map, with the
     *        kernel image and the boot information marked reserved.
     * @details Needs the direct map. Panics if the boot information is not
     *          inside it.
     * @param informationAddress The physical address of the Multiboot2 boot
     *                           information.
     * @param map The map to fill.
     */
    void ReadBootMemoryMap(
      PhysicalAddress informationAddress,
      BootMemoryMap& map
    ) {
      PageFrameNumber directMapEnd = Arch::PhysicalMemory::GetDirectMapEnd();

      if (!(PageFrameNumber::Containing(informationAddress) < directMapEnd)) {
        Panic("Main: the boot information is outside the direct map");
      } else {
        Multiboot2Information information(
          Arch::PhysicalMemory::ToVirtual(informationAddress).ToPointer<void>()
        );
        PhysicalAddress informationEnd =
          informationAddress + information.GetSize();
        PhysicalAddress imageStart = PhysicalAddressOf(KernelImageStart);
        PhysicalAddress imageEnd = PhysicalAddressOf(KernelImageEnd);

        if (directMapEnd < PageFrameNumber::Containing(informationEnd)) {
          Panic("Main: the boot information is outside the direct map");
        } else {
          information.ReadMemoryMap(map);
          map.Add(
            imageStart.GetValue(),
            imageEnd.GetValue() - imageStart.GetValue(),
            BootMemoryMap::RegionType::Reserved
          );
          map.Add(
            informationAddress.GetValue(),
            information.GetSize(),
            BootMemoryMap::RegionType::Reserved
          );
        }
      }
    }

    /**
     * @brief Checks the kernel's arch page tables end to end, at both ends of
     *        the mapping area.
     * @details
     *   Maps a fresh page, writes through the mapping, reads the value back
     *   through the direct map, then unmaps it. Panics on any mismatch. Uses
     *   the area's addresses directly, so it must run before anything takes
     *   ranges of the area. Debug builds only; release builds leave it out.
     */
    [[maybe_unused]] void CheckKernelPageTable() {
      Page* page = KernelPageAllocator.AllocatePages(0);
      VirtualAddress addresses[] = {
        Arch::KernelPageTable.GetStart(),
        Arch::KernelPageTable.GetEnd() - PageSize
      };

      if (page == nullptr) {
        Panic("Main: no page for the page table check");
      } else {
        PhysicalAddress frame =
          KernelPageAllocator.GetDatabase().GetAddress(*page);
        auto* direct = Arch::PhysicalMemory::ToVirtual(frame)
          .ToPointer<volatile UInt32>();

        for (VirtualAddress address : addresses) {
          auto* mapped = address.ToPointer<volatile UInt32>();

          *direct = 0;

          Arch::KernelPageTable.Map(address, frame);

          *mapped = MappingCheckValue;

          Result<PhysicalAddress> translated =
            Arch::KernelPageTable.Translate(address);
          bool matches =
            *direct == MappingCheckValue &&
            translated.HasValue() &&
            translated.GetValue() == frame;

          Arch::KernelPageTable.Unmap(address);

          if (
            !matches ||
            Arch::KernelPageTable.Translate(address).HasValue()
          ) {
            Panic("Main: the page table check failed");
          }
        }

        KernelPageAllocator.FreePages(page, 0);
      }
    }

    /**
     * @brief Checks @ref KernelSpace end to end.
     * @details
     *   Allocates a few pages, fills them, and frees them; then maps a high mem
     *   page, if the machine has any, and writes through the mapping. Panics if
     *   the area or the free page counts do not come back as they were. Debug
     *   builds only; release builds leave it out.
     */
    [[maybe_unused]] void CheckKernelSpace() {
      Size areaBefore = KernelSpace.GetFreePageCount();
      auto* memory = static_cast<volatile UInt32*>(
        KernelSpace.Allocate(4 * PageSize)
      );
      Size words = 4 * PageSize / sizeof(UInt32);

      if (memory == nullptr) {
        Panic("Main: the KernelSpace check could not allocate");
      } else {
        for (Size index = 0; index < words; ++index) {
          memory[index] = static_cast<UInt32>(index);
        }

        for (Size index = 0; index < words; ++index) {
          if (memory[index] != static_cast<UInt32>(index)) {
            Panic("Main: KernelSpace memory did not read back");
          }
        }

        KernelSpace.Free(const_cast<UInt32*>(memory));

        if (
          Page* page = KernelPageAllocator.AllocatePages(0, MemoryZone::HighMem)
        ) {
          auto* mapped = static_cast<volatile UInt32*>(
            KernelSpace.MapPage(*page)
          );

          if (mapped == nullptr) {
            Panic("Main: KernelSpace could not map a HighMem page");
          } else {
            mapped[0] = MappingCheckValue;

            if (mapped[0] != MappingCheckValue) {
              Panic("Main: a HighMem page did not read back");
            } else {
              KernelSpace.Unmap(const_cast<UInt32*>(mapped));
              KernelPageAllocator.FreePages(page, 0);
            }
          }
        }

        if (KernelSpace.GetFreePageCount() != areaBefore) {
          Panic("Main: the KernelSpace check leaked address space");
        } else {
          KernelSpace.Verify();
        }
      }
    }

    /**
     * @brief Checks that timer interrupts arrive and that @ref Clock::Sleep
     *        waits long enough.
     * @details
     *   Needs interrupts enabled. Panics if no tick arrives within
     *   @ref ClockCheckSpinLimit spins, or if @ref Clock::Sleep returns early.
     *   Debug builds only; release builds leave it out.
     */
    [[maybe_unused]] void CheckClock() {
      UInt64 start = KernelClock.GetTicks();
      Size spins = 0;

      while (KernelClock.GetTicks() == start && spins < ClockCheckSpinLimit) {
        Arch::SpinWaitHint();
        ++spins;
      }

      if (KernelClock.GetTicks() == start) {
        Panic("Main: no timer interrupt arrived");
      } else {
        UInt64 before = KernelClock.GetMilliseconds();

        KernelClock.Sleep(ClockCheckSleep);

        if (KernelClock.GetMilliseconds() - before < ClockCheckSleep) {
          Panic("Main: Sleep returned early");
        }
      }
    }

    /**
     * @brief Writes the clock's time and the interrupt counts to the
     *        console.
     */
    void ReportClock() {
      PrintLine(
        "Clock: %u Hz, %ju ms since the timer started",
        Clock::TickFrequency,
        KernelClock.GetMilliseconds()
      );
      PrintLine(
        "Interrupts: %zu timer, %zu unhandled",
        KernelInterrupts.GetHandledCount(Arch::Timer::InterruptLine),
        KernelInterrupts.GetUnhandledCount()
      );
    }

    /**
     * @brief Writes each zone's free and managed memory, and the free part of
     *        the mapping area, to the console.
     */
    void ReportMemory() {
      for (UInt32 zone = 0; zone < MemoryZoneCount; ++zone) {
        MemoryZone kind = static_cast<MemoryZone>(zone);

        PrintLine(
          "Memory: %s %zu KiB free of %zu KiB",
          ZoneNames[zone],
          KernelPageAllocator.GetFreePageCount(kind) * PageSize / 1024,
          KernelPageAllocator.GetManagedPageCount(kind) * PageSize / 1024
        );
      }

      PrintLine(
        "Memory: mapping area %zu KiB free",
        KernelSpace.GetFreePageCount() * PageSize / 1024
      );
    }
  }

  /**
   * @brief The kernel's C++ entry point, called by the arch entry code.
   * @details
   *   Brings up the console on the serial port, the direct map, the
   *   processor's exception handling and the interrupt controller, then memory
   *   management: the page allocator, page cache and heap, and the kernel's
   *   mapping area. Then starts the clock and enables interrupts. Reports the
   *   memory it found and the clock, then halts this processor forever.
   *
   *   Panics if a Multiboot2 bootloader did not start the kernel, since the
   *   memory map comes from it.
   * @param bootloaderMagic The magic value the bootloader passed in `EAX`.
   * @param bootInformation
   *   The physical address of the Multiboot2 boot information structure.
   */
  extern "C" [[noreturn]] void Main(
    UInt32 bootloaderMagic,
    UIntPtr bootInformation
  ) {
    Arch::SerialCOM1.Initialize();

    AddOutputSink(Arch::SerialCOM1);

    if (bootloaderMagic != Multiboot2Information::BootloaderMagic) {
      Panic("Main: not started by a Multiboot2 bootloader");
    } else {
      BootMemoryMap map;

      Arch::PhysicalMemory::InitializeDirectMap();
      Arch::InitializeCPU();
      Arch::KernelInterruptController.Initialize();

      ReadBootMemoryMap(PhysicalAddress(bootInformation), map);
      InitializeMemory(map);

      if constexpr (IsDebugBuild) {
        CheckKernelPageTable();
        CheckKernelSpace();
      }

      KernelClock.Start();

      Arch::EnableInterrupts();

      if constexpr (IsDebugBuild) {
        CheckClock();
      }

      ReportMemory();
      ReportClock();

      Arch::HaltForever();
    }
  }
}
