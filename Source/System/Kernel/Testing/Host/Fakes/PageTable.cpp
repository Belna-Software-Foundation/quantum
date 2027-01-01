/**
 * @file System/Kernel/Testing/Host/Fakes/PageTable.cpp
 * @brief Implements the host fake of the arch page tables, mapping pages of
 *        the fake physical memory file into a reserved area.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <mutex>
#include <optional>
#include <sys/mman.h>
#include <vector>

#include <Arch/x86/Memory/PageTable.hpp>
#include <Arch/x86/Memory/UserPageTable.hpp>
#include <Memory/PageAllocator.hpp>
#include <Panic.hpp>
#include <Testing/Host/Fakes/FakePageTable.hpp>
#include <Testing/Host/Fakes/FakePhysicalMemory.hpp>

namespace {
  using Kernel::Page;
  using Kernel::PageSize;
  using Kernel::PhysicalAddress;
  using Kernel::VirtualAddress;

  /**
   * @brief How many pages one fake table maps, as on i586.
   */
  constexpr Size PagesPerTable = 1024;

  /**
   * @brief What one page is mapped to.
   */
  struct FakeMapping {
      /**
       * @brief The frame.
       */
      PhysicalAddress Frame;

      /**
       * @brief Whether the page may be written to.
       */
      bool IsWritable;
  };

  /**
   * @brief Guards all mappings.
   */
  std::mutex Lock;

  /**
   * @brief Reserves an area of host addresses as inaccessible memory.
   * @details Panics if the reservation fails.
   * @param bytes The size of the area.
   * @return The start of the area.
   */
  UInt8* ReserveArea(Size bytes) {
    void* area = mmap(
      nullptr,
      bytes,
      PROT_NONE,
      MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE,
      -1,
      0
    );

    if (area == MAP_FAILED) {
      Kernel::Panic("fake PageTable: cannot reserve an area");
    } else {
      return static_cast<UInt8*>(area);
    }
  }

  /**
   * @brief Returns the kernel's area, reserving it on first use.
   * @return The start of the area.
   */
  UInt8* KernelArea() {
    static UInt8* const area = ReserveArea(
      Kernel::Testing::FakeMappingAreaSize
    );

    return area;
  }

  /**
   * @brief Returns the area of every user address space, reserving it on first
   *        use.
   * @return The start of the area.
   */
  UInt8* UserArea() {
    static UInt8* const area = ReserveArea(Kernel::Testing::FakeUserAreaSize);

    return area;
  }

  /**
   * @brief The fake of one set of page tables; what a table's root points to.
   * @details The host maps the pages of a set only while it is active, so that
   *          user address spaces can share their addresses.
   */
  class FakeTables {
    public:
      /**
       * @brief Creates tables that map nothing.
       * @param area The start of the addresses they map.
       * @param bytes The number of addresses.
       * @param isActive Whether they are active from the start.
       */
      FakeTables(UInt8* area, Size bytes, bool isActive)
        : Tables(bytes / PageSize / PagesPerTable),
          Area(area),
          Mappings(bytes / PageSize),
          IsActive(isActive) {}

      /**
       * @brief Returns the mapping of an address.
       * @details Panics if the address is outside the area, as the kernel
       *          does.
       * @param address The address.
       * @return The mapping of its page, which may be empty.
       */
      std::optional<FakeMapping>& Find(VirtualAddress address) {
        VirtualAddress start = VirtualAddress::FromPointer(Area);

        if (
          address < start ||
          !(address < start + Mappings.size() * PageSize)
        ) {
          Kernel::Panic("PageTable: the address is outside the range");
        } else {
          return Mappings[Size(address - start) / PageSize];
        }
      }

      /**
       * @brief Makes the host map a page as the tables say.
       * @details Does nothing while the tables are not active. Panics if the
       *          host refuses.
       * @param address The page.
       */
      void Show(VirtualAddress address) {
        const std::optional<FakeMapping>& mapping = Find(address);

        if (IsActive) {
          void* result = mapping.has_value()
            ? mmap(
                address.ToPointer<void>(),
                PageSize,
                mapping->IsWritable ? PROT_READ | PROT_WRITE : PROT_READ,
                MAP_SHARED | MAP_FIXED,
                Kernel::Testing::GetFakePhysicalMemoryFile(),
                static_cast<off_t>(mapping->Frame.GetValue())
              )
            : mmap(
                address.ToPointer<void>(),
                PageSize,
                PROT_NONE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED,
                -1,
                0
              );

          if (result == MAP_FAILED) {
            Kernel::Panic("fake PageTable: cannot change a mapping");
          }
        }
      }

      /**
       * @brief Makes the tables active or not.
       * @param isActive Whether the host maps their pages from now on.
       */
      void SetActive(bool isActive) {
        VirtualAddress start = VirtualAddress::FromPointer(Area);

        if (IsActive && !isActive) {
          mmap(
            Area,
            Mappings.size() * PageSize,
            PROT_NONE,
            MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED,
            -1,
            0
          );
        }

        IsActive = isActive;

        for (Size index = 0; index < Mappings.size(); ++index) {
          if (Mappings[index].has_value()) {
            Show(start + index * PageSize);
          }
        }
      }

      /**
       * @brief Unmaps every page.
       */
      void Reset() {
        VirtualAddress start = VirtualAddress::FromPointer(Area);

        for (Size index = 0; index < Mappings.size(); ++index) {
          if (Mappings[index].has_value()) {
            Mappings[index].reset();
            Show(start + index * PageSize);
          }
        }
      }

      /**
       * @brief Counts the mapped pages.
       * @return The number.
       */
      Size GetMappedCount() const {
        Size count = 0;

        for (const std::optional<FakeMapping>& mapping : Mappings) {
          count += mapping.has_value() ? 1 : 0;
        }

        return count;
      }

      /**
       * @brief The page allocated for each table, as the kernel would, or
       *        `nullptr`. Only for user tables.
       */
      std::vector<Page*> Tables;

      /**
       * @brief The page allocated for the top-level table. Only for user
       *        tables.
       */
      Page* Directory = nullptr;

    private:
      /**
       * @brief The start of the addresses the tables map.
       */
      UInt8* Area;

      /**
       * @brief What each page of the area is mapped to, if anything.
       */
      std::vector<std::optional<FakeMapping>> Mappings;

      /**
       * @brief Whether the host maps the pages.
       */
      bool IsActive;
  };

  /**
   * @brief Returns the kernel's tables, creating them on first use.
   * @return The tables, which are always active.
   */
  FakeTables& KernelTables() {
    static FakeTables tables(
      KernelArea(),
      Kernel::Testing::FakeMappingAreaSize,
      true
    );

    return tables;
  }

  /**
   * @brief The active user tables, or `nullptr` while only the kernel's are.
   */
  FakeTables* ActiveUserTables = nullptr;

  /**
   * @brief Returns the fake behind a root.
   * @details Panics if there is none, as before
   *          @ref Kernel::Arch::x86::UserPageTable::Create.
   * @param root The root.
   * @return The tables.
   */
  FakeTables& TablesOf(void* root) {
    if (root == nullptr) {
      Kernel::Panic("fake PageTable: used before Create");
    } else {
      return *static_cast<FakeTables*>(root);
    }
  }
}

