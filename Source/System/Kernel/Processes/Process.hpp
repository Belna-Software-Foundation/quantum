/**
 * @file System/Kernel/Processes/Process.hpp
 * @brief Declares a process: a running program with its own memory and
 *        handles.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <FileSystems/INode.hpp>
#include <Handle.hpp>
#include <Memory/KernelAddressSpace.hpp>
#include <Memory/PageCache.hpp>
#include <Memory/Types.hpp>
#include <Memory/UserAddressSpace.hpp>
#include <Processes/HandleTable.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Threads/IRunnable.hpp>
#include <Threads/Scheduler.hpp>
#include <Threads/Thread.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Whether and how a program has ended.
   */
  enum class ProcessState {
    /**
     * @brief The program has not ended, and may not even have started.
     */
    Active,

    /**
     * @brief The program ended itself.
     */
    Exited,

    /**
     * @brief The kernel ended the program because it did something that it may
     *        not do.
     */
    Faulted
  };

  /**
   * @brief The handles that a program finds in registers when it starts, since
   *        it can't know their numbers otherwise.
   * @details Each can be @ref Handle::None, if the program doesn't get one.
   */
  struct StartingHandles {
      /**
       * @brief Where the program writes its messages.
       */
      Handle Console = Handle::None;

      /**
       * @brief The folder that the program opens files in.
       */
      Handle Files = Handle::None;
  };

  /**
   * @brief A program that runs in user mode, with memory and handles of its
   *        own.
   * @details
   *   In user mode, the processor stops code from reaching the kernel's memory
   *   and the machine's devices. The program can only compute with its own
   *   memory, and ask the kernel for everything else with system calls (see
   *   @ref HandleSystemCall). What it may ask for depends on its handles.
   *
   *   Create the object, pass it to @ref Load, give the program handles through
   *   @ref GetHandles, and then @ref Start it. Whoever creates a process owns
   *   it, and must keep it until the program has ended, which @ref Wait waits
   *   for. Destroying it then frees everything the program had.
   *
   *   A process has one thread. The program can't be stopped from outside yet.
   */
  class Process {
    public:
      /**
       * @brief The size of the program's stack.
       */
      static constexpr Size StackSize = 64 * 1024;

      /**
       * @brief The most characters of a name that are kept.
       */
      static constexpr Size MaximumNameLength = 63;

      /**
       * @brief Creates a process without a program.
       * @param name A name for reports, such as the path of the program's file.
       *             The process keeps its first @ref MaximumNameLength
       *             characters.
       */
      explicit Process(StringView name);

      Process(const Process&) = delete;
      Process& operator=(const Process&) = delete;

      /**
       * @brief Returns the process that the calling thread belongs to.
       * @return The process, or `nullptr` if it is a thread of the kernel's.
       */
      [[nodiscard]] static Process* GetCurrent();

      /**
       * @brief Sets up the program's memory: what is in its file, and an empty
       *        stack.
       * @details Call once, from a thread.
       * @param kernelSpace The kernel's address space; see
       *                    @ref UserAddressSpace::Initialize.
       * @param pageCache The cache that the program's memory comes from.
       * @param file The file with the program, in the form that @ref ELFImage
       *             describes. It is copied, so it is not needed afterwards.
       * @return
       *   Success, @ref Error::OutOfMemory, or an error from
       *   @ref ELFImage::ReadHeaders if the file has no program that can run.
       *   After an error, the process can only be destroyed.
       */
      [[nodiscard]] Result<void> Load(
        KernelAddressSpace& kernelSpace,
        PageCache& pageCache,
        INode& file
      );

      /**
       * @brief Lets the program run.
       * @details Panics if there is no program yet, or if it was started
       *          before.
       * @param scheduler The scheduler that runs it.
       * @param handles The handles to tell the program about, which are in its
       *                table already.
       * @return Success, or @ref Error::OutOfMemory.
       */
      [[nodiscard]] Result<void> Start(
        Scheduler& scheduler,
        StartingHandles handles
      );

      /**
       * @brief Waits until the program has ended.
       * @details As @ref Scheduler::Join. Panics if it was not started.
       */
      void Wait();

      /**
       * @brief Ends the program, on its own thread.
       * @details The rest of the thread's kernel code does not run, so it must
       *          not hold a lock. Panics if another thread calls this.
       * @param code What the program says about how it went; 0 if all is well.
       */
      [[noreturn]] void Exit(UInt32 code);

      /**
       * @brief Ends the program, on its own thread, for doing something it may
       *        not do.
       * @details As @ref Exit, but for the arch exception handlers.
       */
      [[noreturn]] void EndAfterFault();

      /**
       * @brief Returns the process's name.
       * @return The name it was created with.
       */
      [[nodiscard]] const char* GetName() const {
        return Name;
      }

      /**
       * @brief Tells whether and how the program has ended.
       * @return The state. It is final after @ref Wait.
       */
      [[nodiscard]] ProcessState GetState() const {
        return State;
      }

      /**
       * @brief Returns what the program passed to @ref Exit.
       * @return The code; 0 unless the state is @ref ProcessState::Exited.
       */
      [[nodiscard]] UInt32 GetExitCode() const {
        return ExitCode;
      }

      /**
       * @brief Returns the program's memory.
       * @return The address space.
       */
      [[nodiscard]] UserAddressSpace& GetMemory() {
        return Memory;
      }

      /**
       * @brief Returns the program's handles.
       * @return The table.
       */
      [[nodiscard]] HandleTable& GetHandles() {
        return Handles;
      }

    private:
      /**
       * @brief The work of the program's thread: to go to user mode.
       */
      class ProgramEntry final : public IRunnable {
        public:
          /**
           * @brief Creates the work.
           * @param process The process.
           */
          explicit ProgramEntry(Process& process) : Owner(process) {}

          /**
           * @brief Runs the program. Never returns, since the program's end is
           *        the end of the thread.
           */
          void Run() override;

        private:
          /**
           * @brief The process.
           */
          Process& Owner;
      };

      /**
       * @brief The process's name, for reports, and a null character.
       */
      char Name[MaximumNameLength + 1] = {};

      /**
       * @brief Whether and how the program has ended.
       */
      ProcessState State = ProcessState::Active;

      /**
       * @brief What the program passed to @ref Exit.
       */
      UInt32 ExitCode = 0;

      /**
       * @brief The program's memory.
       */
      UserAddressSpace Memory;

      /**
       * @brief The program's handles.
       */
      HandleTable Handles;

      /**
       * @brief The address of the first instruction, or null before @ref Load.
       */
      VirtualAddress EntryPoint;

      /**
       * @brief One past the highest byte of the program's stack.
       */
      VirtualAddress StackTop;

      /**
       * @brief The handles the program is told about.
       */
      StartingHandles FirstHandles;

      /**
       * @brief The work of @ref MainThread.
       */
      ProgramEntry Entry {*this};

      /**
       * @brief The thread that runs the program. Must come after what it uses,
       *        so that it is destroyed first.
       */
      Thread MainThread;

      /**
       * @brief Ends the program's thread.
       * @details Panics if the calling thread is another one.
       * @param state How the program ended.
       * @param code The exit code.
       */
      [[noreturn]] void End(ProcessState state, UInt32 code);
  };
}
