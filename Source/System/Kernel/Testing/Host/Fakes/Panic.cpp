/**
 * @file System/Kernel/Testing/Host/Fakes/Panic.cpp
 * @brief Implements the host fake of @ref Kernel::Panic that throws
 *        @ref Kernel::Testing::PanicError.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Testing/Framework/PanicError.hpp>

namespace Kernel {
  void Panic(const char* message) {
    throw Testing::PanicError {message};
  }
}
