/**
 * @file System/Kernel/Testing/Host/Fakes/UserMode.cpp
 * @brief Implements the host fake of user mode, which runs a function instead
 *        of a program.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <utility>

#include <Arch/x86/Threads/UserMode.hpp>
#include <Panic.hpp>
#include <Testing/Host/Fakes/FakeUserMode.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief What runs in place of the program.
     */
    Testing::FakeProgram Program;
  }

  void EnterUserMode(
    VirtualAddress entryPoint,
    VirtualAddress stackTop,
    UInt32 firstArgument,
    UInt32 secondArgument
  ) {
    if (Program) {
      Program(entryPoint, stackTop, firstArgument, secondArgument);
    }

    Panic("fake EnterUserMode: the program did not end itself");
  }
}

namespace Kernel::Testing {
  void SetFakeProgram(FakeProgram program) {
    Arch::x86::Program = std::move(program);
  }
}
