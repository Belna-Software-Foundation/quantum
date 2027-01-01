/**
 * @file System/Kernel/Threads/Scheduler.hpp
 * @brief Declares the scheduler, which decides which thread runs.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <CPU/CPULocal.hpp>
#include <LinkedList.hpp>
#include <Memory/KernelAddressSpace.hpp>
#include <Result.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/IRunnable.hpp>
#include <Threads/Thread.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Shares the processor between threads.
   * @details
   *   Threads that are ready to run wait in one queue and take turns in order.
   *   A thread keeps the processor until it calls @ref Yield, waits for
   *   something or finishes, or until it has run for @ref TimeSlice ticks and
   *   another thread is ready. When no thread is ready, the idle thread halts
   *   the processor until an interrupt makes one ready.
   *
   *   So a thread can lose the processor between any two instructions, except
   *   while interrupts are disabled. Data that threads share needs a lock: a
   *   @ref Spinlock, which disables them, or a @ref Mutex, which does not.
   *
   *   An interrupt handler never switches threads itself. The interrupt
   *   controller would not hear that the interrupt was handled until the
   *   interrupted thread ran again, and would hold back further interrupts
   *   until then. Instead, a switch is requested, and @ref HandleInterruptEnd
   *   makes it once the interrupt is acknowledged.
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
       * @brief The clock ticks a thread may run for while others are ready.
       * @details The first of them is usually partly over when the thread gets
       *          the processor.
       */
      static constexpr UInt32 TimeSlice = 10;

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
       *   The thread runs when its turn comes, not right away. Interrupt
       *   handlers may call this. Panics if the thread was started before.
       * @param thread The thread, which must not be destroyed until it is
       *               finished; see @ref Join.
       * @return
       *   Success, or @ref Error::OutOfMemory if there is no memory for the
       *   stack. The thread is then still not started.
       */
      [[nodiscard]] Result<void> Start(Thread& thread);

      /**
       * @brief Lets the other ready threads run before this one continues.
       * @details
       *   Returns at once if no other thread is ready. Panics if interrupts
       *   are disabled, since the caller then holds a @ref Spinlock or is
       *   itself an interrupt handler.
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
       *   as @ref Yield does.
       */
      [[noreturn]] void Exit();

      /**
       * @brief Counts a clock tick against the running thread's time slice.
       * @details
       *   The clock's interrupt handler calls this, with interrupts disabled.
       *   Once the time slice is used up, every tick requests a switch, which
       *   @ref HandleInterruptEnd makes if another thread is ready. Does
       *   nothing before @ref Initialize.
       */
      void HandleTick();

      /**
       * @brief Switches threads if the interrupt that just ended asked for it.
       * @details
       *   The arch interrupt code calls this last, after it has told the
       *   interrupt controller that the interrupt is handled, with interrupts
       *   still disabled. If it switches, it returns when the interrupted
       *   thread runs again.
       */
      void HandleInterruptEnd();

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
           *        @ref ReadyThreads.
           */
          Thread* Idle = nullptr;

          /**
           * @brief The thread that finished with the switch in progress, or
           *        `nullptr` if it did not finish.
           */
          Thread* Exiting = nullptr;

          /**
           * @brief Whether to switch threads when the current interrupt ends.
           */
          bool SwitchRequested = false;

          /**
           * @brief The ticks of its time slice the running thread has used, at
           *        most @ref TimeSlice.
           */
          UInt32 TicksUsed = 0;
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
      Thread IdleThread {"Idle", IdleBody};

      /**
       * @brief The threads that are ready to run, the next one first.
       */
      LinkedList<Thread> ReadyThreads;

      /**
       * @brief Each processor's threads.
       * @details Not locked: only its own processor uses each copy, with
       *          interrupts disabled.
       */
      CPULocal<ProcessorThreads> Processors;

      /**
       * @brief Guards @ref ReadyThreads, and is held across every switch.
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
       * @brief Puts a thread at the back of the queue of ready threads, and
       *        requests a switch to it if the processor is idle.
       * @details @ref Lock must be held.
       * @param thread The thread.
       */
      void AddReady(Thread& thread);

      /**
       * @brief Takes the thread to run when the current one stops running.
       * @details @ref Lock must be held.
       * @return The first ready thread, now off the queue, or the idle thread.
       */
      [[nodiscard]] Thread& TakeNext();

      /**
       * @brief Switches to the next ready thread, if there is one, and puts
       *        the current one at the back of the queue.
       * @details Interrupts must be disabled, and @ref Lock free.
       */
      void SwitchToNext();

      /**
       * @brief Switches this processor to another thread.
       * @details Interrupts must be disabled, and @ref Lock held. Returns, with
       *          the lock released, when the current thread runs again.
       * @param next The thread to run.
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
