#pragma once

#include <Address.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel {
  inline constexpr Size PageSize = 4096;

  class PageAllocator {
    public:
      Result<PhysicalAddress> AllocatePage();
      Result<void> FreePage(PhysicalAddress address);
  };
}
