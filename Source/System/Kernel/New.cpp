/**
 * @file System/Kernel/New.cpp
 * @brief The kernel's `operator new` and `operator delete`, on the kernel heap.
 * @details Kernel-only: the host tests use the host's. Without exceptions,
 *          running out of memory panics; code that can cope with failure calls
 *          `AllocateMemory` instead.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/Heap.hpp>
#include <Panic.hpp>
#include <Types.hpp>

/**
 * @brief Allocates memory from the kernel heap.
 * @details Panics if the heap is out of memory.
 * @param bytes The number of bytes to allocate.
 * @return The allocated memory; never `nullptr`.
 */
void* operator new(Size bytes) {
  void* memory = Kernel::AllocateMemory(bytes);

  if (memory == nullptr) {
    Kernel::Panic("operator new: out of memory");
  }

  return memory;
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
  Kernel::FreeMemory(memory);
}

/**
 * @brief Returns memory from `operator new[]` to the kernel heap.
 * @param memory The memory to free.
 */
void operator delete[](void* memory) noexcept {
  Kernel::FreeMemory(memory);
}

/**
 * @brief Sized form of `operator delete`; the size is ignored.
 * @param memory The memory to free.
 */
void operator delete(void* memory, Size) noexcept {
  Kernel::FreeMemory(memory);
}

/**
 * @brief Sized form of `operator delete[]`; the size is ignored.
 * @param memory The memory to free.
 */
void operator delete[](void* memory, Size) noexcept {
  Kernel::FreeMemory(memory);
}
