/**
 * @file System/Kernel/Memory/SlabCache.cpp
 * @brief Implements the slab cache, which allocates objects of one size and
 *        keeps freed ones ready for reuse.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Debug.hpp>
#include <Memory/SlabCache.hpp>
#include <New.hpp>
#include <Panic.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Slabs are at most `2^3` = 8 pages.
     */
    constexpr UInt32 MaximumSlabOrder = 3;

    /**
     * @brief A slab should hold at least this many objects (and waste at most
     *        `1/WasteDivisor` of its bytes).
     */
    constexpr Size MinimumObjectsPerSlab = 8;

    /**
     * @brief A slab should waste at most `1/WasteDivisor` of its bytes (and
     *        hold at least @ref MinimumObjectsPerSlab objects).
     */
    constexpr Size WasteDivisor = 8;

    /**
     * @brief Fully free slabs kept for reuse; more are given back to the page
     *        allocator as soon as they empty.
     */
    constexpr Size MaximumEmptySlabs = 1;

    /**
     * @brief Written over free objects in debug builds.
     */
    constexpr UInt8 PoisonByte = 0x6B;

    /**
     * @brief Bits in one word of a slab's allocated-object bitmap.
     */
    constexpr Size BitsPerWord = 32;

    /**
     * @brief Rounds a value up to a multiple of an alignment.
     * @param value The value to round.
     * @param alignment The alignment, a power of two.
     * @return The smallest multiple of `alignment` not below `value`.
     */
    constexpr Size RoundUp(Size value, Size alignment) {
      return (value + alignment - 1) & ~(alignment - 1);
    }

    /**
     * @brief Tells whether a value is a power of two.
     * @param value The value to test.
     * @return `true` if `value` is a nonzero power of two.
     */
    constexpr bool IsPowerOfTwo(Size value) {
      return value != 0 && (value & (value - 1)) == 0;
    }

    /**
     * @brief Atomically increments a statistics counter in debug builds;
     *        does nothing otherwise.
     * @param counter The counter to increment.
     */
    void Increment(Size& counter) {
      if constexpr (IsDebugBuild) {
        __atomic_add_fetch(&counter, 1, __ATOMIC_RELAXED);
      }
    }
  }

  void SlabCache::Initialize(const Options& options, PageCache& pageCache) {
    if (
      options.ObjectSize == 0 ||
      !IsPowerOfTwo(options.Alignment) ||
      options.Alignment > PageSize
    ) {
      Panic("SlabCache: invalid object size or alignment");
    } else {
      Name = options.Name;
      ObjectSize = options.ObjectSize;
      Constructor = options.Constructor;
      MagazineCache = options.Magazines;
      Pages = &pageCache;

      // A free object holds the free-list link. With a constructor it goes
      // just past the object, so it never overwrites constructed state.
      FreeLinkOffset = options.Constructor != nullptr
        ? RoundUp(ObjectSize, sizeof(void*))
        : 0;
      Stride = RoundUp(
        FreeLinkOffset + sizeof(void*) > ObjectSize
          ? FreeLinkOffset + sizeof(void*)
          : ObjectSize,
        options.Alignment
      );

      // Take the smallest slab that holds enough objects without wasting too
      // much; failing that, the largest.
      for (UInt32 order = 0; order <= MaximumSlabOrder; ++order) {
        Size slabBytes = PageSize << order;
        Size bitmapWords = IsDebugBuild
          ? (slabBytes / Stride + BitsPerWord - 1) / BitsPerWord
          : 0;
        Size header = RoundUp(
          sizeof(Slab) + bitmapWords * sizeof(UInt32),
          options.Alignment
        );

        if (header >= slabBytes) {
          continue;
        } else {
          Size objects = (slabBytes - header) / Stride;
          Size waste = slabBytes - header - objects * Stride;

          SlabOrder = order;
          ObjectsPerSlab = objects;
          FirstObjectOffset = header;

          if (
            objects >= MinimumObjectsPerSlab &&
            waste * WasteDivisor <= slabBytes
          ) {
            break;
          }
        }
      }

      if (ObjectsPerSlab == 0) {
        Panic("SlabCache: objects are too large for a slab");
      }
    }
  }

  void* SlabCache::Allocate() {
    void* object = nullptr;

    if (MagazineCache != nullptr) {
      CPUMagazines& cpu = GetCurrentCPUMagazines();
      SpinlockGuard guard(cpu.Lock);

      object = TakeFromMagazines(cpu);
    }

    if (object == nullptr) {
      SpinlockGuard guard(SlabLock);

      object = AllocateFromSlabs();
    }

    if (object == nullptr) {
      return nullptr;
    } else {
      CheckAllocate(object);
      Increment(Counters.Allocations);

      return object;
    }
  }

  void SlabCache::Free(void* object) {
    if (object == nullptr) {
      Panic("SlabCache::Free: the object is null");
    } else {
      CheckFree(object);
      Increment(Counters.Frees);

      if (MagazineCache != nullptr) {
        CPUMagazines& cpu = GetCurrentCPUMagazines();
        SpinlockGuard guard(cpu.Lock);

        if (PutInMagazines(cpu, object)) {
          return;
        }
      }

      SpinlockGuard guard(SlabLock);

      FreeToSlabs(object);
    }
  }

  Size SlabCache::Reclaim() {
    Size slabsBefore = GetSlabCount();

    // Collect every magazine, then hand their objects back to the slabs.
    for (CPUMagazines& cpu : CPUs) {
      Magazine* loaded;
      Magazine* previous;

      {
        SpinlockGuard guard(cpu.Lock);

        loaded = cpu.Loaded;
        previous = cpu.Previous;
        cpu.Loaded = nullptr;
        cpu.Previous = nullptr;
      }

      ReturnMagazine(loaded);
      ReturnMagazine(previous);
    }

    Magazine* full;
    Magazine* empty;

    {
      SpinlockGuard guard(DepotLock);

      full = FullMagazines;
      empty = EmptyMagazines;
      FullMagazines = nullptr;
      EmptyMagazines = nullptr;
    }

    Magazine* depotLists[] = {full, empty};

    for (Magazine* magazine : depotLists) {
      while (magazine != nullptr) {
        Magazine* next = magazine->Next;

        ReturnMagazine(magazine);

        magazine = next;
      }
    }

    {
      SpinlockGuard guard(SlabLock);

      while (SlabLists[Empty].Head != nullptr) {
        DestroySlab(*SlabLists[Empty].Head);
      }
    }

    Size slabsAfter = GetSlabCount();

    return slabsBefore > slabsAfter
      ? (slabsBefore - slabsAfter) * GetPagesPerSlab()
      : 0;
  }

  Size SlabCache::GetSlabCount() const {
    SpinlockGuard guard(SlabLock);

    return SlabLists[Empty].Count + SlabLists[Partial].Count +
           SlabLists[Full].Count;
  }

  Size SlabCache::GetMagazineObjectCount() const {
    Size total = 0;

    for (const CPUMagazines& cpu : CPUs) {
      SpinlockGuard guard(cpu.Lock);

      const Magazine* magazines[] = {cpu.Loaded, cpu.Previous};

      for (const Magazine* magazine : magazines) {
        total += magazine != nullptr ? magazine->Count : 0;
      }
    }

    SpinlockGuard guard(DepotLock);

    for (
      const Magazine* magazine = FullMagazines;
      magazine != nullptr;
      magazine = magazine->Next
    ) {
      total += magazine->Count;
    }

    return total;
  }

  SlabCache::Statistics SlabCache::GetStatistics() const {
    Statistics copy;

    copy.Allocations =
      __atomic_load_n(&Counters.Allocations, __ATOMIC_RELAXED);
    copy.Frees = __atomic_load_n(&Counters.Frees, __ATOMIC_RELAXED);
    copy.SlabsCreated =
      __atomic_load_n(&Counters.SlabsCreated, __ATOMIC_RELAXED);
    copy.SlabsDestroyed =
      __atomic_load_n(&Counters.SlabsDestroyed, __ATOMIC_RELAXED);

    return copy;
  }

  void SlabCache::Verify() const {
    {
      SpinlockGuard guard(SlabLock);

      for (UInt32 state = Empty; state <= Full; ++state) {
        const SlabList& list = SlabLists[state];
        Size count = 0;
        const Slab* previous = nullptr;

        for (Slab* slab = list.Head; slab != nullptr; slab = slab->Next) {
          if (slab->Previous != previous) {
            Panic("SlabCache::Verify: broken slab list links");
          } else if (GetState(*slab) != state) {
            Panic("SlabCache::Verify: slab is on the wrong list");
          } else {
            // The free list holds exactly the objects not in use, each one a
            // distinct object of this slab.
            Size freeCount = 0;

            for (
              void* object = slab->FreeList;
              object != nullptr;
              object = GetFreeLink(object)
            ) {
              Size index = GetIndexInSlab(*slab, object);

              if constexpr (IsDebugBuild) {
                UInt32 word = AllocatedBitmap(*slab)[index / BitsPerWord];

                if ((word & (UInt32(1) << (index % BitsPerWord))) != 0) {
                  Panic("SlabCache::Verify: free object is marked allocated");
                }
              }

              if (++freeCount > ObjectsPerSlab) {
                Panic("SlabCache::Verify: slab free list has a cycle");
              }
            }

            if (freeCount + slab->InUse != ObjectsPerSlab) {
              Panic("SlabCache::Verify: slab in-use count is wrong");
            } else {
              ++count;
              previous = slab;
            }
          }
        }

        if (count != list.Count) {
          Panic("SlabCache::Verify: slab list count is wrong");
        }
      }
    }

    // Magazines hold free objects of this cache, and the depot's are full.
    auto verifyMagazine = [&](const Magazine* magazine) {
      if (magazine->Count > MagazineCapacity) {
        Panic("SlabCache::Verify: magazine is over capacity");
      } else {
        for (Size index = 0; index < magazine->Count; ++index) {
          static_cast<void>(GetSlab(magazine->Objects[index]));
        }
      }
    };

    for (const CPUMagazines& cpu : CPUs) {
      SpinlockGuard guard(cpu.Lock);

      const Magazine* magazines[] = {cpu.Loaded, cpu.Previous};

      for (const Magazine* magazine : magazines) {
        if (magazine != nullptr) {
          verifyMagazine(magazine);
        }
      }
    }

    SpinlockGuard guard(DepotLock);

    for (
      const Magazine* magazine = FullMagazines;
      magazine != nullptr;
      magazine = magazine->Next
    ) {
      if (magazine->Count != MagazineCapacity) {
        Panic("SlabCache::Verify: depot magazine is not full");
      } else {
        verifyMagazine(magazine);
      }
    }

    for (
      const Magazine* magazine = EmptyMagazines;
      magazine != nullptr;
      magazine = magazine->Next
    ) {
      if (magazine->Count != 0) {
        Panic("SlabCache::Verify: depot magazine is not empty");
      }
    }
  }

  bool SlabCache::Poisons() const {
    // Poisoning would destroy the state a constructor set up.
    return IsDebugBuild && Constructor == nullptr;
  }

  SlabCache::Slab& SlabCache::GetSlab(void* object) const {
    PhysicalAddress physical =
      Arch::PhysicalMemory::ToPhysical(VirtualAddress::FromPointer(object));
    const PageFrameDatabase& database = Pages->GetAllocator().GetDatabase();
    PageFrameNumber frame = PageFrameNumber::Containing(physical);

    if (!database.Contains(frame)) {
      Panic("SlabCache: the object is not in managed memory");
    } else {
      const Page& page = database.GetPage(frame);

      if (!page.Has(Page::Slab) || page.Owner != this) {
        Panic("SlabCache: the object does not belong to this cache");
      } else {
        // Slabs are naturally aligned blocks, so the header is at the
        // slab-sized boundary below the object.
        Size slabBytes = PageSize << SlabOrder;
        PhysicalAddress start = physical.AlignDown(slabBytes);

        return *Arch::PhysicalMemory::ToVirtual(start).ToPointer<Slab>();
      }
    }
  }

  Size SlabCache::GetIndexInSlab(const Slab& slab, void* object) const {
    auto base = reinterpret_cast<UIntPtr>(&slab) + FirstObjectOffset;
    auto address = reinterpret_cast<UIntPtr>(object);

    if (
      address < base ||
      (address - base) % Stride != 0 ||
      (address - base) / Stride >= ObjectsPerSlab
    ) {
      Panic("SlabCache: the address is not the start of an object");
    } else {
      return (address - base) / Stride;
    }
  }

  void*& SlabCache::GetFreeLink(void* object) const {
    return *reinterpret_cast<void**>(
      static_cast<UInt8*>(object) + FreeLinkOffset
    );
  }

  UInt8* SlabCache::ObjectAt(Slab& slab, Size index) const {
    return reinterpret_cast<UInt8*>(&slab) + FirstObjectOffset + index * Stride;
  }

  UInt32* SlabCache::AllocatedBitmap(const Slab& slab) const {
    return reinterpret_cast<UInt32*>(const_cast<Slab*>(&slab) + 1);
  }

  void SlabCache::CheckAllocate(void* object) {
    if constexpr (IsDebugBuild) {
      Slab& slab = GetSlab(object);
      Size index = GetIndexInSlab(slab, object);
      UInt32 bit = UInt32(1) << (index % BitsPerWord);
      UInt32* word = &AllocatedBitmap(slab)[index / BitsPerWord];

      if ((__atomic_fetch_or(word, bit, __ATOMIC_RELAXED) & bit) != 0) {
        Panic("SlabCache: handed out an object that is already allocated");
      } else {
        // Poisoned caches keep the free-list link in the first word; the
        // rest must still be poison, or someone wrote to the object after
        // freeing it.
        if (Poisons()) {
          auto* bytes = static_cast<UInt8*>(object);

          for (Size offset = sizeof(void*); offset < ObjectSize; ++offset) {
            if (bytes[offset] != PoisonByte) {
              Panic("SlabCache: object was written to after it was freed");
            }
          }
        }
      }
    }
  }

  void SlabCache::CheckFree(void* object) {
    if constexpr (IsDebugBuild) {
      Slab& slab = GetSlab(object);
      Size index = GetIndexInSlab(slab, object);
      UInt32 bit = UInt32(1) << (index % BitsPerWord);
      UInt32* word = &AllocatedBitmap(slab)[index / BitsPerWord];

      if ((__atomic_fetch_and(word, ~bit, __ATOMIC_RELAXED) & bit) == 0) {
        Panic("SlabCache: the object is not allocated (double free?)");
      } else if (Poisons()) {
        auto* bytes = static_cast<UInt8*>(object);

        for (Size offset = 0; offset < ObjectSize; ++offset) {
          bytes[offset] = PoisonByte;
        }
      }
    }
  }

  void* SlabCache::AllocateFromSlabs() {
    Slab* slab = SlabLists[Partial].Head != nullptr ? SlabLists[Partial].Head
                                                    : SlabLists[Empty].Head;

    if (slab == nullptr) {
      slab = CreateSlab();

      if (slab == nullptr) {
        return nullptr;
      }
    }

    void* object = slab->FreeList;

    Remove(SlabLists[GetState(*slab)], *slab);
    slab->FreeList = GetFreeLink(object);
    ++slab->InUse;
    Insert(SlabLists[GetState(*slab)], *slab);

    return object;
  }

  void SlabCache::FreeToSlabs(void* object) {
    Slab& slab = GetSlab(object);

    Remove(SlabLists[GetState(slab)], slab);
    GetFreeLink(object) = slab.FreeList;
    slab.FreeList = object;
    --slab.InUse;
    Insert(SlabLists[GetState(slab)], slab);

    if (SlabLists[Empty].Count > MaximumEmptySlabs) {
      DestroySlab(*SlabLists[Empty].Head);
    }
  }

  SlabCache::Slab* SlabCache::CreateSlab() {
    PageAllocator& allocator = Pages->GetAllocator();
    Page* first = SlabOrder == 0 ? Pages->AllocatePage()
                                 : allocator.AllocatePages(SlabOrder);

    if (first == nullptr) {
      return nullptr;
    } else {
      for (Size index = 0; index < GetPagesPerSlab(); ++index) {
        first[index].Set(Page::Slab);
        first[index].Owner = this;
      }

      PhysicalAddress start = allocator.GetDatabase().GetFrame(*first)
        .ToAddress();
      Slab* slab =
        new (Arch::PhysicalMemory::ToVirtual(start).ToPointer<Slab>())
          Slab {nullptr, nullptr, nullptr, 0};

      if constexpr (IsDebugBuild) {
        Size bitmapWords = (ObjectsPerSlab + BitsPerWord - 1) / BitsPerWord;

        for (Size word = 0; word < bitmapWords; ++word) {
          AllocatedBitmap(*slab)[word] = 0;
        }
      }

      // Thread the free list in address order, building each object first.
      for (Size index = ObjectsPerSlab; index-- > 0;) {
        UInt8* object = ObjectAt(*slab, index);

        if (Constructor != nullptr) {
          Constructor(object);
        } else if (Poisons()) {
          for (Size offset = 0; offset < ObjectSize; ++offset) {
            object[offset] = PoisonByte;
          }
        }

        GetFreeLink(object) = slab->FreeList;

        slab->FreeList = object;
      }

      Insert(SlabLists[Empty], *slab);
      Increment(Counters.SlabsCreated);

      return slab;
    }
  }

  void SlabCache::DestroySlab(Slab& slab) {
    PageAllocator& allocator = Pages->GetAllocator();
    PhysicalAddress start = Arch::PhysicalMemory::ToPhysical(
      VirtualAddress::FromPointer(&slab)
    );
    Page* first = &allocator.GetDatabase().GetPage(
      PageFrameNumber::Containing(start)
    );

    Remove(SlabLists[GetState(slab)], slab);

    for (Size index = 0; index < GetPagesPerSlab(); ++index) {
      first[index].Clear(Page::Slab);
      first[index].Owner = nullptr;
    }

    if (SlabOrder == 0) {
      Pages->FreePage(first);
    } else {
      allocator.FreePages(first, SlabOrder);
    }

    Increment(Counters.SlabsDestroyed);
  }

  SlabCache::SlabState SlabCache::GetState(const Slab& slab) const {
    if (slab.InUse == 0) {
      return Empty;
    } else {
      return slab.InUse == ObjectsPerSlab ? Full : Partial;
    }
  }

  void SlabCache::Insert(SlabList& list, Slab& slab) {
    slab.Previous = nullptr;
    slab.Next = list.Head;

    if (list.Head != nullptr) {
      list.Head->Previous = &slab;
    }

    list.Head = &slab;
    ++list.Count;
  }

  void SlabCache::Remove(SlabList& list, Slab& slab) {
    if (slab.Previous != nullptr) {
      slab.Previous->Next = slab.Next;
    } else {
      list.Head = slab.Next;
    }

    if (slab.Next != nullptr) {
      slab.Next->Previous = slab.Previous;
    }

    slab.Next = nullptr;
    slab.Previous = nullptr;
    --list.Count;
  }

  SlabCache::CPUMagazines& SlabCache::GetCurrentCPUMagazines() {
    // See PageCache::GetCurrentCPUPages about preemption.
    return CPUs[Arch::GetCurrentCPU().Index];
  }

  void* SlabCache::TakeFromMagazines(CPUMagazines& cpu) {
    if (cpu.Loaded == nullptr || cpu.Loaded->Count == 0) {
      if (cpu.Previous != nullptr && cpu.Previous->Count > 0) {
        Magazine* swap = cpu.Loaded;

        cpu.Loaded = cpu.Previous;
        cpu.Previous = swap;
      } else {
        // Both are empty: trade the emptier one for a full one.
        Magazine* full;

        {
          SpinlockGuard guard(DepotLock);

          full = PopDepot(FullMagazines);

          if (full != nullptr && cpu.Previous != nullptr) {
            PushDepot(EmptyMagazines, cpu.Previous);
          }
        }

        if (full == nullptr) {
          return nullptr;
        } else {
          cpu.Previous = cpu.Loaded;
          cpu.Loaded = full;
        }
      }
    }

    return cpu.Loaded->Objects[--cpu.Loaded->Count];
  }

  bool SlabCache::PutInMagazines(CPUMagazines& cpu, void* object) {
    if (cpu.Loaded == nullptr || cpu.Loaded->Count == MagazineCapacity) {
      if (cpu.Previous != nullptr && cpu.Previous->Count < MagazineCapacity) {
        Magazine* swap = cpu.Loaded;

        cpu.Loaded = cpu.Previous;
        cpu.Previous = swap;
      } else {
        // Both are full: trade the previous one for an empty one.
        Magazine* empty;

        {
          SpinlockGuard guard(DepotLock);

          empty = PopDepot(EmptyMagazines);
        }

        if (empty == nullptr) {
          empty = static_cast<Magazine*>(MagazineCache->Allocate());

          if (empty == nullptr) {
            return false;
          } else {
            empty->Next = nullptr;
            empty->Count = 0;
          }
        }

        if (cpu.Previous != nullptr) {
          SpinlockGuard guard(DepotLock);

          PushDepot(FullMagazines, cpu.Previous);
        }

        cpu.Previous = cpu.Loaded;
        cpu.Loaded = empty;
      }
    }

    cpu.Loaded->Objects[cpu.Loaded->Count++] = object;

    return true;
  }

  SlabCache::Magazine* SlabCache::PopDepot(Magazine*& list) {
    Magazine* magazine = list;

    if (magazine != nullptr) {
      list = magazine->Next;
      magazine->Next = nullptr;
    }

    return magazine;
  }

  void SlabCache::PushDepot(Magazine*& list, Magazine* magazine) {
    magazine->Next = list;
    list = magazine;
  }

  void SlabCache::ReturnMagazine(Magazine* magazine) {
    if (magazine == nullptr) {
      return;
    } else {
      {
        SpinlockGuard guard(SlabLock);

        for (Size index = 0; index < magazine->Count; ++index) {
          FreeToSlabs(magazine->Objects[index]);
        }
      }

      MagazineCache->Free(magazine);
    }
  }
}
