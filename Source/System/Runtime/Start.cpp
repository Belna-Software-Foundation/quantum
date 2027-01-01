/**
 * @file System/Runtime/Start.cpp
 * @brief Implements what happens in a program before and after its
 *        @ref Main function.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Processes/Handle.hpp>
#include <Program.hpp>
#include <Relocations.hpp>
#include <SystemCalls.hpp>

/**
 * @brief A constructor of the program's global objects.
 */
using InitializerFunction = void (*)();

extern "C" {
  /**
   * @brief The first constructor to run, from the linker script.
   */
  extern InitializerFunction InitializersStart[];

  /**
   * @brief One past the last constructor, from the linker script.
   */
  extern InitializerFunction InitializersEnd[];

  /**
   * @brief Prepares the program, runs it, and ends it. Called by `Start.asm`
   *        with what the kernel passed.
   * @param console The handle to the console, or 0.
   * @param files The handle to the folder with the files, or 0.
   */
  [[noreturn]] void RunProgram(UInt32 console, UInt32 files) {
    // Before this, no address in the program's data is right.
    Runtime::Detail::ApplyRelocations();

    for (
      InitializerFunction* initializer = InitializersStart;
      initializer != InitializersEnd;
      ++initializer
    ) {
      (*initializer)();
    }

    Runtime::StartingObjects objects {
      .Console = Runtime::ObjectHandle(static_cast<Kernel::Handle>(console)),
      .Files = Runtime::ObjectHandle(static_cast<Kernel::Handle>(files))
    };

    Runtime::Exit(Main(objects));
  }
}
