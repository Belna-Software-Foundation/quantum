/**
 * @file System/Kernel/Console/ConsoleStream.cpp
 * @brief Implements the kernel object that lets programs write to the console.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/Console.hpp>
#include <Console/ConsoleStream.hpp>

namespace Kernel {
  ConsoleStream KernelConsoleStream;

  Result<Size> ConsoleStream::Write(const void* data, Size size) {
    PutText(static_cast<const char*>(data), size);

    return Result<Size>::Success(size);
  }
}
