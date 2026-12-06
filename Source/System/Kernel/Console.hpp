/**
 * @file System/Kernel/Console.hpp
 * @brief Number formatting for the serial console.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Writes a number to the serial console in decimal.
   * @param value The number.
   */
  void WriteDecimal(Size value);

  /**
   * @brief Writes a number to the serial console in hexadecimal.
   * @details Writes `0x` and every digit of a pointer-sized value, so
   *          addresses line up: `0xC0101000`.
   * @param value The number.
   */
  void WriteHex(UIntPtr value);
}
