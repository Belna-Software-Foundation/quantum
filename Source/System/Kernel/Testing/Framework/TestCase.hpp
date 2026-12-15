/**
 * @file System/Kernel/Testing/Framework/TestCase.hpp
 * @brief Defines the registration record for one test.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel::Testing {
  /**
   * @brief One registered test.
   * @details @ref TEST defines these; the runner finds them through the
   *          `quantum_tests` linker section.
   */
  struct TestCase {
      /**
       * @brief The test's name, as given to @ref TEST.
       */
      const char* Name;

      /**
       * @brief The source file that defines the test.
       */
      const char* File;

      /**
       * @brief The test body.
       */
      void (*Function)();
  };
}
