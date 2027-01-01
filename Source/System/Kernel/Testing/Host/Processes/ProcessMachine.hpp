/**
 * @file System/Kernel/Testing/Host/Processes/ProcessMachine.hpp
 * @brief Implements a fake machine that runs fake programs in processes.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <utility>
#include <vector>

#include <Processes/Process.hpp>
#include <Processes/SystemCalls.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeUserMode.hpp>
#include <Testing/Host/FileSystems/MemoryFile.hpp>
#include <Testing/Host/Processes/ProgramBuilder.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>

namespace Kernel::Testing {
  /**
   * @brief A fake machine with a scheduler that has started, for processes.
   */
  struct ProcessMachine : SchedulerMachine {
      /**
       * @brief The file of every program. Its code is the bytes 1 to 5, which
       *        the host does not run.
       */
      MemoryFile ProgramFile {BuildProgram()};

      /**
       * @brief Creates the machine. Half of its memory is HighMem.
       */
      ProcessMachine() : SchedulerMachine(32 * MiB) {
        Boot();
      }

      /**
       * @brief Leaves no fake program behind.
       */
      ~ProcessMachine() {
        SetFakeProgram({});
      }

      /**
       * @brief Loads @ref ProgramFile into a process.
       * @param process The process.
       * @return Whether there was enough memory.
       */
      Result<void> Load(Process& process) {
        return process.Load(Memory.Space, Memory.Cache, ProgramFile);
      }

      /**
       * @brief Runs a program in a process from start to end.
       * @param process The process, without a program.
       * @param handles The handles the program is told about.
       * @param program The program.
       */
      void Run(
        Process& process,
        StartingHandles handles,
        FakeProgram program
      ) {
        SetFakeProgram(std::move(program));

        Assert(Load(process).HasValue());
        Assert(process.Start(Threads, handles).HasValue());

        process.Wait();
      }

    private:
      /**
       * @brief Builds the contents of @ref ProgramFile.
       * @return The contents.
       */
      static std::vector<UInt8> BuildProgram() {
        ProgramBuilder program;

        program.Segments = {{0, {1, 2, 3, 4, 5}, 5}};

        return program.Build();
      }
  };
}
