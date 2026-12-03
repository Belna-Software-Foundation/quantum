#include <Memory/PageAllocator.hpp>

#include <KernelError.hpp>

namespace Kernel {
  Result<PhysicalAddress> PageAllocator::AllocatePage() {
    return Result<PhysicalAddress>::Failure(KernelError::NotImplemented);
  }

  Result<void> PageAllocator::FreePage(PhysicalAddress) {
    return Result<void>::Failure(KernelError::NotImplemented);
  }
}
