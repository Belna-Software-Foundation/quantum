#pragma once

#include <Types.hpp>

namespace Kernel {
  enum class KernelError : UInt32 {
    InvalidArgument = 1,
    OutOfMemory,
    NotFound,
    AlreadyExists,
    NotSupported,
    NotImplemented,
  };
}
