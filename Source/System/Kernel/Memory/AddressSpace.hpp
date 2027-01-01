/**
 * @file System/Kernel/Memory/AddressSpace.hpp
 * @brief Declares the base of every address space: a range of virtual
 *        addresses, a record of which parts are in use, and the page tables
 *        that map them.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>
#include <Memory/Page.hpp>
#include <Memory/PageCache.hpp>
#include <Memory/SlabCache.hpp>
#include <Memory/Types.hpp>
#include <Memory/VirtualRangeAllocator.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief What an address is to an address space.
   */
  enum class AddressKind {
    /**
     * @brief Not in the address space.
     */
    Outside,

    /**
     * @brief In a part of the address space that no range uses.
     */
    Unused,

    /**
     * @brief In one of a range's mapped pages.
     */
    Mapped,

    /**
     * @brief In the unmapped guard page after a range, or in the one at the
     *        start of the address space.
     */
    GuardPage,

    /**
     * @brief Can't tell, because the record of the ranges is being changed.
     */
    Unknown
  };

  /**
   * @brief Where an address falls in an @ref AddressSpace.
   */
  struct AddressDescription {
      /**
       * @brief What the address is.
       */
      AddressKind Kind = AddressKind::Outside;

      /**
       * @brief The first address of the range the address is in or guards;
       *        only for @ref AddressKind::Mapped and
       *        @ref AddressKind::GuardPage.
       */
      VirtualAddress RangeStart;

      /**
       * @brief
       *   The number of mapped pages in that range, less its guard page; only
       *   for @ref AddressKind::Mapped and @ref AddressKind::GuardPage. 0 for
       *   the guard page at the start of the address space, which follows no
       *   range.
       */
      Size RangePageCount = 0;
  };

  /**
   * @brief A range of virtual addresses and what is mapped in it.
   * @details
   *   This is the part every address space has in common. It hands out ranges
   *   of its addresses, each followed by an unmapped guard page, so that
   *   running off the end of a range faults instead of touching the next one.
   *   The address space's first page is a guard page too, so the page below
   *   any range is never mapped either, which a stack relies on. What the
   *   address space costs depends on what is in it, not on how many addresses
   *   it has.
   *
   *   It maps and unmaps single pages through the arch page tables it is
   *   given, and it can say what any address is, to explain a fault.
   *
   *   What the ranges are for is up to the derived class, which builds its
   *   own operations out of the protected functions here:
   *   @ref KernelAddressSpace for the kernel's own memory, and
   *   @ref UserAddressSpace for a program's.
   *
   *   An address space is never destroyed through this class, so its
   *   destructor is protected rather than virtual.
   */
  class AddressSpace {
    public:
      /**
       * @brief Counts the pages of the address space not in use.
       * @return The number of free pages of address space.
       */
      [[nodiscard]] Size GetFreePageCount() const;

      /**
       * @brief Tells where an address falls in the address space, to explain
       *        a fault.
       * @details
       *   Works wherever the fault happened: if that was while the ranges were
       *   being changed, the answer is @ref AddressKind::Unknown. Before
       *   @ref Initialize, every address is @ref AddressKind::Outside.
       * @param address Any address.
       * @return Where the address falls.
       */
      [[nodiscard]] AddressDescription DescribeAddress(
        VirtualAddress address
      ) const;

      /**
       * @brief Checks the record of the ranges; panics on an inconsistency.
       */
      void Verify() const;

      /**
       * @brief Makes the processor use this address space.
       * @details
       *   The kernel's own addresses are the same in every address space, so
       *   the caller continues as before. For the @ref Scheduler, which
       *   switches to the address space of the thread it runs.
       */
      void Activate() const;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~AddressSpace() = default;

      /**
       * @brief Starts managing the addresses that a set of page tables can
       *        map, with all of them free but the first page, a guard page.
       * @details Call once, after the page tables are initialized.
       * @param table
       *   The arch page tables that map this address space. Their range is
       *   the address space's range. They must outlive it.
       * @param pageCache
       *   The cache that frames for the address space come from. It must
       *   outlive the address space.
       * @param recordCache
       *   The cache that the records of the ranges come from; see
       *   @ref VirtualRangeAllocator::Initialize. It must outlive the address
       *   space.
       * @return
       *   Success, or @ref Error::OutOfMemory. The address space can't be used
       *   then.
       */
      [[nodiscard]] Result<void> Initialize(
        Arch::PageTable& table,
        PageCache& pageCache,
        SlabCache& recordCache
      );

      /**
       * @brief Frees every range, which must all be from @ref AllocateRange.
       * @details For the destructor of a derived class. Does nothing if
       *          @ref Initialize did not succeed.
       */
      void Destroy();

      /**
       * @brief Returns the cache that frames for the address space come from.
       * @return The cache passed to @ref Initialize.
       */
      [[nodiscard]] PageCache& GetPageCache() const {
        return *Pages;
      }

      /**
       * @brief Reserves a range of addresses with a guard page after it.
       * @details Maps nothing; see @ref MapFrame.
       * @param pageCount The number of pages to map in the range.
       * @return
       *   The range's first address, an error from
       *   @ref VirtualRangeAllocator::Allocate, or @ref Error::OutOfMemory if
       *   there is no memory for page tables.
       */
      [[nodiscard]] Result<VirtualAddress> Reserve(Size pageCount);

      /**
       * @brief Gives a range from @ref Reserve back, guard page included.
       * @details Unmaps nothing: the caller unmaps the range's pages first.
       *          Panics if `start` is not the start of a range in use.
       * @param start The range's first address.
       */
      void Release(VirtualAddress start);

      /**
       * @brief Reserves a range and maps a fresh frame to each of its pages,
       *        from any zone, HighMem first.
       * @tparam PrepareType The type of `prepare`, which takes a `Page&` and
       *                     returns a `bool`.
       * @param pageCount The number of pages.
       * @param options How to map them.
       * @param prepare
       *   Called with each page before it is mapped, while nothing else can
       *   reach it. Returns `false` if it ran out of memory.
       * @return The range's first address, or an error from @ref Reserve;
       *         @ref Error::OutOfMemory also if the frames run out.
       */
      template<typename PrepareType>
      [[nodiscard]] Result<VirtualAddress> AllocateRange(
        Size pageCount,
        Arch::MappingOptions options,
        PrepareType prepare
      ) {
        Result<VirtualAddress> range = Reserve(pageCount);

        if (range) {
          VirtualAddress start = range.GetValue();

          for (Size index = 0; index < pageCount; ++index) {
            Page* page = Pages->AllocatePage(MemoryZone::HighMem);

            if (page == nullptr || !prepare(*page)) {
              if (page != nullptr) {
                Pages->FreePage(page);
              }

              FreeRange(start, index);

              return Result<VirtualAddress>::Failure(Error::OutOfMemory);
            } else {
              // Marks the frame as ours, which tells an allocation from other
              // mappings.
              page->Owner = this;

              MapFrame(
                start + index * PageSize,
                Pages->GetDatabase().GetAddress(*page),
                options
              );
            }
          }
        }

        return range;
      }

      /**
       * @brief Unmaps the first pages of a range from @ref AllocateRange, frees
       *        their frames, and releases the range.
       * @param start The range's first address.
       * @param pageCount How many of its pages are mapped.
       */
      void FreeRange(VirtualAddress start, Size pageCount);

      /**
       * @brief Tells whether a page belongs to a range from
       *        @ref AllocateRange.
       * @param page The page.
       * @return `true` if it does.
       */
      [[nodiscard]] bool Owns(const Page& page) const {
        return page.Owner == this;
      }

      /**
       * @brief Tells whether an address is in the address space.
       * @param address The address.
       * @return `true` if it is, whether or not a range uses it.
       */
      [[nodiscard]] bool Contains(VirtualAddress address) const;

      /**
       * @brief Looks for a range by its start, which need not be right.
       * @param start Any address.
       * @return The pages in the range, less its guard page, or
       *         @ref Error::NotFound if no range in use starts there.
       */
      [[nodiscard]] Result<Size> FindMappedPageCount(
        VirtualAddress start
      ) const;

      /**
       * @brief Counts the mapped bytes from an address to the end of its range.
       * @param address Any address.
       * @return The number of bytes, or 0 if the address is not in a mapped
       *         page.
       */
      [[nodiscard]] Size CountMappedBytes(VirtualAddress address) const;

      /**
       * @brief Returns the number of pages a range in use has for mapping.
       * @details Panics if `start` is not the start of a range in use.
       * @param start The range's first address.
       * @return The pages in the range, less its guard page.
       */
      [[nodiscard]] Size GetMappedPageCount(VirtualAddress start) const;

      /**
       * @brief Maps one page of the address space to a physical frame.
       * @details Panics if either address is not page-aligned, or `address`
       *          is outside the address space or already mapped.
       * @param address The page to map.
       * @param frame The frame to map it to.
       * @param options How to map it.
       */
      void MapFrame(
        VirtualAddress address,
        PhysicalAddress frame,
        Arch::MappingOptions options = {}
      );

      /**
       * @brief Removes the mapping of one page of the address space.
       * @details Panics if `address` is not page-aligned, is outside the
       *          address space, or is not mapped.
       * @param address The page to unmap.
       */
      void UnmapFrame(VirtualAddress address);

      /**
       * @brief Returns the page that a mapped address maps to.
       * @details Panics if the address is not mapped.
       * @param address A mapped page of the address space.
       * @return The page, or `nullptr` if the frame is outside the page frame
       *         database, as device memory may be.
       */
      [[nodiscard]] Page* GetMappedPage(VirtualAddress address) const;

    private:
      /**
       * @brief The arch page tables that map the address space.
       */
      Arch::PageTable* Table = nullptr;

      /**
       * @brief The cache that frames for the address space come from.
       */
      PageCache* Pages = nullptr;

      /**
       * @brief Which ranges of the address space are in use.
       */
      VirtualRangeAllocator Ranges;
  };
}
