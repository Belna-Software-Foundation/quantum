/**
 * @file System/Kernel/Tests/Host/Fakes/Panic.cpp
 * @brief Host fake of `Panic()`: throws `Testing::PanicError`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Tests/Framework/PanicError.hpp>

namespace Kernel {
  void Panic(const char* message) {
    throw Testing::PanicError  {message};
  }
}
