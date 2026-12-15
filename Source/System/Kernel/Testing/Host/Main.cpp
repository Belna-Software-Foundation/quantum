/**
 * @file System/Kernel/Testing/Host/Main.cpp
 * @brief Implements the entry point of the host test binary.
 * @details Usage: `HostTests [filter]`. Runs the tests whose names contain
 *          `filter`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <cstdio>

#include <Testing/Framework/TestRunner.hpp>

namespace {
  /**
   * @brief Writes `text` to standard output and flushes it, so the report
   *        survives a crash mid-test.
   * @param text The text to write.
   */
  void WriteToStandardOutput(const char* text) {
    std::fputs(text, stdout);
    std::fflush(stdout);
  }
}

/**
 * @brief Runs the tests whose names contain the optional filter argument.
 * @param argumentCount The number of command-line arguments.
 * @param arguments The command-line arguments; `arguments[1]`, if present,
 *                  is the filter.
 * @return `0` if every test passed, otherwise `1`.
 */
int main(int argumentCount, char** arguments) {
  const char* filter = argumentCount > 1 ? arguments[1] : nullptr;

  return Kernel::Testing::RunAllTests(WriteToStandardOutput, filter) == 0
    ? 0
    : 1;
}
