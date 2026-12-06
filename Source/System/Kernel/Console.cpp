/**
 * @file System/Kernel/Console.cpp
 * @brief Number formatting for the serial console.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Console.hpp>

namespace Kernel {
  void WriteDecimal(Size value) {
    char digits[20];
    Size count = 0;

    do {
      digits[count++] = static_cast<char>('0' + value % 10);
      value /= 10;
    } while (value != 0);

    while (count > 0) {
      Arch::WriteSerialCharacter(digits[--count]);
    }
  }

  void WriteHex(UIntPtr value) {
    constexpr const char* Digits = "0123456789ABCDEF";

    Arch::WriteSerial("0x");

    for (Size shift = sizeof(UIntPtr) * 8; shift > 0; shift -= 4) {
      Arch::WriteSerialCharacter(Digits[(value >> (shift - 4)) & 0xF]);
    }
  }
}
