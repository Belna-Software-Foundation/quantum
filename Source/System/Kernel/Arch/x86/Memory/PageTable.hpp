/**
 * @file System/Kernel/Arch/x86/Memory/PageTable.hpp
 * @brief Declares the page tables of an address space, which map its pages to
 *        physical frames one at a time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>
#include <Result.hpp>

namespace Kernel {
  class PageAllocator;
}

namespace Kernel::Arch::x86 {
  /**
   * @brief How @ref PageTable::Map maps a page.
   */
  struct MappingOptions {
      /**
       * @brief Whether the page may be written to.
       */
      bool Writable = true;

      /**
       * @brief Whether the processor bypasses its caches for the page, as
       *        device memory needs.
       */
      bool Uncached = false;
  };

  /**
   * @brief
   *   The page tables of one address space: what the processor follows to turn
   *   a virtual address into a physical one.
   * @details
   *   An object maps single 4 KiB pages within one range of addresses, which
   *   it is created with. @ref Prepare allocates the tables for some of them,
   *   so that mapping never allocates. Callers choose the addresses they map
   *   within the range; nothing here hands them out. That is the job of
   *   @ref Kernel::AddressSpace.
   *
   *   @ref KernelPageTable is the kernel's own. Its tables are all allocated
   *   once, by @ref Initialize. Each @ref UserPageTable is for one user address
   *   space.
   *
   *   Not safe to use for the same addresses from two places at once; the user
   *   locks.
   * @warning
   *   Unmapping flushes only this processor's TLB. Once other processors run,
   *   they must be told to flush too.
   */
  class PageTable {
    public:
      /**
       * @brief Creates the object for an existing top-level table, without
       *        touching it.
       * @param root
       *   The top-level table, reached through the direct map. Its layout
       *   depends on the processor: on i586 it is a page directory.
       * @param start The first address this object may map; page-aligned.
       * @param end One past the last address it may map; page-aligned.
       */
      constexpr PageTable(void* root, VirtualAddress start, VirtualAddress end)
        : Root(root), Start(start), End(end) {}

      /**
       * @brief Allocates and installs the kernel's tables for the whole range.
       * @details Call once, after the page allocator is initialized. Panics if
       *          it runs out of memory or is called twice.
       * @param allocator The allocator to take the tables from.
       */
      void Initialize(PageAllocator& allocator);

      /**
       * @brief Makes sure that there are tables for some pages, so that they
       *        can be mapped.
       * @details Panics if any of the pages is outside the range.
       * @param start The first page.
       * @param pageCount The number of pages, at least 1.
       * @return
       *   Success, or @ref Error::OutOfMemory. Tables that were allocated
       *   before memory ran out stay, for later use.
       */
      [[nodiscard]] Result<void> Prepare(VirtualAddress start, Size pageCount);

      /**
       * @brief Returns the first address of the range.
       * @return The start of the range; page-aligned.
       */
      [[nodiscard]] VirtualAddress GetStart() const {
        return Start;
      }

      /**
       * @brief Returns the end of the range.
       * @return One past the range's last byte; page-aligned.
       */
      [[nodiscard]] VirtualAddress GetEnd() const {
        return End;
      }

      /**
       * @brief Tells whether an address is in the range.
       * @param address The address.
       * @return `true` if this object can map the address's page.
       */
      [[nodiscard]] bool Contains(VirtualAddress address) const {
        return Start <= address && address < End;
      }

      /**
       * @brief Maps one page of the range to a physical frame.
       * @details Panics if either address is not page-aligned, `address` is
       *          outside the range or already mapped, or @ref Prepare was not
       *          called for it.
       * @param address The page to map.
       * @param physical The frame to map it to.
       * @param options How to map it.
       */
      void Map(
        VirtualAddress address,
        PhysicalAddress physical,
        MappingOptions options = {}
      );

      /**
       * @brief Removes the mapping of one page of the range.
       * @details Panics if `address` is not page-aligned, is outside the
       *          range, or is not mapped.
       * @param address The page to unmap.
       */
      void Unmap(VirtualAddress address);

      /**
       * @brief Looks up the physical address an address of the range maps to.
       * @details Panics if `address` is outside the range.
       * @param address Any address in the range.
       * @return The physical address, or @ref Error::NotFound if its page is
       *         not mapped.
       */
      [[nodiscard]] Result<PhysicalAddress> Translate(
        VirtualAddress address
      ) const;

      /**
       * @brief Tells whether the page of an address may be written to.
       * @details Panics if `address` is outside the range.
       * @param address Any address in the range.
       * @return `true` if the page is mapped, and mapped as writable.
       */
      [[nodiscard]] bool IsWritable(VirtualAddress address) const;

      /**
       * @brief Returns the physical address of the top-level table.
       * @return The address the processor is given to use these tables.
       */
      [[nodiscard]] PhysicalAddress GetRootAddress() const;

      /**
       * @brief Makes the processor translate addresses with these tables.
       */
      void Activate() const;

    protected:
      /**
       * @brief The top-level table, reached through the direct map, or
       *        `nullptr` if there is none yet.
       */
      void* Root;

      /**
       * @brief The allocator that tables come from, or `nullptr` if it is not
       *        known yet.
       */
      PageAllocator* Allocator = nullptr;

    private:
      /**
       * @brief The first address this object may map.
       */
      VirtualAddress Start;

      /**
       * @brief One past the last address this object may map.
       */
      VirtualAddress End;
  };

  /**
   * @brief The kernel's page tables.
   * @details
   *   Constant initialized: no constructor runs for globals. Its range is the
   *   kernel's mapping area, the part of the kernel's addresses above the
   *   direct map. The direct map itself is in the same tables, but
   *   @ref PhysicalMemory::InitializeDirectMap sets it up, and it never
   *   changes.
   *
   *   Once @ref PageTable::Initialize has run, the top-level entries for the
   *   kernel's addresses never change again, so the tables of every address
   *   space can share them.
   */
  extern PageTable KernelPageTable;
}
