/**
 * @file System/Kernel/Testing/Host/Threads/SchedulerMachine.hpp
 * @brief Implements a fake machine with a @ref Kernel::Scheduler.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <cstddef>
#include <functional>
#include <new>
#include <utility>

#include <Arch.hpp>
#include <Testing/Host/Fakes/FakeCPU.hpp>
#include <Testing/Host/Memory/KernelSpaceMachine.hpp>
#include <Threads/IRunnable.hpp>
#include <Threads/Scheduler.hpp>

namespace Kernel::Testing {
  /**
   * @brief A fake machine with a scheduler.
   * @details The scheduler is never destroyed, as in the kernel: its boot and
   *          idle threads never finish.
   */
  struct SchedulerMachine {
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
       * @brief Runs a function as the arch code runs an interrupt handler.
       * @param handler The function.
       */
      void Interrupt(const std::function<void()>& handler) {
        Arch::DisableInterrupts();

        handler();

        Threads.HandleInterruptEnd();
        Arch::EnableInterrupts();
      }

      /**
       * @brief Runs a timer interrupt that only counts against the running
       *        thread's time slice.
       */
      void Tick() {
        Interrupt([this] {
          Threads.HandleTick();
        });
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
