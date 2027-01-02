/**
 * @file System/Kernel/Main.cpp
 * @brief Implements the kernel's C++ entry point.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Atomic.hpp>
#include <Boot/BootOptions.hpp>
#include <Boot/Multiboot2Information.hpp>
#include <Console/Console.hpp>
#include <Console/ConsoleStream.hpp>
#include <Console/OutputDevice.hpp>
#include <Debug.hpp>
#include <Devices/DeviceManager.hpp>
#include <FileSystems/FileTree.hpp>
#include <FileSystems/INode.hpp>
#include <FileSystems/Tar/TarFileSystem.hpp>
#include <Handle.hpp>
#include <Input/KeyboardDevice.hpp>
#include <Input/KeyboardEcho.hpp>
#include <Input/KeyboardInput.hpp>
#include <Interrupts/InterruptControllerDevice.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Memory/Memory.hpp>
#include <Memory/UserAddressSpace.hpp>
#include <Panic.hpp>
#include <Processes/KernelObject.hpp>
#include <Processes/Process.hpp>
#include <Reference.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Threads/FairQueue.hpp>
#include <Threads/Scheduler.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Time/Clock.hpp>
#include <Time/TimerDevice.hpp>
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
     * @brief The work of @ref EchoThread.
     */
    KeyboardEcho Echo(KernelKeyboard);

    /**
     * @brief The thread that shows on the console what is typed, at once even
     *        if other threads are busy.
     */
    Thread EchoThread("Keyboard echo", Echo, ThreadPriority::Input);

    /**
     * @brief The name that the archive with the first files has in the
     *        bootloader's configuration.
     */
    constexpr StringView BootFilesName = "Files";

    /**
     * @brief The name of the boot option with the path of the first program.
     */
    constexpr StringView FirstProgramOption = "FirstProgram";

    /**
     * @brief The files that the bootloader loaded together with the kernel.
     */
    TarFileSystem BootFiles;

    /**
     * @brief The name of each @ref MemoryZone, in order, for the report.
     */
    constexpr const char* ZoneNames[MemoryZoneCount] = {
      "DMA",
      "Normal",
      "HighMem"
    };

    /**
     * @brief Returns the name of a device's state, for the report.
     * @param state The state.
     * @return The name.
     */
    const char* GetStateName(DeviceState state) {
      switch (state) {
        case DeviceState::Stopped: {
          return "not started";
        }

        case DeviceState::Running: {
          return "running";
        }

        case DeviceState::Failed: {
          return "missing or broken";
        }
      }

      return "unknown";
    }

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
     * @brief How many times each thread of @ref CheckScheduler yields.
     */
    constexpr UInt32 SchedulerCheckRounds = 100;

    /**
     * @brief The work of the threads of @ref CheckScheduler, which yield and
     *        count how often they get the processor back.
     */
    class YieldingWork final : public IRunnable {
      public:
        /**
         * @brief The number of times the thread has yielded and continued.
         */
        UInt32 Rounds = 0;

        /**
         * @brief Yields @ref SchedulerCheckRounds times.
         */
        void Run() override {
          while (Rounds < SchedulerCheckRounds) {
            KernelScheduler.Yield();

            ++Rounds;
          }
        }
    };

    /**
     * @brief How long a thread of @ref CheckTimeSlices waits for the other, in
     *        milliseconds.
     * @details Far longer than a time slice.
     */
    constexpr UInt64 TimeSliceCheckLimit = 1000;

    /**
     * @brief The work both threads of @ref CheckTimeSlices share: each keeps
     *        the processor busy until the other has started too.
     */
    class BusyWork final : public IRunnable {
      public:
        /**
         * @brief Spins until two threads are here.
         * @details Panics after @ref TimeSliceCheckLimit.
         */
        void Run() override {
          UInt64 deadline =
            KernelClock.GetMilliseconds() + TimeSliceCheckLimit;

          AtomicAdd(StartedCount, 1, MemoryOrder::Relaxed);

          while (AtomicLoad(StartedCount, MemoryOrder::Relaxed) < 2) {
            if (KernelClock.GetMilliseconds() >= deadline) {
              Panic("Main: a busy thread kept the processor");
            } else {
              Arch::SpinWaitHint();
            }
          }
        }

      private:
        /**
         * @brief The number of threads that have started. Accessed atomically.
         */
        UInt32 StartedCount = 0;
    };

    /**
     * @brief The work of the urgent thread of @ref CheckPriorities, which only
     *        notes that it ran.
     */
    class UrgentWork final : public IRunnable {
      public:
        /**
         * @brief Whether the thread has run. Accessed atomically.
         */
        bool HasRun = false;

        /**
         * @brief Notes that the thread has run.
         */
        void Run() override {
          AtomicStore(HasRun, true, MemoryOrder::Release);
        }
    };

    /**
     * @brief How long each thread of @ref CheckUserSpaces runs, in
     *        milliseconds.
     * @details Long enough for each to lose the processor and get it back.
     */
    constexpr UInt64 UserSpaceCheckTime = 2 * FairQueue::TargetLatency;

    /**
     * @brief The work of a thread of @ref CheckUserSpaces, which keeps writing
     *        to the memory of its address space and reading it back.
     */
    class UserMemoryWork final : public IRunnable {
      public:
        /**
         * @brief Creates the work.
         * @param address The memory to use, one page.
         * @param value What to write to it, different for each thread.
         */
        UserMemoryWork(VirtualAddress address, UInt32 value)
          : Address(address), Value(value) {}

        /**
         * @brief Writes and reads for @ref UserSpaceCheckTime.
         * @details Panics if the memory does not start out as 0, or if it
         *          changes.
         */
        void Run() override {
          auto* memory = Address.ToPointer<volatile UInt32>();
          UInt64 end = KernelClock.GetMilliseconds() + UserSpaceCheckTime;

          if (*memory != 0) {
            Panic("Main: new user memory is not cleared");
          } else {
            *memory = Value;

            while (KernelClock.GetMilliseconds() < end) {
              if (*memory != Value) {
                Panic("Main: two address spaces share memory");
              }
            }
          }
        }

      private:
        /**
         * @brief The memory to use.
         */
        VirtualAddress Address;

        /**
         * @brief What to write to it.
         */
        UInt32 Value;
    };

    /**
     * @brief Starts the devices that show the kernel's text, and has the
     *        console write to them.
     */
    void StartOutputDevices() {
      OutputDevice* device = KernelDevices.FindFirst<OutputDevice>();

      while (device != nullptr) {
        if (device->Start()) {
          AddOutputSink(*device);
        }

        device = KernelDevices.FindNext(*device);
      }
    }

    /**
     * @brief Starts the devices with keys, and attaches them to
     *        @ref KernelKeyboard.
     * @return `false` if none of them works.
     */
    bool StartKeyboardDevices() {
      KeyboardDevice* device = KernelDevices.FindFirst<KeyboardDevice>();
      bool hasKeyboard = false;

      while (device != nullptr) {
        if (KernelKeyboard.Attach(*device)) {
          hasKeyboard = true;
        }

        device = KernelDevices.FindNext(*device);
      }

      return hasKeyboard;
    }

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
     * @brief Tells whether some physical memory can be reached through the
     *        direct map.
     * @param start The address of the first byte.
     * @param size The number of bytes.
     * @return `true` if all of it can.
     */
    bool IsDirectMapped(PhysicalAddress start, Size size) {
      UInt64 end = UInt64(start.GetValue()) + size;
      UInt64 directMapEnd =
        Arch::PhysicalMemory::GetDirectMapEnd().ToAddress().GetValue();

      return end <= directMapEnd;
    }

    /**
     * @brief Finds the bootloader's information about the machine.
     * @details Needs the direct map. Panics if the information is not inside
     *          it.
     * @param address The physical address of the Multiboot2 boot information.
     * @return The reader for it.
     */
    Multiboot2Information GetBootInformation(PhysicalAddress address) {
      if (!IsDirectMapped(address, PageSize)) {
        Panic("Main: the boot information is outside the direct map");
      } else {
        Multiboot2Information information(
          Arch::PhysicalMemory::ToVirtual(address).ToPointer<void>()
        );

        if (!IsDirectMapped(address, information.GetSize())) {
          Panic("Main: the boot information is outside the direct map");
        } else {
          return information;
        }
      }
    }

    /**
     * @brief Builds the boot memory map: the bootloader's map, with the kernel
     *        image, the boot information and the first files marked reserved.
     * @param address The physical address of the boot information.
     * @param information The boot information.
     * @param map The map to fill.
     */
    void ReadBootMemoryMap(
      PhysicalAddress address,
      const Multiboot2Information& information,
      BootMemoryMap& map
    ) {
      PhysicalAddress imageStart = PhysicalAddressOf(KernelImageStart);
      PhysicalAddress imageEnd = PhysicalAddressOf(KernelImageEnd);
      Result<Multiboot2Information::Module> files =
        information.FindModule(BootFilesName);

      information.ReadMemoryMap(map);
      map.Add(
        imageStart.GetValue(),
        imageEnd.GetValue() - imageStart.GetValue(),
        BootMemoryMap::RegionType::Reserved
      );
      map.Add(
        address.GetValue(),
        information.GetSize(),
        BootMemoryMap::RegionType::Reserved
      );

      if (files) {
        map.Add(
          files.GetValue().Start.GetValue(),
          files.GetValue().Length,
          BootMemoryMap::RegionType::Reserved
        );
      }
    }

    /**
     * @brief Makes the files that the bootloader loaded the start of
     *        @ref KernelFiles, and reports them.
     * @details Without usable ones, there are no files, and it only says why.
     * @param information The boot information.
     */
    void MountBootFiles(const Multiboot2Information& information) {
      Result<Multiboot2Information::Module> found =
        information.FindModule(BootFilesName);

      if (!found) {
        PrintLine("Files: the bootloader loaded none");
      } else if (
        !IsDirectMapped(found.GetValue().Start, found.GetValue().Length)
      ) {
        PrintLine("Files: the bootloader loaded them out of reach");
      } else {
        Size size = found.GetValue().Length;
        const void* archive =
          Arch::PhysicalMemory::ToVirtual(found.GetValue().Start)
            .ToPointer<void>();

        if (!BootFiles.Load(archive, size)) {
          PrintLine("Files: the archive from the bootloader can't be read");
        } else if (!KernelFiles.Mount("/", BootFiles)) {
          Panic("Main: the first files could not be mounted");
        } else {
          PrintLine(
            "Files: %zu from the bootloader, %zu KiB",
            BootFiles.GetFileCount(),
            size / 1024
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
     * @brief Checks that threads start, take turns, finish and give their
     *        stacks back.
     * @details Needs interrupts enabled. Panics on any mistake. Debug builds
     *          only; release builds leave it out.
     */
    [[maybe_unused]] void CheckScheduler() {
      Size areaBefore = KernelSpace.GetFreePageCount();

      {
        YieldingWork firstWork;
        YieldingWork secondWork;
        Thread first("Check 1", firstWork);
        Thread second("Check 2", secondWork);

        if (!KernelScheduler.Start(first) || !KernelScheduler.Start(second)) {
          Panic("Main: no memory for the scheduler check");
        } else {
          KernelScheduler.Join(first);
          KernelScheduler.Join(second);

          if (
            firstWork.Rounds != SchedulerCheckRounds ||
            secondWork.Rounds != SchedulerCheckRounds
          ) {
            Panic("Main: a thread did not finish its work");
          }
        }
      }

      if (KernelSpace.GetFreePageCount() != areaBefore) {
        Panic("Main: the scheduler check leaked a stack");
      }
    }

    /**
     * @brief Checks that a thread that never gives up the processor still
     *        shares it.
     * @details Needs interrupts enabled. Panics if it does not. Debug builds
     *          only; release builds leave it out.
     */
    [[maybe_unused]] void CheckTimeSlices() {
      BusyWork work;
      Thread first("Busy 1", work);
      Thread second("Busy 2", work);

      if (!KernelScheduler.Start(first) || !KernelScheduler.Start(second)) {
        Panic("Main: no memory for the time slice check");
      } else {
        KernelScheduler.Join(first);
        KernelScheduler.Join(second);
      }
    }

    /**
     * @brief Checks that a thread with a real-time priority takes the processor
     *        from the one that starts it.
     * @details Needs interrupts enabled. Panics if it does not. Debug builds
     *          only; release builds leave it out.
     */
    [[maybe_unused]] void CheckPriorities() {
      UrgentWork work;
      Thread urgent("Urgent", work, ThreadPriority::RealTime);

      if (!KernelScheduler.Start(urgent)) {
        Panic("Main: no memory for the priority check");
      } else if (!AtomicLoad(work.HasRun, MemoryOrder::Acquire)) {
        Panic("Main: an urgent thread had to wait");
      } else {
        KernelScheduler.Join(urgent);
      }
    }

    /**
     * @brief Counts the free pages of all zones, with none left in the page
     *        cache or kept for range records.
     * @return The number of free pages.
     */
    Size CountFreePages() {
      Size count = 0;

      KernelSpace.GetRecordCache().Reclaim();
      KernelPageCache.DrainAll();

      for (UInt32 zone = 0; zone < MemoryZoneCount; ++zone) {
        count +=
          KernelPageAllocator.GetFreePageCount(static_cast<MemoryZone>(zone));
      }

      return count;
    }

    /**
     * @brief Checks that two address spaces can use the same address for
     *        different memory, that they know what is read-only, and that they
     *        give everything back.
     * @details Needs interrupts enabled. Panics on any mistake. Debug builds
     *          only; release builds leave it out.
     */
    [[maybe_unused]] void CheckUserSpaces() {
      Size freeBefore = CountFreePages();

      {
        UserAddressSpace firstSpace;
        UserAddressSpace secondSpace;

        if (
          !firstSpace.Initialize(KernelSpace, KernelPageCache) ||
          !secondSpace.Initialize(KernelSpace, KernelPageCache)
        ) {
          Panic("Main: no memory for the address space check");
        } else {
          Result<VirtualAddress> first = firstSpace.Allocate(PageSize);
          Result<VirtualAddress> second = secondSpace.Allocate(PageSize);
          Result<VirtualAddress> readOnly = firstSpace.Allocate(PageSize);

          if (!first || !second || first.GetValue() != second.GetValue()) {
            Panic("Main: the address spaces differ");
          } else if (
            !readOnly ||
            !firstSpace.MakeReadOnly(readOnly.GetValue(), 1) ||
            !firstSpace.CanWrite(first.GetValue(), PageSize) ||
            firstSpace.CanWrite(readOnly.GetValue(), 1)
          ) {
            Panic("Main: the address space check found the wrong protection");
          } else {
            UserMemoryWork firstWork(first.GetValue(), 1);
            UserMemoryWork secondWork(second.GetValue(), 2);
            Thread firstThread("User 1", firstWork, firstSpace);
            Thread secondThread("User 2", secondWork, secondSpace);

            if (
              !KernelScheduler.Start(firstThread) ||
              !KernelScheduler.Start(secondThread)
            ) {
              Panic("Main: no memory for the address space check");
            } else {
              KernelScheduler.Join(firstThread);
              KernelScheduler.Join(secondThread);
            }
          }
        }
      }

      if (CountFreePages() != freeBefore) {
        Panic("Main: the address space check leaked memory");
      }
    }

    /**
     * @brief Writes the clock's time and the interrupt counts to the
     *        console.
     */
    void ReportClock() {
      Size handledCount = 0;

      for (UInt32 line = 0; line < KernelInterrupts.GetLineCount(); ++line) {
        handledCount += KernelInterrupts.GetHandledCount(line);
      }

      PrintLine(
        "Clock: %u Hz, %ju ms since the timer started",
        Clock::TickFrequency,
        KernelClock.GetMilliseconds()
      );
      PrintLine(
        "Interrupts: %zu handled, %zu unhandled, %zu spurious",
        handledCount,
        KernelInterrupts.GetUnhandledCount(),
        KernelInterrupts.GetSpuriousCount()
      );
    }

    /**
     * @brief Writes the machine's devices, and whether they work, to the
     *        console.
     */
    void ReportDevices() {
      const Device* device = KernelDevices.GetFirst();

      while (device != nullptr) {
        PrintLine(
          "Device: %s, %s",
          device->GetName(),
          GetStateName(device->GetState())
        );

        device = KernelDevices.GetNext(*device);
      }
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

    /**
     * @brief Gives a process the objects that every program starts with: the
     *        console, to write to, and all files, to read.
     * @details Panics if there is no memory for them.
     * @param process The process.
     * @return The handles, without one for the files if there are none.
     */
    StartingHandles AddStartingHandles(Process& process) {
      Result<Handle> console = process.GetHandles().Add(
        KernelConsoleStream,
        {
          .Write = true
        }
      );
      Result<Reference<KernelObject>> folder = KernelFiles.Open("/");
      Result<Handle> files = folder
        ? process.GetHandles().Add(
            *folder.GetValue().Get(),
            {
              .Read = true
            }
          )
        : Result<Handle>::Success(Handle::None);

      if (!console || !files) {
        Panic("Main: no memory for a program's handles");
      } else {
        return StartingHandles {
          .Console = console.GetValue(),
          .Files = files.GetValue()
        };
      }
    }

    /**
     * @brief Runs the program that the boot options name, and reports how it
     *        went.
     * @details Without that option or the program's file, only says so. Debug
     *          builds panic if the program is there but fails.
     * @param options The boot options.
     */
    void RunFirstProgram(const BootOptions& options) {
      Result<StringView> path = options.Find(FirstProgramOption);
      Result<INode*> file = path
        ? KernelFiles.Find(path.GetValue())
        : Result<INode*>::Failure(path.GetError());

      if (!path) {
        PrintLine("Programs: the boot options name no first one");
      } else if (!file) {
        PrintLine("Programs: the first one is not there");
      } else {
        Process process(path.GetValue());
        Result<void> loaded =
          process.Load(KernelSpace, KernelPageCache, *file.GetValue());
        Result<void> started = loaded
          ? process.Start(KernelScheduler, AddStartingHandles(process))
          : loaded;

        if (!started) {
          PrintLine(
            "Program \"%s\" can't be loaded (error %u)",
            process.GetName(),
            static_cast<UInt32>(started.GetError())
          );
        } else {
          process.Wait();
        }

        // The arch code has reported a fault already.
        if (process.GetState() == ProcessState::Exited) {
          PrintLine(
            "Program \"%s\" exited with code %u",
            process.GetName(),
            process.GetExitCode()
          );
        }

        if constexpr (IsDebugBuild) {
          if (
            process.GetState() != ProcessState::Exited ||
            process.GetExitCode() != 0
          ) {
            Panic("Main: the first program failed");
          }
        }
      }
    }

    /**
     * @brief Starts showing what is typed.
     * @details Without a keyboard, only says so.
     * @param hasKeyboard Whether there is one.
     */
    void StartKeyboardEcho(bool hasKeyboard) {
      if (!hasKeyboard) {
        PrintLine("Keyboard: not found");
      } else if (!KernelScheduler.Start(EchoThread)) {
        Panic("Main: no memory for the keyboard thread");
      } else {
        PrintLine("Keyboard: ready, type something");
      }
    }
  }

  /**
   * @brief The kernel's C++ entry point, called by the arch entry code.
   * @details
   *   Has the arch code list the machine's devices, and starts each when the
   *   part of the kernel that needs it is ready. First come the devices that
   *   show text, for the console. Then it brings up the direct map, the
   *   processor's exception handling, the interrupt controller, and memory
   *   management: the page allocator, page cache and heap, and the kernel's
   *   mapping area. Then it starts the scheduler, which makes this code the
   *   first thread, starts the clock, enables interrupts and starts the
   *   keyboard.
   *
   *   Reports the memory it found, the clock and the devices, mounts the files
   *   that the bootloader loaded, runs the first program, starts a thread that
   *   shows what is typed on the keyboard, then finishes this one. The
   *   processor goes on running whatever threads are ready, and halts between
   *   interrupts when there are none.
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
    Arch::AddDevices(KernelDevices);
    StartOutputDevices();

    if (bootloaderMagic != Multiboot2Information::BootloaderMagic) {
      Panic("Main: not started by a Multiboot2 bootloader");
    } else {
      PhysicalAddress informationAddress(bootInformation);
      BootMemoryMap map;

      Arch::PhysicalMemory::InitializeDirectMap();
      Arch::InitializeCPU();
      KernelInterrupts.Start(
        KernelDevices.GetRequired<InterruptControllerDevice>()
      );

      Multiboot2Information information =
        GetBootInformation(informationAddress);
      BootOptions options(information.GetOptions());

      ReadBootMemoryMap(informationAddress, information, map);
      InitializeMemory(map);

      if constexpr (IsDebugBuild) {
        CheckKernelPageTable();
        CheckKernelSpace();
      }

      KernelScheduler.Initialize(KernelSpace);
      KernelClock.Start(KernelDevices.GetRequired<TimerDevice>());

      Arch::EnableInterrupts();

      if constexpr (IsDebugBuild) {
        CheckClock();
        CheckScheduler();
        CheckTimeSlices();
        CheckPriorities();
        CheckUserSpaces();
      }

      bool hasKeyboard = StartKeyboardDevices();

      ReportMemory();
      ReportClock();
      ReportDevices();
      MountBootFiles(information);
      RunFirstProgram(options);
      StartKeyboardEcho(hasKeyboard);

      KernelScheduler.Exit();
    }
  }
}