namespace Kernel::Arch::x86 {
  PageTable KernelPageTable {
    &KernelTables(),
    VirtualAddress::FromPointer(KernelArea()),
    VirtualAddress::FromPointer(KernelArea()) + Testing::FakeMappingAreaSize
  };

  void PageTable::Initialize(PageAllocator&) {}

  Result<void> PageTable::Prepare(VirtualAddress start, Size pageCount) {
    std::lock_guard guard(Lock);
    FakeTables& tables = TablesOf(Root);

    static_cast<void>(tables.Find(start));
    static_cast<void>(tables.Find(start + (pageCount - 1) * PageSize));

    // The kernel's tables were all allocated at boot.
    if (Allocator != nullptr) {
      Size first = Size(start - Start) / PageSize;

      for (
        Size index = first / PagesPerTable;
        index <= (first + pageCount - 1) / PagesPerTable;
        ++index
      ) {
        if (tables.Tables[index] == nullptr) {
          tables.Tables[index] =
            Allocator->AllocatePages(0, MemoryZone::Normal);
        }

        if (tables.Tables[index] == nullptr) {
          return Result<void>::Failure(Error::OutOfMemory);
        }
      }
    }

    return Result<void>::Success();
  }

  void PageTable::Map(
    VirtualAddress address,
    PhysicalAddress physical,
    MappingOptions options
  ) {
    std::lock_guard guard(Lock);
    FakeTables& tables = TablesOf(Root);
    std::optional<FakeMapping>& mapping = tables.Find(address);

    if (!address.IsAligned(PageSize) || !physical.IsAligned(PageSize)) {
      Panic("PageTable::Map: the addresses are not page-aligned");
    } else if (mapping.has_value()) {
      Panic("PageTable::Map: the address is already mapped");
    } else if (physical.GetValue() >= Testing::FakePhysicalMemorySize) {
      Panic("fake PageTable: the frame is outside fake physical memory");
    } else if (
      Allocator != nullptr &&
      tables.Tables[Size(address - Start) / PageSize / PagesPerTable] == nullptr
    ) {
      Panic("PageTable: there is no table for the address");
    } else {
      mapping = FakeMapping {physical, options.Writable};
      tables.Show(address);
    }
  }

