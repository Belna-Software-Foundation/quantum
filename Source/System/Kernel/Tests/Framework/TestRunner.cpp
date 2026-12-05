/**
 * @file System/Kernel/Tests/Framework/TestRunner.cpp
 * @brief Test runner: walks the `quantum_tests` section and reports results.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Tests/Framework/TestCase.hpp>
#include <Tests/Framework/TestRunner.hpp>

#if defined(__cpp_exceptions)
#include <Tests/Framework/PanicError.hpp>
#endif

// The linker defines these around the quantum_tests section. Weak, so a
// binary without tests still links.
extern "C" {
  /** @brief Start of the `quantum_tests` section, defined by the linker. */
  [[gnu::weak]] extern const Testing::TestCase* const __start_quantum_tests[];

  /** @brief End of the `quantum_tests` section, defined by the linker. */
  [[gnu::weak]] extern const Testing::TestCase* const __stop_quantum_tests[];
}

namespace Testing {
  namespace {
    /** @brief Where the current `RunAllTests()` call reports. */
    WriteFunction KOutput = nullptr;

    /**
     * @brief Failed checks in the running test; updated atomically, since
     *        tests may check from several threads.
     */
    UInt32 KFailedChecks = 0;

    /**
     * @brief Writes `value` in decimal through `KOutput`.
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

      KOutput(cursor);
    }

    /**
     * @brief Checks whether `part` occurs in `text`.
     * @param text The string to search.
     * @param part The substring to look for.
     * @return `true` if `part` occurs in `text`; always `true` for an empty
     *         `part`.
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
     *          check and is reported with its message.
     * @param test The test to run.
     */
    void RunTest(const TestCase& test) {
#if defined(__cpp_exceptions)
      try {
        test.Function();
      } catch (const PanicError& error) {
        __atomic_add_fetch(&KFailedChecks, 1, __ATOMIC_RELAXED);
        KOutput("    FAILED: unexpected panic: ");
        KOutput(error.Message);
        KOutput("\n");
      }
#else
      test.function();
#endif
    }
  }

  void ReportFailure(const char* file, int line, const char* expression) {
    __atomic_add_fetch(&KFailedChecks, 1, __ATOMIC_RELAXED);
    KOutput("    FAILED: ");
    KOutput(file);
    KOutput(":");
    WriteNumber(static_cast<UInt32>(line));
    KOutput(": ");
    KOutput(expression);
    KOutput("\n");
  }

  UInt32 RunAllTests(WriteFunction write, const char* filter) {
    UInt32 passed = 0;
    UInt32 failed = 0;

    KOutput = write;

    for (
      auto entry = __start_quantum_tests;
      entry != __stop_quantum_tests;
      ++entry
    ) {
      const TestCase& test = **entry;

      if (filter != nullptr && !Contains(test.Name, filter)) {
        continue;
      } else {
        __atomic_store_n(&KFailedChecks, 0, __ATOMIC_RELAXED);
        KOutput("[ RUN  ] ");
        KOutput(test.Name);
        KOutput("\n");

        RunTest(test);

        bool succeeded = __atomic_load_n(&KFailedChecks, __ATOMIC_RELAXED) == 0;

        KOutput(succeeded ? "[  OK  ] " : "[ FAIL ] ");
        KOutput(test.Name);
        KOutput("\n");

        if (succeeded) {
          ++passed;
        } else {
          ++failed;
        }
      }
    }

    WriteNumber(passed);
    KOutput(" passed, ");
    WriteNumber(failed);
    KOutput(" failed\n");

    return failed;
  }
}
