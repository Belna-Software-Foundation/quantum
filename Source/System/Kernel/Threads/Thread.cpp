/**
 * @file System/Kernel/Threads/Thread.cpp
 * @brief Implements a kernel thread: a piece of work with its own stack.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Atomic.hpp>
#include <Panic.hpp>
#include <Processes/Process.hpp>
#include <Threads/Thread.hpp>

namespace Kernel {
  Thread::Thread(
    const char* name,
    IRunnable& body,
    Process& process,
    ThreadPriority priority
  ) : Name(name),
      OwnPriority(priority),
      Priority(priority),
      Body(&body),
      Space(&process.GetMemory()),
      Program(&process) {}

  Thread::~Thread() {
    if (Owner != nullptr && !IsFinished()) {
      Panic("Thread: destroyed before it finished");
    }
  }

  Thread* Thread::GetCurrent() {
    return Arch::GetCurrentCPU().CurrentThread;
  }

  bool Thread::CanWait() {
    return Arch::AreInterruptsEnabled() && GetCurrent() != nullptr;
  }

  Scheduler& Thread::GetScheduler() const {
    if (Owner == nullptr) {
      Panic("Thread::GetScheduler: the thread was not started");
    } else {
      return *Owner;
    }
  }

  bool Thread::IsFinished() const {
    return AtomicLoad(Finished, MemoryOrder::Acquire);
  }

  bool Thread::IsStackOverflow(VirtualAddress address) const {
    return Stack.IsInGuardPage(address);
  }
}
