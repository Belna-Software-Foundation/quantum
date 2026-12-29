/**
 * @file System/Kernel/Testing/Framework/TestRunner.cpp
 * @brief Implements the test runner: walks the `quantum_tests` section and
 *        reports results.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Sync/Atomic.hpp>
#include <Testing/Framework/TestCase.hpp>
#include <Testing/Framework/TestRunner.hpp>

#if defined(__cpp_exceptions)
#include <Testing/Framework/PanicError.hpp>
#endif

// The linker defines these around the quantum_tests section. Weak, so a
// binary without tests still links.
extern "C" {
  /**
   * @brief Start of the `quantum_tests` section, defined by the linker.
   */
  [[gnu::weak]]
  extern const Kernel::Testing::TestCase* const __start_quantum_tests[];

  /**
   * @brief End of the `quantum_tests` section, defined by the linker.
   */
  [[gnu::weak]]
  extern const Kernel::Testing::TestCase* const __stop_quantum_tests[];
}

namespace Kernel::Testing {
  namespace {
    /**
     * @brief Where the current @ref RunAllTests call reports.
     */
    WriteFunction Output = nullptr;

    /**
     * @brief Failed checks in the running test; updated atomically, since
     *        tests may check from several threads.
     */
    UInt32 FailedChecks = 0;

    /**
     * @brief Writes @p value in decimal through @ref Output.
     * @param value The number to write.
     */
    void WriteNumber(UInt32 value) {
      char digits[11];
      char* cursor = digits + sizeof(digits) - 1;

      *cursor = '\0';

      do {
        *--cursor = static_cast<char>('0' + value % 10);
        value /= 10;
      } while (value != 0);

      Output(cursor);
    }

    /**
     * @brief Checks whether @p part occurs in @p text.
     * @param text The string to search.
     * @param part The substring to look for.
     * @return `true` if @p part occurs in @p text; always `true` for an empty
     *         @p part.
     */
    bool Contains(const char* text, const char* part) {
      for (; *text != '\0'; ++text) {
        const char* left = text;
        const char* right = part;

        while (*right != '\0' && *left == *right) {
          ++left;
          ++right;
        }

        if (*right == '\0') {
          return true;
        }
      }

      return *part == '\0';
    }

    /**
     * @brief Runs one test's function.
     * @details In hosted builds, a panic escaping the test counts as a failed
     *          check and is reported with its message. Uses
     *          @ref Kernel::Panic for panics.
     * @param test The test to run.
     */
    void RunTest(const TestCase& test) {
#if defined(__cpp_exceptions)
      try {
        test.Function();
      } catch (const PanicError& error) {
        AtomicAdd(FailedChecks, 1, MemoryOrder::Relaxed);

        Output("    FAILED: unexpected panic: ");
        Output(error.Message);
        Output("\n");
      }
#else
      test.Function();
#endif
    }
  }

  void ReportFailure(const char* file, int line, const char* expression) {
    AtomicAdd(FailedChecks, 1, MemoryOrder::Relaxed);

    Output("    FAILED: ");
    Output(file);
    Output(":");
    WriteNumber(static_cast<UInt32>(line));
    Output(": ");
    Output(expression);
    Output("\n");
  }

  UInt32 RunAllTests(WriteFunction write, const char* filter) {
    UInt32 passed = 0;
    UInt32 failed = 0;

    Output = write;

    for (
      auto entry = __start_quantum_tests;
      entry != __stop_quantum_tests;
      ++entry
    ) {
      const TestCase& test = **entry;

      if (filter != nullptr && !Contains(test.Name, filter)) {
        continue;
      } else {
        AtomicStore(FailedChecks, 0, MemoryOrder::Relaxed);

        Output("[ RUN  ] ");
        Output(test.Name);
        Output("\n");

        RunTest(test);

        bool succeeded = AtomicLoad(FailedChecks, MemoryOrder::Relaxed) == 0;

        Output(succeeded ? "[  OK  ] " : "[ FAIL ] ");
        Output(test.Name);
        Output("\n");

        if (succeeded) {
          ++passed;
        } else {
          ++failed;
        }
      }
    }

    WriteNumber(passed);
    Output(" passed, ");
    WriteNumber(failed);
    Output(" failed\n");

    return failed;
  }
}
