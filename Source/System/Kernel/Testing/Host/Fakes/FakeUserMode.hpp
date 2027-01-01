/**
 * @file System/Kernel/Testing/Host/Fakes/FakeUserMode.hpp
 * @brief Declares the test controls for the host fake of user mode.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <functional>

#include <Memory/Types.hpp>
#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief What stands in for a program: a function that takes the entry point,
   *        the top of the stack and the arguments.
   * @details It makes system calls by calling @ref HandleSystemCall. It must
   *          end the process rather than return, and nothing on its stack is
   *          destroyed then.
   */
  using FakeProgram =
    std::function<void(VirtualAddress, VirtualAddress, UInt32, UInt32)>;

  /**
   * @brief Sets what runs whenever a thread enters user mode.
   * @param program The program, or an empty function for none.
   */
  void SetFakeProgram(FakeProgram program);
}
