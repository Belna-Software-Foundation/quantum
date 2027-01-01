/**
 * @file System/Kernel/Arch/x86/Memory/UserPageTable.hpp
 * @brief Declares the page tables of a user address space.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch/x86/Memory/PageTable.hpp>
#include <Result.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The page tables of one user address space.
   * @details
   *   Their range is the user area, the part of the addresses that user code
   *   can access. The rest is the kernel's, and is the same in every address
   *   space: the kernel keeps running, on the same stack, when another one
   *   becomes active. User code can't access that part.
   *
   *   The object owns its tables and frees them when it is destroyed. What
   *   pages are mapped to is not its own, and is not freed.
   */
  class UserPageTable final : public PageTable {
    public:
      /**
       * @brief Creates the object, without any tables; see @ref Create.
       */
      UserPageTable();

      /**
       * @brief Frees the tables.
       * @details Panics if the processor is using them.
       */
      ~UserPageTable();

      UserPageTable(const UserPageTable&) = delete;
      UserPageTable& operator=(const UserPageTable&) = delete;

      /**
       * @brief Allocates the top-level table, with nothing mapped in the user
       *        area.
       * @details Needs the kernel's own tables to be complete; see
       *          @ref PageTable::Initialize. Panics if called again after
       *          it succeeded.
       * @param allocator The allocator to take all tables from. It must outlive
       *                  this object.
       * @return Success, or @ref Error::OutOfMemory.
       */
      [[nodiscard]] Result<void> Create(PageAllocator& allocator);
  };
}
