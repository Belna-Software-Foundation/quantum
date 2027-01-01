/**
 * @file Libraries/KernelInterface/SystemCall.hpp
 * @brief Defines the numbers and limits of the requests that programs can make
 *        to the kernel, for both sides.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The requests a program can make to the kernel.
   * @details Programs are built with these numbers, so a number never gets
   *          another meaning. 0 is not a request.
   */
  enum class SystemCall : UInt32 {
    /**
     * @brief Ends the program. Does not return.
     * @details The first argument is the exit code, 0 if all is well.
     */
    Exit = 1,

    /**
     * @brief Writes bytes to an object.
     * @details The arguments are the handle, the address of the bytes and their
     *          number. Returns how many were written, which is fewer if there
     *          was an error on the way.
     */
    Write = 2,

    /**
     * @brief Closes a handle, which can't be used afterwards.
     * @details The argument is the handle.
     */
    CloseHandle = 3,

    /**
     * @brief Reads bytes from an object.
     * @details The arguments are the handle, the address to store the bytes at
     *          and the most bytes to read. Returns how many were read, 0 if
     *          there are no more. If there are fewer than asked for, or there
     *          was an error on the way, it returns fewer.
     */
    Read = 4,

    /**
     * @brief Opens something that an object leads to, such as a file in a
     *        folder.
     * @details
     *   The arguments are the handle of the folder, the address of the path and
     *   its length, at most @ref MaximumPathLength. Returns a handle, with the
     *   same rights as the folder's.
     */
    Open = 5
  };

  /**
   * @brief The most characters in a path that a program can pass.
   */
  inline constexpr Size MaximumPathLength = 255;
}
