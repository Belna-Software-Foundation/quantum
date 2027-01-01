/**
 * @file System/Kernel/Lib/Error.hpp
 * @brief Defines the kernel's error codes.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Why a kernel operation failed.
   * @details The default error type of @ref Result. Values start at `1`, so no
   *          error is `0`.
   */
  enum class Error : UInt32 {
    /**
     * @brief An argument was outside what the operation accepts.
     */
    InvalidArgument = 1,

    /**
     * @brief Not enough memory was available.
     */
    OutOfMemory,

    /**
     * @brief The requested object does not exist.
     */
    NotFound,

    /**
     * @brief The object to create already exists.
     */
    AlreadyExists,

    /**
     * @brief The operation is not supported.
     */
    NotSupported,

    /**
     * @brief The operation is not implemented yet.
     */
    NotImplemented,

    /**
     * @brief The caller lacks the right to do this.
     */
    AccessDenied,
  };
}
