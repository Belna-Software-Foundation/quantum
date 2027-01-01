/**
 * @file System/Kernel/Memory/New.cpp
 * @brief Implements the kernel's `operator new` and `operator delete`, on the
 *        kernel heap.
 * @details Kernel-only: the host tests use the host's. Without exceptions,
 *          running out of memory panics; code that can cope with failure uses
 *          `new (std::nothrow)`, which returns `nullptr`, or calls
 *          @ref Kernel::Heap::Allocate on @ref Kernel::KernelHeap.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/Heap.hpp>
#include <New.hpp>
#include <Panic.hpp>
#include <Types.hpp>

/**
 * @brief Allocates memory from the kernel heap.
 * @details Panics if the heap is out of memory.
 * @param bytes The number of bytes to allocate.
 * @return The allocated memory; never `nullptr`.
 */
void* operator new(Size bytes) {
  void* memory = Kernel::KernelHeap.Allocate(bytes);

  if (memory == nullptr) {
    Kernel::Panic("operator new: out of memory");
  }

  return memory;
}

void* operator new(Size bytes, const std::nothrow_t&) noexcept {
  return Kernel::KernelHeap.Allocate(bytes);
}

/**
 * @brief Allocates memory for an array from the kernel heap.
 * @details Panics if the heap is out of memory.
 * @param bytes The number of bytes to allocate.
 * @return The allocated memory; never `nullptr`.
 */
void* operator new[](Size bytes) {
  return operator new(bytes);
}

/**
 * @brief Returns memory from `operator new` to the kernel heap.
 * @param memory The memory to free.
 */
void operator delete(void* memory) noexcept {
  Kernel::KernelHeap.Free(memory);
}

/**
 * @brief Returns memory from `operator new[]` to the kernel heap.
 * @param memory The memory to free.
 */
void operator delete[](void* memory) noexcept {
  Kernel::KernelHeap.Free(memory);
}

/**
 * @brief Sized form of `operator delete`; the size is ignored.
 * @param memory The memory to free.
 */
void operator delete(void* memory, Size) noexcept {
  Kernel::KernelHeap.Free(memory);
}

/**
 * @brief Sized form of `operator delete[]`; the size is ignored.
 * @param memory The memory to free.
 */
void operator delete[](void* memory, Size) noexcept {
  Kernel::KernelHeap.Free(memory);
}
