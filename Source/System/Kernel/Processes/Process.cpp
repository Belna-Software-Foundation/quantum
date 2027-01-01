/**
 * @file System/Kernel/Processes/Process.cpp
 * @brief Implements a process: a running program with its own memory and
 *        handles.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Panic.hpp>
#include <Processes/ELFImage.hpp>
#include <Processes/Process.hpp>
#include <Utility.hpp>

namespace Kernel {
  Process::Process(StringView name) : MainThread(Name, Entry, *this) {
    Size length = name.GetLength() < MaximumNameLength
      ? name.GetLength()
      : MaximumNameLength;

    CopyMemory(Name, name.GetData(), length);
  }

  Process* Process::GetCurrent() {
    const Thread* thread = Thread::GetCurrent();

    return thread == nullptr ? nullptr : thread->GetProcess();
  }

  Result<void> Process::Load(
    KernelAddressSpace& kernelSpace,
    PageCache& pageCache,
    INode& file
  ) {
    ELFImage image(file);
    Result<void> read = image.ReadHeaders();
    Result<void> initialized = read
      ? Memory.Initialize(kernelSpace, pageCache)
      : read;

    if (!initialized) {
      return initialized;
    } else {
      Result<VirtualAddress> entry = image.LoadInto(Memory);
      Result<VirtualAddress> stack = entry
        ? Memory.Allocate(StackSize)
        : entry;

      if (!stack) {
        return Result<void>::Failure(stack.GetError());
      } else {
        EntryPoint = entry.GetValue();
        StackTop = stack.GetValue() + StackSize;

        return Result<void>::Success();
      }
    }
  }

  Result<void> Process::Start(
    Scheduler& scheduler,
    StartingHandles handles
  ) {
    if (EntryPoint.IsNull()) {
      Panic("Process::Start: there is no program");
    } else {
      FirstHandles = handles;

      return scheduler.Start(MainThread);
    }
  }

  void Process::Wait() {
    MainThread.GetScheduler().Join(MainThread);
  }

  void Process::Exit(UInt32 code) {
    End(ProcessState::Exited, code);
  }

  void Process::EndAfterFault() {
    End(ProcessState::Faulted, 0);
  }

  void Process::End(ProcessState state, UInt32 code) {
    if (GetCurrent() != this) {
      Panic("Process: ended by a thread of another process");
    } else {
      State = state;
      ExitCode = code;

      MainThread.GetScheduler().Exit();
    }
  }

  void Process::ProgramEntry::Run() {
    Arch::EnterUserMode(
      Owner.EntryPoint,
      Owner.StackTop,
      static_cast<UInt32>(Owner.FirstHandles.Console),
      static_cast<UInt32>(Owner.FirstHandles.Files)
    );
  }
}
