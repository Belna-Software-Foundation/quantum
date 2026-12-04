# KernelMemorySources: the memory management sources built both into the
# kernel and into the host tests (Tests/), which are separate CMake projects.
# They may reach hardware only through the seams: Arch:: (Cpu, CurrentCpu,
# PhysicalMemory), Spinlock and Panic. Paths are relative to the kernel folder.

set(KernelMemorySources
  Memory/Heap.cpp
  Memory/PageAllocator.cpp
  Memory/PageCache.cpp
  Memory/SlabCache.cpp
)
