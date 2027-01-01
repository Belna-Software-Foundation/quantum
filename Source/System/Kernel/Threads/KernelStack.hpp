/**
 * @file System/Kernel/Threads/KernelStack.hpp
 * @brief Declares the stack a kernel thread runs on.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/KernelAddressSpace.hpp>
#include <Memory/Types.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The memory a kernel thread uses as its stack.
   * @details
   *   A stack grows down, from @ref GetTop towards lower addresses. The page
   *   below its last one is never mapped (see @ref AddressSpace), so a thread
   *   that uses too much stack faults instead of overwriting other memory.
   *
   *   The object owns the memory and frees it when it is destroyed. By then,
   *   nothing may be running on the stack.
   */
  class KernelStack {
    public:
      /**
       * @brief The number of pages in a stack (16 KiB).
       */
      static constexpr Size PageCount = 4;

      /**
       * @brief Creates the object without any memory; see @ref Allocate.
       */
      constexpr KernelStack() = default;

      /**
       * @brief Frees the stack's memory, if it has any.
       */
      ~KernelStack();

      KernelStack(const KernelStack&) = delete;
      KernelStack& operator=(const KernelStack&) = delete;

      /**
       * @brief Allocates the stack's memory.
       * @details Panics if the stack has memory already.
       * @param space The address space to take it from, which must outlive the
       *              stack.
       * @return Success, or @ref Error::OutOfMemory.
       */
      [[nodiscard]] Result<void> Allocate(KernelAddressSpace& space);

      /**
       * @brief Returns where the stack starts.
       * @return One past the stack's highest byte; page-aligned. Null if the
       *         stack has no memory.
       */
      [[nodiscard]] VirtualAddress GetTop() const;

      /**
       * @brief Tells whether an address is in the unmapped page below the
       *        stack, which a thread reaches by overflowing it.
       * @param address Any address.
       * @return `true` if it is; always `false` if the stack has no memory.
       */
      [[nodiscard]] bool IsInGuardPage(VirtualAddress address) const;

    private:
      /**
       * @brief The address space the memory came from.
       */
      KernelAddressSpace* Space = nullptr;

      /**
       * @brief The stack's lowest byte, or `nullptr` if it has no memory.
       */
      void* Memory = nullptr;
  };
}
