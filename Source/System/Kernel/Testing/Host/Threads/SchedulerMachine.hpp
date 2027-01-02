/**
 * @file System/Kernel/Testing/Host/Threads/SchedulerMachine.hpp
 * @brief Implements a fake machine with a @ref Kernel::Scheduler.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <new>
#include <utility>

#include <Arch.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeCPU.hpp>
#include <Testing/Host/Memory/KernelSpaceMachine.hpp>
#include <Threads/IRunnable.hpp>
#include <Threads/RunTimer.hpp>
#include <Threads/Scheduler.hpp>

namespace Kernel::Testing {
  /**
   * @brief A fake machine with a scheduler.
   * @details
   *   The scheduler is never destroyed, as in the kernel: its boot and idle
   *   threads never finish. Code takes no time here, except for what a test
   *   lets pass.
   */
  struct SchedulerMachine {
      /**
       * @brief The speed of the fake processor: 1 GHz, with a tick each
       *        millisecond.
       */
      static constexpr UInt64 CyclesPerPart =
        1'000'000 / RunTimer::PartsPerTick;

      /**
       * @brief The time since the last tick, in parts of a tick.
       */
      UInt32 PartsSinceTick = 0;

      /**
       * @brief What else happens in the timer interrupt, if a test set
       *        anything.
       */
      std::function<void()> TickAction;

      /**
       * @brief The machine's memory, which stacks come from.
       */
      KernelSpaceMachine Memory;

      /**
       * @brief Storage for @ref Threads.
       */
      alignas(Scheduler) std::byte Storage[sizeof(Scheduler)];

      /**
       * @brief The scheduler under test.
       */
      Scheduler& Threads = *new (Storage) Scheduler;

      /**
       * @brief Creates the machine, with 64 MiB of RAM and interrupts enabled.
       * @param directMapBytes Where the direct map ends, in bytes; see
       *                       @ref KernelSpaceMachine.
       */
      explicit SchedulerMachine(UInt64 directMapBytes = 0)
        : Memory(64 * MiB, directMapBytes) {
        Arch::EnableInterrupts();
      }

      /**
       * @brief Leaves the fake processor without threads or interrupts.
       */
      ~SchedulerMachine() {
        Arch::GetCurrentCPU().CurrentThread = nullptr;
        Arch::GetCurrentCPU().SwitchRequested = false;

        SetFakeWaitAction({});
        Arch::EnableInterrupts();
      }

      SchedulerMachine(const SchedulerMachine&) = delete;
      SchedulerMachine& operator=(const SchedulerMachine&) = delete;

      /**
       * @brief Makes the calling code the boot thread.
       */
      void Boot() {
        Threads.Initialize(Memory.Space);
      }

      /**
       * @brief Starts several threads, none of which runs before all of them
       *        are ready, however urgent it is.
       * @details Returns when those that are more urgent than the calling
       *          thread have run.
       * @param threads The threads.
       */
      void StartTogether(std::initializer_list<Thread*> threads) {
        InterruptGuard guard;

        for (Thread* thread : threads) {
          Assert(Threads.Start(*thread).HasValue());
        }

        Scheduler::SwitchIfRequested();
      }

      /**
       * @brief Runs a function as the arch code runs an interrupt handler.
       * @param handler The function.
       */
      void Interrupt(const std::function<void()>& handler) {
        Arch::DisableInterrupts();

        handler();

        Scheduler::SwitchIfRequested();
        Arch::EnableInterrupts();
      }

      /**
       * @brief Lets the time until the next tick pass, and counts the tick
       *        against the running thread. For interrupt handlers.
       */
      void CountTick() {
        AdvanceFakeCycles(
          (RunTimer::PartsPerTick - PartsSinceTick) * CyclesPerPart
        );

        PartsSinceTick = 0;

        Threads.HandleTick();
      }

      /**
       * @brief Lets the time until the next tick pass, and runs the timer
       *        interrupt.
       */
      void Tick() {
        Interrupt([this] {
          CountTick();

          if (TickAction) {
            TickAction();
          }
        });
      }

      /**
       * @brief Lets the calling thread use the processor for some time, with a
       *        timer interrupt at each tick.
       * @param parts The time, in parts of a tick.
       */
      void Work(UInt32 parts) {
        while (parts > 0) {
          UInt32 untilTick = RunTimer::PartsPerTick - PartsSinceTick;

          if (parts < untilTick) {
            AdvanceFakeCycles(parts * CyclesPerPart);

            PartsSinceTick += parts;
            parts = 0;
          } else {
            parts -= untilTick;

            Tick();
          }
        }
      }

      /**
       * @brief Sets the interrupt that arrives each time the idle thread waits
       *        for one.
       * @param handler The interrupt's handler.
       */
      void SetIdleInterrupt(std::function<void()> handler) {
        SetFakeWaitAction([this, handler = std::move(handler)] {
          Interrupt(handler);
        });
      }
  };

  /**
   * @brief Work that calls a function.
   */
  class FunctionWork final : public IRunnable {
    public:
      /**
       * @brief Creates the work.
       * @param function The function to call.
       */
      explicit FunctionWork(std::function<void()> function)
        : Function(std::move(function)) {}

      /**
       * @brief Calls the function.
       */
      void Run() override {
        Function();
      }

    private:
      /**
       * @brief The function to call.
       */
      std::function<void()> Function;
  };
}
