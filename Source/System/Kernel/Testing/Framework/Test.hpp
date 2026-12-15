/**
 * @file System/Kernel/Testing/Framework/Test.hpp
 * @brief Defines the macros for defining tests and checking conditions in them.
 * @details
 *   `TEST(Name) { ... }` defines a test; @ref Expect, @ref Assert and
 *   @ref ExpectPanic check conditions inside it. Builds freestanding (in the
 *   kernel) and hosted.
 *
 *   Tests register themselves by placing a pointer in the `quantum_tests`
 *   linker section, so registration needs no global constructors, which the
 *   kernel does not run.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright
 *   Copyright 2026 Belna Software Foundation.
 *   Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Testing/Framework/TestCase.hpp>
#include <Testing/Framework/TestRunner.hpp>

/**
 * @brief Defines and registers a test; the function body follows the macro.
 * @details Declares the test function, a @ref Kernel::Testing::TestCase
 *          describing it, and a pointer to that record placed in the
 *          `quantum_tests` section for the runner to find.
 * @param Name The test's name; must be a valid identifier, unique per binary.
 */
#define TEST(Name)                                                             \
  static void QuantumTestFunction_##Name();                                    \
  static const ::Kernel::Testing::TestCase QuantumTestCase_##Name {            \
    #Name,                                                                     \
    __FILE__,                                                                  \
    QuantumTestFunction_##Name                                                 \
  };                                                                           \
  [[gnu::used, gnu::section("quantum_tests")]]                                 \
  static const ::Kernel::Testing::TestCase* const QuantumTestEntry_##Name =    \
    &QuantumTestCase_##Name;                                                   \
  static void QuantumTestFunction_##Name()

/**
 * @brief Records a failure if @p Condition is `false`, and carries on.
 * @param Condition The expression to check; expected to be `true`.
 */
#define Expect(Condition)                                                      \
  ((Condition)                                                                 \
    ? static_cast<void>(0)                                                     \
    : ::Kernel::Testing::ReportFailure(__FILE__, __LINE__, #Condition))

/**
 * @brief Records a failure if @p Condition is `false`, and returns from the
 *        enclosing function (the test, or the helper @ref Assert is used in).
 * @param Condition The expression to check.
 */
#define Assert(Condition)                                                      \
  do {                                                                         \
    if (!(Condition)) {                                                        \
      ::Kernel::Testing::ReportFailure(__FILE__, __LINE__, #Condition);        \
      return;                                                                  \
    }                                                                          \
  } while (false)

// ExpectPanic relies on Panic() throwing, which only the host fake does.
#if defined(__cpp_exceptions)
#include <Testing/Framework/PanicError.hpp>

/**
 * @brief Records a failure unless @p Statement panics.
 * @details Only available with exceptions enabled.
 * @param Statement The statement to run; expected to call
 *                  @ref Kernel::Panic.
 */
#define ExpectPanic(Statement)                                                 \
  do {                                                                         \
    bool quantumPanicked = false;                                              \
    try {                                                                      \
      Statement;                                                               \
    } catch (const ::Kernel::Testing::PanicError&) {                           \
      quantumPanicked = true;                                                  \
    }                                                                          \
    if (!quantumPanicked) {                                                    \
      ::Kernel::Testing::ReportFailure(                                        \
        __FILE__,                                                              \
        __LINE__,                                                              \
        "panics: " #Statement                                                  \
      );                                                                       \
    }                                                                          \
  } while (false)
#endif
