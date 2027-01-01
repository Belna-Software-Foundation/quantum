/**
 * @file System/Runtime/SystemCalls.hpp
 * @brief Declares the way for a program to ask the kernel for something.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Processes/SystemCall.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Runtime {
  /**
   * @brief Makes a system call.
   * @details @ref ObjectHandle has functions that are easier to use.
   * @param call What to ask for. @ref Kernel::SystemCall says what its
   *             arguments and its result are.
   * @param first The first argument, if there is one.
   * @param second The second argument.
   * @param third The third argument.
   * @return What the kernel returned.
   */
  [[nodiscard]] Kernel::Result<UInt32> CallKernel(
    Kernel::SystemCall call,
    UInt32 first = 0,
    UInt32 second = 0,
    UInt32 third = 0
  );

  /**
   * @brief Ends the program.
   * @details The kernel closes its handles and frees its memory. No destructor
   *          runs.
   * @param code How it went, for whoever started the program; 0 if all is well.
   */
  [[noreturn]] void Exit(UInt32 code);
}
