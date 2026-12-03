#include <Memory/PageAllocator.hpp>

#include <Error.hpp>

namespace Kernel {
  Result<PhysicalAddress> PageAllocator::AllocatePage() {
    return Result<PhysicalAddress>::Failure(Error::NotImplemented);
  }

  Result<void> PageAllocator::FreePage(PhysicalAddress) {
    return Result<void>::Failure(Error::NotImplemented);
  }
}
