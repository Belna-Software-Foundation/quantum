/**
 * @file System/Kernel/Threads/Scheduler.hpp
 * @brief Declares the scheduler, which shares the processor between threads.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <CPU/CPULocal.hpp>
#include <Memory/KernelAddressSpace.hpp>
#include <Result.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/IRunnable.hpp>
#include <Threads/ReadyQueue.hpp>
#include <Threads/RunTimer.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Shares the processor between threads.
   * @details
   *   Threads that are ready to run wait in a @ref ReadyQueue, which decides by
   *   their @ref ThreadPriority which one comes next and how long its turn is.
   *   A thread keeps the processor until it calls @ref Yield, waits for
   *   something or finishes, until its turn is over and another thread is
   *   ready, or until a more urgent thread becomes ready. When no thread is
   *   ready, the idle thread halts the processor until an interrupt makes one
   *   ready.
   *
   *   So a thread can lose the processor between any two instructions, except
   *   while interrupts are disabled. Data that threads share needs a lock: a
   *   @ref Spinlock, which disables them, or a @ref Mutex, which does not.
   *
   *   Nothing switches threads right when a more urgent one becomes ready,
   *   since whoever woke it holds a @ref Spinlock or is an interrupt handler.
   *   Instead, a switch is requested, and @ref SwitchIfRequested makes it at
   *   the first moment that is safe. For a lock, that is when it is released.
   *   For an interrupt, it is when the interrupt is acknowledged: otherwise,
   *   the interrupt controller would hold back further ones until the
   *   interrupted thread ran again.
   *
   *   @ref Lock is held across every switch: the thread that leaves the
   *   processor takes it, and the thread that comes next releases it. Nothing
   *   can therefore run a thread, or free its stack, before the processor has
   *   left that stack.
   *
   *   A switch also makes the next thread's address space the active one. That
   *   does not disturb the switch, since the kernel's addresses, all stacks
   *   included, are the same in every address space.
   *
   *   Only the boot processor runs threads so far.
   */
  class Scheduler {
    public:
      /**
       * @brief Starts scheduling on this processor.
       * @details
       *   The code that calls this becomes the first thread, named "Boot", on
       *   the stack it is already using. Call once, after memory management is
       *   up. Panics if there is not enough memory for the idle thread.
       * @param kernelSpace The kernel's address space. Threads' stacks are
       *                    allocated from it, and it is active already.
       */
      void Initialize(KernelAddressSpace& kernelSpace);

      /**
       * @brief Gives a new thread a stack and lets it run.
       * @details
       *   The thread runs when its turn comes. If it is more urgent than the
       *   calling thread, that is right away, unless the caller holds a
       *   @ref Spinlock. Interrupt handlers may call this. Panics if the thread
       *   was started before, or if its priority is not a valid one.
       * @param thread The thread, which must not be destroyed until it is
       *               finished; see @ref Join.
       * @return
       *   Success, or @ref Error::OutOfMemory if there is no memory for the
       *   stack. The thread is then still not started.
       */
      [[nodiscard]] Result<void> Start(Thread& thread);

      /**
       * @brief Lets other ready threads run before this one continues.
       * @details
       *   At least one of them does, unless this thread is in the real-time
       *   band and all of them have a lower priority. Returns at once if no
       *   other thread is ready. Panics if interrupts are disabled, since the
       *   caller then holds a @ref Spinlock or is itself an interrupt handler.
       */
      void Yield();

      /**
       * @brief Waits until a thread is finished.
       * @details
       *   Other threads run meanwhile. Returns at once if the thread is
       *   finished already. Panics if interrupts are disabled, as @ref Yield
       *   does, if the thread was not started here or is the calling thread, or
       *   if another thread is waiting for it already.
       * @param thread The thread. Its owner may destroy it afterwards.
       */
      void Join(Thread& thread);

      /**
       * @brief Finishes the calling thread.
       * @details
       *   A thread whose work returns does this by itself. Objects on the
       *   thread's stack are not destroyed. Panics if interrupts are disabled,
       *   as @ref Yield does, or if the thread holds a @ref Mutex.
       */
      [[noreturn]] void Exit();

      /**
       * @brief Counts a clock tick against the running thread.
       * @details
       *   The clock's interrupt handler calls this, with interrupts disabled.
       *   Once the thread's turn is over, every tick requests a switch, which
       *   @ref SwitchIfRequested makes if another thread is ready. Does nothing
       *   before @ref Initialize.
       */
      void HandleTick();

      /**
       * @brief Switches threads if the running one should make way.
       * @details
       *   Call with interrupts disabled and no lock held. The code that handles
       *   interrupts does so last, after it has told the interrupt controller
       *   that the interrupt is handled. A @ref Spinlock does so when it is
       *   released, if that enables interrupts again. If this switches, it
       *   returns when the calling thread runs again. Does nothing before
       *   @ref Initialize.
       */
      static void SwitchIfRequested();

      /**
       * @brief Stops running the calling thread until @ref Unblock.
       * @details
       *   For building ways to wait; other code uses a @ref WaitQueue. Panics
       *   if interrupts were disabled before the caller took `lock`, since it
       *   then holds another lock or is an interrupt handler.
       * @param lock
       *   A lock the caller holds, and that whoever calls @ref Unblock takes
       *   first. It is released once the thread can be unblocked, and held
       *   again on return.
       */
      void Block(Spinlock& lock);

      /**
       * @brief Makes a thread that called @ref Block ready to run.
       * @details Interrupt handlers may call this.
       * @param thread The thread, which must be blocked.
       */
      void Unblock(Thread& thread);

      /**
       * @brief Changes how important a thread is now.
       * @details
       *   For locks, through which a thread lends its priority to the one it
       *   waits for. If the thread is ready and now more urgent than the
       *   running one, it takes the processor.
       * @param thread The thread, which was started and has not finished.
       * @param priority The new priority.
       */
      void SetPriority(Thread& thread, ThreadPriority priority);

    private:
      /**
       * @brief What a processor does when no thread is ready.
       */
      class IdleLoop final : public IRunnable {
        public:
          /**
           * @brief Halts between interrupts, forever.
           */
          void Run() override;
      };

      /**
       * @brief The threads of one processor.
       */
      struct ProcessorThreads {
          /**
           * @brief The thread that runs when no other is ready. It is never in
           *        @ref Ready.
           */
          Thread* Idle = nullptr;

          /**
           * @brief The thread that finished with the switch in progress, or
           *        `nullptr` if it did not finish.
           */
          Thread* Exiting = nullptr;

          /**
           * @brief Measures how long the running thread has run.
           */
          RunTimer Timer;
      };

      /**
       * @brief The kernel's address space: where threads' stacks are, and what
       *        is active for threads that have no other.
       */
      KernelAddressSpace* DefaultSpace = nullptr;

      /**
       * @brief The thread that booted the kernel.
       */
      Thread BootThread {"Boot"};

      /**
       * @brief The work of @ref IdleThread.
       */
      IdleLoop IdleBody;

      /**
       * @brief The boot processor's idle thread.
       */
      Thread IdleThread {"Idle", IdleBody, ThreadPriority::Idle};

      /**
       * @brief The threads that are ready to run.
       */
      ReadyQueue Ready;

      /**
       * @brief Each processor's threads.
       * @details Not locked: only its own processor uses each copy, with
       *          interrupts disabled.
       */
      CPULocal<ProcessorThreads> Processors;

      /**
       * @brief Guards @ref Ready, and is held across every switch.
       * @details Interrupts are always disabled before it is taken for a
       *          switch, so releasing it on another thread does not enable
       *          them.
       */
      Spinlock Lock;

      /**
       * @brief Allocates a thread's stack and makes the thread start in
       *        @ref RunThread.
       * @details Panics if the thread was started before.
       * @param thread The thread.
       * @return Success, or @ref Error::OutOfMemory.
       */
      [[nodiscard]] Result<void> Prepare(Thread& thread);

      /**
       * @brief Panics unless the calling thread may give up the processor now.
       */
      static void RequireSwitchable();

      /**
       * @brief Counts the time since the last call against the calling thread.
       * @details @ref Lock must be held, and the thread not be in @ref Ready.
       *          The idle thread's time is not counted.
       */
      void ChargeCurrent();

      /**
       * @brief Makes way for another thread, if one is ready.
       * @details Interrupts must be disabled. Returns when the calling thread
       *          runs again.
       */
      void SwitchNow();

      /**
       * @brief Requests a switch if a thread that became ready should not wait
       *        until the running one's turn is over.
       * @details @ref Lock must be held.
       * @param thread The thread, which is in @ref Ready.
       */
      void RequestSwitchTo(const Thread& thread);

      /**
       * @brief Takes the thread to run when the current one stops running.
       * @details @ref Lock must be held.
       * @return The thread that @ref Ready chooses, or the idle thread if none
       *         is ready.
       */
      [[nodiscard]] Thread& TakeNext();

      /**
       * @brief Switches this processor to another thread.
       * @details Interrupts must be disabled, and @ref Lock held. Returns, with
       *          the lock released, when the current thread runs again.
       * @param next The thread to run. If it is the current one, this only
       *             releases the lock.
       */
      void SwitchTo(Thread& next);

      /**
       * @brief Returns the address space that is active while a thread runs.
       * @param thread The thread.
       * @return Its own, or @ref DefaultSpace if it has none.
       */
      [[nodiscard]] AddressSpace& GetActiveSpace(const Thread& thread) const;

      /**
       * @brief Completes the switch that brought the processor to the calling
       *        thread, and releases @ref Lock.
       */
      void FinishSwitch();

      /**
       * @brief Runs a thread from start to finish; where every new thread
       *        begins.
       * @param thread The thread, which is the current one.
       */
      static void RunThread(Thread& thread);
  };

  /**
   * @brief The kernel's scheduler.
   * @details Constant initialized: no constructor runs for globals. Not usable
   *          until @ref Scheduler::Initialize has run.
   */
  extern Scheduler KernelScheduler;
}
