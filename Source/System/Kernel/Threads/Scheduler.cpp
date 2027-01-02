/**
 * @file System/Kernel/Threads/Scheduler.cpp
 * @brief Implements the scheduler, which shares the processor between threads.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Atomic.hpp>
#include <Panic.hpp>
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
        processor.Timer.Start();
        Arch::GetCurrentCPU().CurrentThread = &BootThread;
      }
    }
  }

  Result<void> Scheduler::Start(Thread& thread) {
    Result<void> prepared = Prepare(thread);

    if (prepared) {
      SpinlockGuard guard(Lock);

      Ready.AddNew(thread);
      RequestSwitchTo(thread);
    }

    return prepared;
  }

  void Scheduler::Yield() {
    RequireSwitchable();

    InterruptGuard guard;

    Lock.Lock();

    if (Ready.IsEmpty()) {
      Lock.Unlock();
    } else {
      ChargeCurrent();
      Ready.AddYielding(*Thread::GetCurrent());

      SwitchTo(TakeNext());
    }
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

        ChargeCurrent();
        SwitchTo(TakeNext());
      }
    }
  }

  void Scheduler::Exit() {
    RequireSwitchable();

    Thread& current = *Thread::GetCurrent();

    if (!current.HeldMutexes.IsEmpty()) {
      Panic("Scheduler::Exit: the thread still holds a mutex");
    } else {
      Arch::DisableInterrupts();
      Lock.Lock();

      Processors.GetCurrent().Exiting = &current;

      ChargeCurrent();

      // The joiner can't run before the switch is complete and the thread is
      // marked finished, since the lock is held until then.
      if (current.Joiner != nullptr) {
        Ready.AddWoken(*current.Joiner);
      }

      SwitchTo(TakeNext());

      Panic("Scheduler::Exit: a finished thread ran again");
    }
  }

  void Scheduler::HandleTick() {
    ProcessorThreads& processor = Processors.GetCurrent();
    Thread* current = Thread::GetCurrent();

    if (current != nullptr) {
      SpinlockGuard guard(Lock);

      processor.Timer.HandleTick();

      // The idle thread has no turns: it runs until another thread is ready.
      if (current != processor.Idle) {
        ChargeCurrent();

        if (Ready.IsTurnOver(*current)) {
          Arch::GetCurrentCPU().SwitchRequested = true;
        }
      }
    }
  }

  void Scheduler::SwitchIfRequested() {
    const PerCPU& processor = Arch::GetCurrentCPU();

    if (processor.SwitchRequested) {
      processor.CurrentThread->GetScheduler().SwitchNow();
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
      ChargeCurrent();
      SwitchTo(TakeNext());

      Arch::EnableInterrupts();
      lock.Lock();
    }
  }

  void Scheduler::Unblock(Thread& thread) {
    SpinlockGuard guard(Lock);

    Ready.AddWoken(thread);
    RequestSwitchTo(thread);
  }

  void Scheduler::SetPriority(Thread& thread, ThreadPriority priority) {
    SpinlockGuard guard(Lock);

    Ready.SetPriority(thread, priority);

    if (thread.IsReady) {
      RequestSwitchTo(thread);
    }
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
    } else if (static_cast<Size>(thread.Priority) >= ThreadPriorityCount) {
      Panic("Scheduler: there is no such priority");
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

  void Scheduler::ChargeCurrent() {
    ProcessorThreads& processor = Processors.GetCurrent();
    Thread& current = *Thread::GetCurrent();
    UInt32 time = processor.Timer.Restart();

    if (&current != processor.Idle) {
      Ready.CountTime(current, time);
    }
  }

  void Scheduler::SwitchNow() {
    Lock.Lock();

    if (Ready.IsEmpty()) {
      Arch::GetCurrentCPU().SwitchRequested = false;

      Lock.Unlock();
    } else {
      Thread& current = *Thread::GetCurrent();

      ChargeCurrent();

      if (&current != Processors.GetCurrent().Idle) {
        Ready.AddInterrupted(current);
      }

      SwitchTo(TakeNext());
    }
  }

  void Scheduler::RequestSwitchTo(const Thread& thread) {
    const Thread* current = Thread::GetCurrent();

    // To compare the two, the current thread's time must be up to date.
    ChargeCurrent();

    if (
      current == Processors.GetCurrent().Idle ||
      ReadyQueue::IsMoreUrgent(thread, *current)
    ) {
      Arch::GetCurrentCPU().SwitchRequested = true;
    }
  }

  Thread& Scheduler::TakeNext() {
    Thread* next = Ready.TakeNext();

    // Whichever thread the switch was for, this is the most urgent one.
    Arch::GetCurrentCPU().SwitchRequested = false;

    return next != nullptr ? *next : *Processors.GetCurrent().Idle;
  }

  void Scheduler::SwitchTo(Thread& next) {
    Thread& previous = *Thread::GetCurrent();
    AddressSpace& nextSpace = GetActiveSpace(next);

    if (&next == &previous) {
      Lock.Unlock();
    } else {
      // Activating it makes the processor forget the translations it has
      // cached, so only do it if it is another one.
      if (&nextSpace != &GetActiveSpace(previous)) {
        nextSpace.Activate();
      }

      Arch::GetCurrentCPU().CurrentThread = &next;

      previous.Context.SwitchTo(next.Context);

      FinishSwitch();
    }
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
