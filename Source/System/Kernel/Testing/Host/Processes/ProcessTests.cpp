/**
 * @file System/Kernel/Testing/Host/Processes/ProcessTests.cpp
 * @brief Implements tests for the @ref Kernel::Process.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>
#include <vector>

#include <Arch.hpp>
#include <Processes/Process.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>
#include <Testing/Host/Processes/ProcessMachine.hpp>
#include <Threads/FairQueue.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(ProcessRunsItsProgram) {
  ProcessMachine machine;
  Size freeBefore = machine.Memory.FreePages();

  {
    Process process("Test");
    bool codeIsThere = false;
    bool stackIsThere = false;
    Process* current = nullptr;
    UInt32 passedConsole = 0;
    UInt32 passedFiles = 0;

    machine.Run(
      process,
      {static_cast<Handle>(77), static_cast<Handle>(78)},
      [&](
        VirtualAddress entry,
        VirtualAddress stackTop,
        UInt32 console,
        UInt32 files
      ) {
        const auto* code = entry.ToPointer<UInt8>();
        auto* stack = stackTop.ToPointer<UInt8>();

        codeIsThere = code[0] == 1 && code[4] == 5 && code[5] == 0;
        stack[-1] = 9;
        stack[-static_cast<int>(Process::StackSize)] = 8;
        stackIsThere = stackTop.IsAligned(16) && stack[-1] == 9;
        current = Process::GetCurrent();
        passedConsole = console;
        passedFiles = files;

        Process::GetCurrent()->Exit(42);
      }
    );

    Expect(codeIsThere);
    Expect(stackIsThere);
    Expect(current == &process);
    Expect(passedConsole == 77);
    Expect(passedFiles == 78);
    Expect(process.GetState() == ProcessState::Exited);
    Expect(process.GetExitCode() == 42);
    Expect(Process::GetCurrent() == nullptr);
  }

  Expect(machine.Memory.FreePages() == freeBefore);

  machine.Memory.Verify();
}

TEST(ProcessTellsAFaultFromAnExit) {
  ProcessMachine machine;
  Process process("Test");

  machine.Run(
    process,
    {},
    [&](VirtualAddress, VirtualAddress, UInt32, UInt32) {
      Expect(process.GetState() == ProcessState::Active);

      process.EndAfterFault();
    }
  );

  Expect(process.GetState() == ProcessState::Faulted);
  Expect(process.GetExitCode() == 0);
}

TEST(ProcessesRunSideBySide) {
  ProcessMachine machine;
  Process first("First");
  Process second("Second");

  // Both write to the same address and lose the processor again and again.
  SetFakeProgram(
    [&](VirtualAddress, VirtualAddress stackTop, UInt32 argument, UInt32) {
      auto* value = (stackTop - 16).ToPointer<volatile UInt32>();

      *value = argument;

      for (UInt32 tick = 0; tick < 20 * FairQueue::TargetLatency; ++tick) {
        machine.Tick();

        Expect(*value == argument);
      }

      Process::GetCurrent()->Exit(*value);
    }
  );

  Assert(machine.Load(first).HasValue());
  Assert(machine.Load(second).HasValue());
  Assert(first.Start(machine.Threads, {static_cast<Handle>(1)}).HasValue());
  Assert(second.Start(machine.Threads, {static_cast<Handle>(2)}).HasValue());

  second.Wait();
  first.Wait();

  Expect(first.GetExitCode() == 1);
  Expect(second.GetExitCode() == 2);
}

TEST(ProcessFailsCleanlyWithoutMemory) {
  ProcessMachine machine;
  Size freeBefore = machine.Memory.FreePages();
  std::vector<Page*> taken = AllocateEverything(machine.Memory.Allocator);

  {
    Process process("Test");

    Expect(machine.Load(process).GetError() == Error::OutOfMemory);
  }

  Expect(machine.Memory.FreePages() == 0);

  FreeAll(machine.Memory.Allocator, taken);

  Expect(machine.Memory.FreePages() == freeBefore);
}

TEST(ProcessKeepsItsOwnCopyOfItsName) {
  std::string text = "/Programs/Hello and more";
  std::string longText(Process::MaximumNameLength + 10, 'a');
  Process process(StringView(text.data(), 15));
  Process longNamed(StringView(longText.data(), longText.size()));

  text.assign(text.size(), 'x');

  Expect(process.GetName() == std::string("/Programs/Hello"));
  Expect(
    longNamed.GetName() == std::string(Process::MaximumNameLength, 'a')
  );
}

TEST(ProcessPanicsOnMisuse) {
  ProcessMachine machine;
  Process process("Test");

  ExpectPanic(static_cast<void>(process.Start(machine.Threads, {})));
  ExpectPanic(process.Exit(0));
}

TEST(ProcessRefusesFilesThatAreNoProgram) {
  ProcessMachine machine;
  Size freeBefore = machine.Memory.FreePages();

  {
    Process process("Test");
    MemoryFile text({'t', 'e', 'x', 't'});

    Expect(
      process.Load(machine.Memory.Space, machine.Memory.Cache, text)
        .GetError() == Error::InvalidArgument
    );
    ExpectPanic(static_cast<void>(process.Start(machine.Threads, {})));
  }

  Expect(machine.Memory.FreePages() == freeBefore);
}
