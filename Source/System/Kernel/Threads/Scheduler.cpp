/**
 * @file System/Kernel/Threads/Scheduler.cpp
 * @brief Implements the scheduler, which decides which thread runs.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Panic.hpp>
#include <Sync/Atomic.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Threads/Scheduler.hpp>

namespace Kernel {
  Scheduler KernelScheduler;

  void Scheduler::Initialize(KernelAddressSpace& kernelSpace) {
    InterruptGuard guard;
    ProcessorThreads& processor = Processors.GetCurrent();

    if (DefaultSpace != nullptr) {
      Panic("Scheduler::Initialize: called twice");
    } else {
      DefaultSpace = &kernelSpace;

      if (!Prepare(IdleThread)) {
        Panic("Scheduler::Initialize: out of memory for the idle thread");
      } else {
        BootThread.Owner = this;
        processor.Idle = &IdleThread;
        Arch::GetCurrentCPU().CurrentThread = &BootThread;
      }
    }
  }

  Result<void> Scheduler::Start(Thread& thread) {
    Result<void> prepared = Prepare(thread);

    if (prepared) {
      SpinlockGuard guard(Lock);

      AddReady(thread);
    }

    return prepared;
  }

  void Scheduler::Yield() {
    RequireSwitchable();

    InterruptGuard guard;

    SwitchToNext();
  }

  void Scheduler::Join(Thread& thread) {
    Thread* current = Thread::GetCurrent();

    RequireSwitchable();

    if (thread.Owner != this || &thread == current) {
      Panic("Scheduler::Join: not a started thread, or the calling one");
    } else {
      InterruptGuard guard;

      Lock.Lock();

      if (thread.IsFinished()) {
        Lock.Unlock();
      } else if (thread.Joiner != nullptr) {
        Panic("Scheduler::Join: another thread is waiting for the thread");
      } else {
        thread.Joiner = current;

        SwitchTo(TakeNext());
      }
    }
  }

  void Scheduler::Exit() {
    RequireSwitchable();

    Arch::DisableInterrupts();
    Lock.Lock();

    Thread& current = *Thread::GetCurrent();

    Processors.GetCurrent().Exiting = &current;

    // The joiner can't run before the switch is complete and the thread is
    // marked finished, since the lock is held until then.
    if (current.Joiner != nullptr) {
      AddReady(*current.Joiner);
    }

    SwitchTo(TakeNext());

    Panic("Scheduler::Exit: a finished thread ran again");
  }

  void Scheduler::HandleTick() {
    ProcessorThreads& processor = Processors.GetCurrent();

    if (Thread::GetCurrent() == nullptr) {
      return;
    } else {
      if (processor.TicksUsed < TimeSlice) {
        ++processor.TicksUsed;
      }

      if (processor.TicksUsed == TimeSlice) {
        processor.SwitchRequested = true;
      }
    }
  }

  void Scheduler::HandleInterruptEnd() {
    if (Processors.GetCurrent().SwitchRequested) {
      SwitchToNext();
    }
  }

  void Scheduler::Block(Spinlock& lock) {
    // Take the scheduler's lock first: Unblock then can't make the thread
    // ready before the processor has left it.
    Lock.Lock();

    bool wereEnabled = lock.UnlockKeepingInterruptsDisabled();

    if (!wereEnabled) {
      Panic("Scheduler::Block: a thread waited inside another lock");
    } else {
      SwitchTo(TakeNext());

      Arch::EnableInterrupts();
      lock.Lock();
    }
  }

  void Scheduler::Unblock(Thread& thread) {
    SpinlockGuard guard(Lock);

    AddReady(thread);
  }

  void Scheduler::IdleLoop::Run() {
    for (;;) {
      Arch::WaitForInterrupt();
    }
  }

  Result<void> Scheduler::Prepare(Thread& thread) {
    if (DefaultSpace == nullptr) {
      Panic("Scheduler: used before Initialize");
    } else if (thread.Owner != nullptr) {
      Panic("Scheduler: the thread was started before");
    } else {
      Result<void> allocated = thread.Stack.Allocate(*DefaultSpace);

      if (allocated) {
        thread.Owner = this;
        thread.Context.Initialize(thread.Stack.GetTop(), RunThread, thread);
      }

      return allocated;
    }
  }

  void Scheduler::RequireSwitchable() {
    if (!Arch::AreInterruptsEnabled()) {
      Panic("Scheduler: a thread gave up the processor inside a lock");
    } else if (Thread::GetCurrent() == nullptr) {
      Panic("Scheduler: used before Initialize");
    }
  }

  void Scheduler::AddReady(Thread& thread) {
    ProcessorThreads& processor = Processors.GetCurrent();

    ReadyThreads.AddLast(thread);

    // The idle thread never yields. Only an interrupt handler can get here
    // while it runs, so the switch happens when the interrupt ends.
    if (Thread::GetCurrent() == processor.Idle) {
      processor.SwitchRequested = true;
    }
  }

  Thread& Scheduler::TakeNext() {
    Thread* next = ReadyThreads.GetFirst();

    if (next == nullptr) {
      return *Processors.GetCurrent().Idle;
    } else {
      ReadyThreads.Remove(*next);

      return *next;
    }
  }

  void Scheduler::SwitchToNext() {
    Lock.Lock();

    ProcessorThreads& processor = Processors.GetCurrent();
    Thread& current = *Thread::GetCurrent();

    processor.SwitchRequested = false;

    if (ReadyThreads.IsEmpty()) {
      Lock.Unlock();
    } else {
      Thread& next = TakeNext();

      if (&current != processor.Idle) {
        ReadyThreads.AddLast(current);
      }

      SwitchTo(next);
    }
  }

  void Scheduler::SwitchTo(Thread& next) {
    Thread& previous = *Thread::GetCurrent();
    AddressSpace& nextSpace = GetActiveSpace(next);

    // Activating it makes the processor forget the translations it has cached,
    // so only do it if it is another one.
    if (&nextSpace != &GetActiveSpace(previous)) {
      nextSpace.Activate();
    }

    Arch::GetCurrentCPU().CurrentThread = &next;
    Processors.GetCurrent().TicksUsed = 0;

    previous.Context.SwitchTo(next.Context);

    FinishSwitch();
  }

  AddressSpace& Scheduler::GetActiveSpace(const Thread& thread) const {
    return thread.Space != nullptr ? *thread.Space : *DefaultSpace;
  }

  void Scheduler::FinishSwitch() {
    ProcessorThreads& processor = Processors.GetCurrent();
    Thread* exiting = processor.Exiting;

    if (exiting != nullptr) {
      processor.Exiting = nullptr;

      // Its owner may destroy the thread from here on.
      AtomicStore(exiting->Finished, true, MemoryOrder::Release);
    }

    Lock.Unlock();
  }

  void Scheduler::RunThread(Thread& thread) {
    thread.Owner->FinishSwitch();

    Arch::EnableInterrupts();

    thread.Body->Run();
    thread.Owner->Exit();
  }
}
