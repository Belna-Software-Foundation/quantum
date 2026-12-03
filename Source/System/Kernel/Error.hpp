#pragma once

#include <Types.hpp>

namespace Kernel {
  enum class Error : UInt32 {
    InvalidArgument = 1,
    OutOfMemory,
    NotFound,
    AlreadyExists,
    NotSupported,
    NotImplemented,
  };
}
