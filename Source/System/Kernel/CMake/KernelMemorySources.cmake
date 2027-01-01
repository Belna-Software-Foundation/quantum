# KernelMemorySources: the memory management sources built both into the
# kernel and into the host tests (Testing/), which are separate CMake projects.
# They may reach hardware only through the seams: Arch:: (CPU, CurrentCPU,
# PageTable, PhysicalMemory), Spinlock and Panic. Paths are relative to the
# kernel folder.

set(KernelMemorySources
  Memory/AddressSpace.cpp
  Memory/Heap.cpp
  Memory/KernelAddressSpace.cpp
  Memory/PageAllocator.cpp
  Memory/PageCache.cpp
  Memory/SlabCache.cpp
  Memory/UserAddressSpace.cpp
  Memory/VirtualRangeAllocator.cpp
)
