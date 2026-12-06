/**
 * @file System/Kernel/Tests/Framework/TestRunner.hpp
 * @brief Runs registered tests and records failed checks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Testing {
  /**
   * @brief Output sink the runner reports through; receives a
   *        null-terminated string.
   */
  using WriteFunction = void (*)(const char* text);

  /**
   * @brief Runs every registered test whose name contains `filter`,
   *        reporting through `write`.
   * @details Prints a RUN line and an OK or FAIL line per test, then a
   *          passed/failed summary. A test fails if any check in it fails or,
   *          in hosted builds, if it panics unexpectedly.
   * @param write Where to write the report.
   * @param filter Substring a test's name must contain; `nullptr` runs all
   *               tests.
   * @return The number of failed tests.
   */
  UInt32 RunAllTests(WriteFunction write, const char* filter = nullptr);

  /**
   * @brief Records a failed check in the running test and reports its
   *        location.
   * @details Safe from any thread.
   * @param file The source file of the failed check.
   * @param line The line of the failed check.
   * @param expression The text of the failed check.
   */
  void ReportFailure(const char* file, int line, const char* expression);
}
