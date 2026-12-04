/**
 * @file System/Kernel/Tests/Framework/Test.hpp
 * @brief Macros for defining tests and checking conditions in them.
 * @details `TEST(Name) { ... }` defines a test; `Expect`, `Assert` and
 *          `ExpectPanic` check conditions inside it. Builds freestanding (in
 *          the kernel) and hosted.
 *
 *          Tests register themselves by placing a pointer in the
 *          `quantum_tests` linker section, so registration needs no global
 *          constructors, which the kernel does not run.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Tests/Framework/TestCase.hpp>
#include <Tests/Framework/TestRunner.hpp>

/**
 * @brief Defines and registers a test; the function body follows the macro.
 * @details Declares the test function, a `TestCase` describing it, and a
 *          pointer to that `TestCase` placed in the `quantum_tests` section
 *          for the runner to find.
 * @param Name The test's name; must be a valid identifier, unique per binary.
 */
#define TEST(Name)                                                             \
  static void QuantumTestFunction_##Name();                                    \
  static const ::Testing::TestCase QuantumTestCase_##Name {                    \
    #Name,                                                                     \
    __FILE__,                                                                  \
    QuantumTestFunction_##Name                                                 \
  };                                                                           \
  [[gnu::used, gnu::section("quantum_tests")]]                                 \
  static const ::Testing::TestCase* const QuantumTestEntry_##Name =            \
    &QuantumTestCase_##Name;                                                   \
  static void QuantumTestFunction_##Name()

/**
 * @brief Records a failure if `Condition` is `false`, and carries on.
 * @param Condition The expression to check.
 */
#define Expect(Condition)                                                      \
  ((Condition) ? static_cast<void>(0)                                          \
               : ::Testing::ReportFailure(__FILE__, __LINE__, #Condition))

/**
 * @brief Records a failure if `Condition` is `false`, and returns from the
 *        enclosing function (the test, or the helper `Assert` is used in).
 * @param Condition The expression to check.
 */
#define Assert(Condition)                                                      \
  do {                                                                         \
    if (!(Condition)) {                                                        \
      ::Testing::ReportFailure(__FILE__, __LINE__, #Condition);                \
      return;                                                                  \
    }                                                                          \
  } while (false)

// ExpectPanic relies on Panic() throwing, which only the host fake does.
#if defined(__cpp_exceptions)
#include <Tests/Framework/PanicError.hpp>

/**
 * @brief Records a failure unless `Statement` panics.
 * @details Only available with exceptions enabled.
 * @param Statement The statement to run; expected to call `Panic()`.
 */
#define ExpectPanic(Statement)                                                 \
  do {                                                                         \
    bool quantumPanicked = false;                                              \
    try {                                                                      \
      Statement;                                                               \
    } catch (const ::Testing::PanicError&) {                                   \
      quantumPanicked = true;                                                  \
    }                                                                          \
    if (!quantumPanicked) {                                                    \
      ::Testing::ReportFailure(__FILE__, __LINE__, "panics: " #Statement);     \
    }                                                                          \
  } while (false)
#endif
