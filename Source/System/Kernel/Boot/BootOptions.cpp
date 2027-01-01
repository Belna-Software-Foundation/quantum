/**
 * @file System/Kernel/Boot/BootOptions.cpp
 * @brief Implements the reader for the kernel's options in the bootloader's
 *        configuration.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Boot/BootOptions.hpp>
#include <Types.hpp>

namespace Kernel {
  Result<StringView> BootOptions::Find(StringView name) const {
    StringView rest = Text;

    while (!rest.IsEmpty()) {
      StringView option = rest.GetFirst(rest.Find(' '));
      Size nameLength = option.Find('=');

      if (
        nameLength < option.GetLength() &&
        option.GetFirst(nameLength) == name
      ) {
        return Result<StringView>::Success(option.GetRest(nameLength + 1));
      } else if (option.GetLength() == rest.GetLength()) {
        break;
      } else {
        rest = rest.GetRest(option.GetLength() + 1);
      }
    }

    return Result<StringView>::Failure(Error::NotFound);
  }
}
