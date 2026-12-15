/**
 * @file System/Kernel/Main.cpp
 * @brief Implements the kernel's C++ entry point.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Boot/Multiboot2Information.hpp>
#include <Console.hpp>
#include <Debug.hpp>
#include <Interrupts/Interrupts.hpp>
#include <Memory/Memory.hpp>
#include <Panic.hpp>
#include <Time/SystemClock.hpp>
#include <Types.hpp>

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
      "Dma",
      "Normal",
      "HighMem"
    };

    /**
     * @brief The value @ref CheckMappingArea writes through a mapping.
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
     * @brief Checks a mapping area end to end at both ends.
     * @details
     *   Maps a fresh page, writes through the mapping, reads the value back
     *   through the direct map, then unmaps it. Panics on any mismatch. Uses
     *   the area's addresses directly, so it must run before anything takes
     *   ranges of the area. Debug builds only; release builds leave it out.
     */
    [[maybe_unused]] void CheckMappingArea() {
      Page* page = KernelPageAllocator.AllocatePages(0);
      VirtualAddress addresses[] = {
        Arch::MappingArea::GetAreaStart(),
        Arch::MappingArea::GetAreaEnd() - PageSize
      };

      if (page == nullptr) {
        Panic("Main: no page for the MappingArea check");
      } else {
        PhysicalAddress frame = KernelPageAllocator.GetDatabase()
          .GetFrame(*page)
          .ToAddress();
        auto* direct = Arch::PhysicalMemory::ToVirtual(frame)
          .ToPointer<volatile UInt32>();

        for (VirtualAddress address : addresses) {
          auto* mapped = address.ToPointer<volatile UInt32>();

          *direct = 0;

          Arch::MappingArea::Map(address, frame);

          *mapped = MappingCheckValue;

          Result<PhysicalAddress> translated =
            Arch::MappingArea::Translate(address);
          bool matches =
            *direct == MappingCheckValue &&
            translated.HasValue() &&
            translated.GetValue() == frame;

          Arch::MappingArea::Unmap(address);

          if (!matches || Arch::MappingArea::Translate(address).HasValue()) {
            Panic("Main: the MappingArea check failed");
          }
        }

        KernelPageAllocator.FreePages(page, 0);
      }
    }

    /**
     * @brief Checks @ref VirtualMemory end to end.
     * @details
     *   Allocates a few pages, fills them, and frees them; then maps a high mem
     *   page, if the machine has any, and writes through the mapping. Panics if
     *   the area or the free page counts do not come back as they were. Debug
     *   builds only; release builds leave it out.
     */
    [[maybe_unused]] void CheckVirtualMemory() {
      Size areaBefore = KernelVirtualMemory.GetFreeAreaPageCount();
      auto* memory = static_cast<volatile UInt32*>(
        KernelVirtualMemory.Allocate(4 * PageSize)
      );
      Size words = 4 * PageSize / sizeof(UInt32);

      if (memory == nullptr) {
        Panic("Main: the VirtualMemory check could not allocate");
      } else {
        for (Size index = 0; index < words; ++index) {
          memory[index] = static_cast<UInt32>(index);
        }

        for (Size index = 0; index < words; ++index) {
          if (memory[index] != static_cast<UInt32>(index)) {
            Panic("Main: VirtualMemory memory did not read back");
          }
        }

        KernelVirtualMemory.Free(const_cast<UInt32*>(memory));

        if (
          Page* page = KernelPageAllocator.AllocatePages(0, MemoryZone::HighMem)
        ) {
          auto* mapped = static_cast<volatile UInt32*>(
            KernelVirtualMemory.MapPage(*page)
          );

          if (mapped == nullptr) {
            Panic("Main: VirtualMemory could not map a HighMem page");
          } else {
            mapped[0] = MappingCheckValue;

            if (mapped[0] != MappingCheckValue) {
              Panic("Main: a HighMem page did not read back");
            } else {
              KernelVirtualMemory.Unmap(const_cast<UInt32*>(mapped));
              KernelPageAllocator.FreePages(page, 0);
            }
          }
        }

        if (KernelVirtualMemory.GetFreeAreaPageCount() != areaBefore) {
          Panic("Main: the VirtualMemory check leaked address space");
        } else {
          KernelVirtualMemory.Verify();
        }
      }
    }

    /**
     * @brief Checks that timer interrupts arrive and that @ref Sleep waits
     *        long enough.
     * @details Needs interrupts enabled. Panics if no tick arrives within
     *          @ref ClockCheckSpinLimit spins, or if @ref Sleep returns early.
     *          Debug builds only; release builds leave it out.
     */
    [[maybe_unused]] void CheckClock() {
      const Clock& clock = GetSystemClock();
      UInt64 start = clock.GetTicks();
      Size spins = 0;

      while (clock.GetTicks() == start && spins < ClockCheckSpinLimit) {
        Arch::SpinWaitHint();
        ++spins;
      }

      if (clock.GetTicks() == start) {
        Panic("Main: no timer interrupt arrived");
      } else {
        UInt64 before = clock.GetMilliseconds();

        Sleep(ClockCheckSleep);

        if (clock.GetMilliseconds() - before < ClockCheckSleep) {
          Panic("Main: Sleep returned early");
        }
      }
    }

    /**
     * @brief Writes the clock's time and the interrupt counts to the
     *        console.
     */
    void ReportClock() {
      const InterruptDispatcher& interrupts = GetInterruptDispatcher();

      PrintLine(
        "Clock: %u Hz, %ju ms since the timer started",
        Clock::TickFrequency,
        GetSystemClock().GetMilliseconds()
      );
      PrintLine(
        "Interrupts: %zu timer, %zu unhandled",
        interrupts.GetHandledCount(Arch::TimerInterruptLine),
        interrupts.GetUnhandledCount()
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
        KernelVirtualMemory.GetFreeAreaPageCount() * PageSize / 1024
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
    Arch::KernelSerial.Initialize();
    AddOutputSink(Arch::KernelSerial);
    PrintLine("Quantum");

    if (bootloaderMagic != Multiboot2Information::BootloaderMagic) {
      Panic("Main: not started by a Multiboot2 bootloader");
    } else {
      BootMemoryMap map;

      Arch::PhysicalMemory::InitializeDirectMap();
      Arch::InitializeCPU();
      InitializeInterrupts();

      ReadBootMemoryMap(PhysicalAddress(bootInformation), map);
      InitializeMemory(map);

      if constexpr (IsDebugBuild) {
        CheckMappingArea();
        CheckVirtualMemory();
      }

      InitializeSystemClock();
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
