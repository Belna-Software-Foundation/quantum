/**
 * @file System/Kernel/Testing/Framework/PanicError.hpp
 * @brief Defines the exception the host @ref Kernel::Panic fake throws.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel::Testing {
  /**
   * @brief What the host's @ref Kernel::Panic throws, so @ref ExpectPanic can
   *        catch it.
   */
  struct PanicError {
      /**
       * @brief The message passed to @ref Kernel::Panic.
       */
      const char* Message;
  };
}
