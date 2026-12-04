/**
 * @file System/Kernel/Tests/Framework/PanicError.hpp
 * @brief Exception the host `Panic()` fake throws.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Testing {
  /**
   * @brief What the host's `Panic()` throws, so `ExpectPanic` can catch it.
   */
  struct PanicError {
      /** @brief The message passed to `Panic()`. */
      const char* Message;
  };
}
