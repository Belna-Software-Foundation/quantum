/**
 * @file System/Runtime/SystemCalls.cpp
 * @brief Implements the way for a program to ask the kernel for something.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Macros.hpp>
#include <SystemCalls.hpp>

extern "C" {
  /**
   * @brief Enters the kernel, from `SystemCalls.asm`.
   * @param call The number of the system call.
   * @param first The first argument.
   * @param second The second argument.
   * @param third The third argument.
   * @param result Receives what the kernel returned, 0 after an error.
   * @return The error, or 0 if there was none.
   */
  UInt32 EnterKernel(
    UInt32 call,
    UInt32 first,
    UInt32 second,
    UInt32 third,
    UInt32* result
  );
}

namespace Runtime {
  using Kernel::Error;
  using Kernel::Result;
  using Kernel::SystemCall;

  Result<UInt32> CallKernel(
    SystemCall call,
    UInt32 first,
    UInt32 second,
    UInt32 third
  ) {
    UInt32 result = 0;
    UInt32 error =
      EnterKernel(static_cast<UInt32>(call), first, second, third, &result);

    return error == 0
      ? Result<UInt32>::Success(result)
      : Result<UInt32>::Failure(static_cast<Error>(error));
  }

  void Exit(UInt32 code) {
    static_cast<void>(CallKernel(SystemCall::Exit, code));

    Q_UNREACHABLE();
  }
}