  void PageTable::Unmap(VirtualAddress address) {
    std::lock_guard guard(Lock);
    FakeTables& tables = TablesOf(Root);
    std::optional<FakeMapping>& mapping = tables.Find(address);

    if (!address.IsAligned(PageSize)) {
      Panic("PageTable::Unmap: the address is not page-aligned");
    } else if (!mapping.has_value()) {
      Panic("PageTable::Unmap: the address is not mapped");
    } else {
      mapping.reset();
      tables.Show(address);
    }
  }

  Result<PhysicalAddress> PageTable::Translate(VirtualAddress address) const {
    std::lock_guard guard(Lock);
    const std::optional<FakeMapping>& mapping = TablesOf(Root).Find(address);

    if (!mapping.has_value()) {
      return Result<PhysicalAddress>::Failure(Error::NotFound);
    } else {
      return Result<PhysicalAddress>::Success(
        mapping->Frame + address.GetValue() % PageSize
      );
    }
  }

  bool PageTable::IsWritable(VirtualAddress address) const {
    std::lock_guard guard(Lock);
    const std::optional<FakeMapping>& mapping = TablesOf(Root).Find(address);

    return mapping.has_value() && mapping->IsWritable;
  }

  void PageTable::Activate() const {
    std::lock_guard guard(Lock);
    FakeTables* tables = &TablesOf(Root);

    if (ActiveUserTables != nullptr) {
      ActiveUserTables->SetActive(false);
      ActiveUserTables = nullptr;
    }

    if (tables != &KernelTables()) {
      tables->SetActive(true);
      ActiveUserTables = tables;
    }
  }

  UserPageTable::UserPageTable()
    : PageTable(
        nullptr,
        VirtualAddress::FromPointer(UserArea()),
        VirtualAddress::FromPointer(UserArea()) + Testing::FakeUserAreaSize
      ) {}

  UserPageTable::~UserPageTable() {
    if (Root != nullptr) {
      std::lock_guard guard(Lock);
      FakeTables* tables = &TablesOf(Root);

      if (tables == ActiveUserTables) {
        Panic("UserPageTable: destroyed while the processor uses it");
      } else {
        for (Page* table : tables->Tables) {
          if (table != nullptr) {
            Allocator->FreePages(table, 0);
          }
        }

        Allocator->FreePages(tables->Directory, 0);

        delete tables;
      }
    }
  }

  Result<void> UserPageTable::Create(PageAllocator& allocator) {
    if (Root != nullptr) {
      Panic("UserPageTable::Create: called twice");
    } else {
      Page* directory = allocator.AllocatePages(0, MemoryZone::Normal);

      if (directory == nullptr) {
        return Result<void>::Failure(Error::OutOfMemory);
      } else {
        auto* tables =
          new FakeTables(UserArea(), Testing::FakeUserAreaSize, false);

        tables->Directory = directory;
        Allocator = &allocator;
        Root = tables;

        return Result<void>::Success();
      }
    }
  }
}

namespace Kernel::Testing {
  void ResetFakeMappingArea() {
    std::lock_guard guard(Lock);

    KernelTables().Reset();
  }

  Size GetFakeMappedPageCount() {
    std::lock_guard guard(Lock);

    return KernelTables().GetMappedCount();
  }
}
