/**
 * @file System/Kernel/Boot/BootOptions.hpp
 * @brief Declares the reader for the kernel's options in the bootloader's
 *        configuration.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Result.hpp>
#include <StringView.hpp>

namespace Kernel {
  /**
   * @brief The options that the bootloader's configuration gives the kernel.
   * @details
   *   They are text such as `FirstProgram=/Programs/Hello`: names and values,
   *   with a space between one option and the next. Names are case-sensitive.
   *   A value can't contain a space, and may be empty. A word without `=` is no
   *   option, and is skipped.
   */
  class BootOptions {
    public:
      /**
       * @brief Creates the reader.
       * @param text The options, which must exist for as long as the reader and
       *             the values it returns.
       */
      constexpr explicit BootOptions(StringView text) : Text(text) {}

      /**
       * @brief Finds an option's value.
       * @param name The option's name.
       * @return The value, the first one if there are several, or
       *         @ref Error::NotFound if the option is not there.
       */
      [[nodiscard]] Result<StringView> Find(StringView name) const;

    private:
      /**
       * @brief The options.
       */
      StringView Text;
  };
}
