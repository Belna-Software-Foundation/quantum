/**
 * @file System/Kernel/Processes/SystemCalls.hpp
 * @brief Declares the requests that programs can make to the kernel.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Processes/Process.hpp>
#include <Processes/SystemCall.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A request as the program made it, before any of it was checked.
   */
  struct SystemCallRequest {
      /**
       * @brief What the program wants: a @ref SystemCall, or any other number.
       */
      UInt32 Number = 0;

      /**
       * @brief The arguments, whose meaning depends on the request. Those it
       *        does not use can be anything.
       */
      UIntPtr Arguments[3] = {};
  };

  /**
   * @brief Does what a program asks for.
   * @details
   *   The arch code calls this on the program's own thread, with interrupts
   *   enabled, and then returns the result to the program. Nothing a program
   *   passes can make the kernel panic: a wrong request is an error.
   * @param process The program's process.
   * @param request The request.
   * @return
   *   What the request returns, or 0 if it returns nothing. The errors are
   *   @ref Error::NotImplemented if there is no request with that number, and
   *   those of the request: @ref Error::NotFound or @ref Error::AccessDenied
   *   for a handle, @ref Error::InvalidArgument for an address that is not the
   *   program's, and those of the object.
   */
  [[nodiscard]] Result<UIntPtr> HandleSystemCall(
    Process& process,
    const SystemCallRequest& request
  );
}
