/**
 * @file System/Kernel/Console/ConsoleStream.hpp
 * @brief Declares the kernel object that lets programs write to the console.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Processes/KernelObject.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The console, as programs see it: what they write to it is shown.
   */
  class ConsoleStream final : public KernelObject {
    public:
      /**
       * @brief Shows text on the console, as @ref PutText does.
       * @param data The text.
       * @param size The number of characters.
       * @return `size`.
       */
      [[nodiscard]] Result<Size> Write(const void* data, Size size) override;
  };

  /**
   * @brief The object to give a program a handle to, so that it can write to
   *        the console.
   */
  extern ConsoleStream KernelConsoleStream;
}
