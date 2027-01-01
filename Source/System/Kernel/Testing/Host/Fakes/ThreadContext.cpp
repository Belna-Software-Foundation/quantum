/**
 * @file System/Kernel/Testing/Host/Fakes/ThreadContext.cpp
 * @brief Implements the host fake of the arch thread context, switching between
 *        host contexts within one host thread.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <cstddef>
#include <memory>
#include <ucontext.h>
#include <vector>

#include <Arch/x86/Threads/ThreadContext.hpp>
#include <Panic.hpp>

#if __has_feature(address_sanitizer)
#include <sanitizer/common_interface_defs.h>
#endif

#if __has_feature(thread_sanitizer)
#include <sanitizer/tsan_interface.h>
#endif

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The size of a fake thread's stack, in bytes.
     * @details The kernel's own stacks are too small for the host's library
     *          and the sanitizers, so the fake doesn't run on them.
     */
    constexpr std::size_t FiberStackSize = 256 * 1024;

    /**
     * @brief What a @ref ThreadContext saves on the host.
     */
    struct Fiber {
        /**
         * @brief The saved host registers.
         */
        ucontext_t Registers = {};

        /**
         * @brief The stack's memory, unless the code was running already.
         */
        std::unique_ptr<std::byte[]> Stack;

        /**
         * @brief The stack's lowest address, for AddressSanitizer.
         */
        const void* StackStart = nullptr;

        /**
         * @brief The stack's size, for AddressSanitizer.
         */
        std::size_t StackSize = 0;

        /**
         * @brief AddressSanitizer's own state for the stack.
         */
        void* AddressSanitizerStack = nullptr;

        /**
         * @brief ThreadSanitizer's own state for the fiber.
         */
        void* ThreadSanitizerFiber = nullptr;

        /**
         * @brief The function the fiber begins in.
         */
        ThreadContext::EntryFunction Entry = nullptr;

        /**
         * @brief The argument of @ref Entry.
         */
        Thread* Argument = nullptr;
    };

    /**
     * @brief Every fiber of this host thread, kept until it ends.
     */
    thread_local std::vector<std::unique_ptr<Fiber>> Fibers;

    /**
     * @brief The fiber the last switch left.
     */
    thread_local Fiber* PreviousFiber = nullptr;

    /**
     * @brief The fiber the last switch went to.
     */
    thread_local Fiber* CurrentFiber = nullptr;

    /**
     * @brief Creates a fiber.
     * @return The fiber.
     */
    Fiber& CreateFiber() {
      Fibers.push_back(std::make_unique<Fiber>());

      return *Fibers.back();
    }

    /**
     * @brief Tells the sanitizers that a switch is about to happen.
     * @param from The running fiber.
     * @param to The fiber to switch to.
     */
    void BeginSwitch(
      [[maybe_unused]] Fiber& from,
      [[maybe_unused]] Fiber& to
    ) {
      #if __has_feature(address_sanitizer)
      __sanitizer_start_switch_fiber(
        &from.AddressSanitizerStack,
        to.StackStart,
        to.StackSize
      );
      #endif

      #if __has_feature(thread_sanitizer)
      from.ThreadSanitizerFiber = __tsan_get_current_fiber();
      __tsan_switch_to_fiber(to.ThreadSanitizerFiber, 0);
      #endif
    }

    /**
     * @brief Tells the sanitizers that a switch to @ref CurrentFiber is
     *        complete.
     */
    void EndSwitch() {
      #if __has_feature(address_sanitizer)
      __sanitizer_finish_switch_fiber(
        CurrentFiber->AddressSanitizerStack,
        &PreviousFiber->StackStart,
        &PreviousFiber->StackSize
      );
      #endif
    }

    /**
     * @brief Where every new fiber begins.
     */
    void EnterFiber() {
      EndSwitch();
      CurrentFiber->Entry(*CurrentFiber->Argument);
      Panic("fake ThreadContext: an entry function returned");
    }
  }

  void ThreadContext::Initialize(
    VirtualAddress,
    EntryFunction entry,
    Thread& thread
  ) {
    Fiber& fiber = CreateFiber();

    fiber.Stack = std::make_unique<std::byte[]>(FiberStackSize);
    fiber.StackStart = fiber.Stack.get();
    fiber.StackSize = FiberStackSize;
    fiber.Entry = entry;
    fiber.Argument = &thread;

    #if __has_feature(thread_sanitizer)
    fiber.ThreadSanitizerFiber = __tsan_create_fiber(0);
    #endif

    getcontext(&fiber.Registers);

    fiber.Registers.uc_stack.ss_sp = fiber.Stack.get();
    fiber.Registers.uc_stack.ss_size = FiberStackSize;
    fiber.Registers.uc_link = nullptr;

    makecontext(&fiber.Registers, EnterFiber, 0);

    StackPointer = reinterpret_cast<UIntPtr>(&fiber);
  }

  void ThreadContext::SwitchTo(ThreadContext& next) {
    if (next.StackPointer == 0) {
      Panic("fake ThreadContext: the next context was never saved");
    } else {
      // Code that was running already gets its fiber when it first leaves.
      if (StackPointer == 0) {
        StackPointer = reinterpret_cast<UIntPtr>(&CreateFiber());
      }

      Fiber& from = *reinterpret_cast<Fiber*>(StackPointer);
      Fiber& to = *reinterpret_cast<Fiber*>(next.StackPointer);

      PreviousFiber = &from;
      CurrentFiber = &to;

      BeginSwitch(from, to);
      swapcontext(&from.Registers, &to.Registers);
      EndSwitch();
    }
  }
}
