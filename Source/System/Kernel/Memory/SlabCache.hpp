/**
 * @file System/Kernel/Memory/SlabCache.hpp
 * @brief Declares the slab cache, which allocates objects of one size and keeps
 *        freed ones ready for reuse.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/PageCache.hpp>
#include <PerCPU.hpp>
#include <Sync/Spinlock.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Allocates objects of one size, keeping freed ones ready for reuse.
   * @details
   *   The page allocator hands out whole pages, far too much for a small
   *   object. A slab cache takes a block of contiguous pages, called a slab,
   *   and divides it into objects of equal size. Freed objects stay in the
   *   cache, so the next allocation can reuse one. A slab with no object in use
   *   goes back to the page allocator, except one kept in reserve;
   *   @ref Reclaim frees that one too.
   *
   *   A constructor, if given, runs once per object when its slab is created,
   *   not on every allocation. Objects must therefore be freed in their
   *   constructed state, ready for the next user.
   *
   *   The slabs share one lock, so CPUs using them at once wait for each other.
   *   To avoid that, a cache given @ref Options::Magazines lets each CPU keep
   *   two magazines: small stacks of free objects that it allocates from and
   *   frees to. A shared store, the depot, swaps full and empty magazines with
   *   the CPUs when theirs run out or fill up. Most operations therefore touch
   *   only the calling CPU's data.
   */
  class SlabCache {
    private:
      /**
       * @brief A small stack of free objects, held by a CPU or the depot.
       */
      struct Magazine {
          /**
           * @brief The next magazine on a depot list.
           */
          Magazine* Next;

          /**
           * @brief The number of objects in @ref Objects.
           */
          Size Count;

          /**
           * @brief The free objects; the first @ref Count entries are valid.
           */
          void* Objects[15];
      };

    public:
      /**
       * @brief A function that builds an object in its constructed state.
       * @details Runs once per object when its slab is created.
       */
      using ConstructorFunction = void (*)(void* object);

      /**
       * @brief Objects one magazine holds.
       */
      static constexpr Size MagazineCapacity =
        sizeof(Magazine::Objects) / sizeof(void*);

      /**
       * @brief The object size of the cache that magazines come from.
       */
      static constexpr Size MagazineSize = sizeof(Magazine);

      /**
       * @brief The parameters of a cache, passed to @ref Initialize.
       */
      struct Options {
          /**
           * @brief The cache's name, for diagnostics.
           */
          const char* Name;

          /**
           * @brief The size of one object in bytes; must not be zero.
           */
          Size ObjectSize;

          /**
           * @brief The alignment of every object: a power of two no larger
           *        than @ref PageSize.
           */
          Size Alignment = 8;

          /**
           * @brief Run once per object when its slab is created, or
           *        `nullptr`.
           */
          ConstructorFunction Constructor = nullptr;

          /**
           * @brief The cache to allocate magazines from (objects of
           *        @ref MagazineSize).
           * @details Without one, every operation goes straight to the slabs.
           */
          SlabCache* Magazines = nullptr;
      };

      /**
       * @brief Counters of the cache's activity.
       * @details Kept in debug builds only.
       */
      struct Statistics {
          /**
           * @brief Objects handed out by @ref Allocate.
           */
          Size Allocations = 0;

          /**
           * @brief Objects returned through @ref Free.
           */
          Size Frees = 0;

          /**
           * @brief Slabs taken from the page allocator.
           */
          Size SlabsCreated = 0;

          /**
           * @brief Slabs given back to the page allocator.
           */
          Size SlabsDestroyed = 0;
      };

      /**
       * @brief Sets up the cache and chooses its slab size.
       * @details
       *   Picks the smallest slab (up to 8 pages) that holds enough objects
       *   without wasting too much space, failing that the largest. Panics if
       *   the object size is zero, the alignment is not a power of two or
       *   exceeds @ref PageSize, or an object does not fit in a slab.
       * @param options The cache's parameters.
       * @param pageCache The page cache slabs are allocated from.
       */
      void Initialize(const Options& options, PageCache& pageCache);

      /**
       * @brief Allocates one object.
       * @details Takes the object from the calling CPU's magazines when
       *          possible, otherwise from the slabs, creating a slab if none
       *          has a free object.
       * @return The object, or `nullptr` when out of memory.
       */
      [[nodiscard]] void* Allocate();

      /**
       * @brief Frees an object allocated from this cache.
       * @details
       *   The object goes into the calling CPU's magazines when possible,
       *   otherwise back to its slab. Panics if `object` is `nullptr`; in debug
       *   builds, also if it is not an allocated object of this cache.
       * @param object
       *   The object to free, in its constructed state if the cache has a
       *   constructor.
       */
      void Free(void* object);

      /**
       * @brief Returns the objects parked in magazines to their slabs and
       *        frees every slab with no object in use.
       * @return The number of pages freed.
       */
      Size Reclaim();

      /**
       * @brief Gets the cache's name.
       * @return The name given in @ref Options.
       */
      [[nodiscard]] const char* GetName() const {
        return Name;
      }

      /**
       * @brief Gets the size of one object.
       * @return The object size in bytes given in @ref Options.
       */
      [[nodiscard]] Size GetObjectSize() const {
        return ObjectSize;
      }

      /**
       * @brief Gets how many objects one slab holds.
       * @return The number of objects per slab.
       */
      [[nodiscard]] Size GetObjectsPerSlab() const {
        return ObjectsPerSlab;
      }

      /**
       * @brief Gets the size of one slab in pages.
       * @return The number of pages per slab.
       */
      [[nodiscard]] Size GetPagesPerSlab() const {
        return Size(1) << SlabOrder;
      }

      /**
       * @brief Counts the slabs the cache holds, whatever their state.
       * @return The number of empty, partial and full slabs.
       */
      [[nodiscard]] Size GetSlabCount() const;

      /**
       * @brief Counts the free objects parked in magazines rather than in
       *        their slabs.
       * @return The number of objects in CPU magazines and the depot.
       */
      [[nodiscard]] Size GetMagazineObjectCount() const;

      /**
       * @brief Takes a snapshot of the cache's counters.
       * @details The counters stay zero outside debug builds.
       * @return A copy of the statistics.
       */
      [[nodiscard]] Statistics GetStatistics() const;

      /**
       * @brief Checks the slabs and magazines; panics on the first
       *        inconsistency.
       */
      void Verify() const;

    private:
      /**
       * @brief The header at the start of every slab.
       * @details In debug builds a bitmap of the slab's allocated objects
       *          follows it.
       */
      struct Slab {
          /**
           * @brief The next slab on the same list.
           */
          Slab* Next;

          /**
           * @brief The previous slab on the same list.
           */
          Slab* Previous;

          /**
           * @brief The first free object, linked through free links.
           */
          void* FreeList;

          /**
           * @brief Objects of this slab not on its free list.
           */
          Size InUse;
      };

      /**
       * @brief A doubly linked list of slabs in one state.
       */
      struct SlabList {
          /**
           * @brief The first slab, or `nullptr` if the list is empty.
           */
          Slab* Head = nullptr;

          /**
           * @brief The number of slabs on the list.
           */
          Size Count = 0;
      };

      /**
       * @brief Which list a slab is on, by how many of its objects are in
       *        use.
       */
      enum SlabState : UInt32 {
        /**
         * @brief No object is in use.
         */
        Empty,

        /**
         * @brief Some, but not all, objects are in use.
         */
        Partial,

        /**
         * @brief Every object is in use.
         */
        Full,
      };

      /**
       * @brief One CPU's magazines.
       * @details Objects are taken from and freed to @ref Loaded; @ref Previous
       *          is swapped in when @ref Loaded runs empty or full.
       */
      struct CPUMagazines {
          /**
           * @brief Guards @ref Loaded and @ref Previous.
           */
          mutable Spinlock Lock;

          /**
           * @brief The magazine objects are taken from and freed to.
           */
          Magazine* Loaded = nullptr;

          /**
           * @brief The magazine swapped in when @ref Loaded is empty or full.
           */
          Magazine* Previous = nullptr;
      };

      /**
       * @brief The cache's name, for diagnostics.
       */
      const char* Name = nullptr;

      /**
       * @brief The size of one object in bytes, as requested.
       */
      Size ObjectSize = 0;

      /**
       * @brief The distance between consecutive objects in a slab.
       */
      Size Stride = 0;

      /**
       * @brief Where a free object keeps its free-list link: `0`, or just
       *        past the object when the cache has a constructor.
       */
      Size FreeLinkOffset = 0;

      /**
       * @brief Run once per object when its slab is created, or `nullptr`.
       */
      ConstructorFunction Constructor = nullptr;

      /**
       * @brief The page cache slabs are allocated from.
       */
      PageCache* Pages = nullptr;

      /**
       * @brief The cache magazines come from; `nullptr` disables magazines.
       */
      SlabCache* MagazineCache = nullptr;

      /**
       * @brief The order of a slab: it spans `2^SlabOrder` pages.
       */
      UInt32 SlabOrder = 0;

      /**
       * @brief The number of objects one slab holds.
       */
      Size ObjectsPerSlab = 0;

      /**
       * @brief The offset of the first object from the slab's start.
       */
      Size FirstObjectOffset = 0;

      /**
       * @brief Guards @ref SlabLists and the slabs on them.
       */
      mutable Spinlock SlabLock;

      /**
       * @brief The slabs, one list per @ref SlabState.
       */
      SlabList SlabLists[3];

      /**
       * @brief Guards @ref FullMagazines and @ref EmptyMagazines.
       */
      mutable Spinlock DepotLock;

      /**
       * @brief The depot's full magazines.
       */
      Magazine* FullMagazines = nullptr;

      /**
       * @brief The depot's empty magazines.
       */
      Magazine* EmptyMagazines = nullptr;

      /**
       * @brief Each CPU's magazines, indexed by CPU index.
       */
      CPUMagazines CPUs[MaximumCPUCount];

      /**
       * @brief The cache's counters; updated in debug builds only.
       */
      Statistics Counters;

      /**
       * @brief Tells whether free objects are filled with poison.
       * @details `true` in debug builds for caches without a constructor:
       *          poisoning would destroy the state a constructor set up.
       * @return `true` if free objects are poisoned.
       */
      [[nodiscard]] bool Poisons() const;

      /**
       * @brief Finds the slab an object belongs to.
       * @details Panics if the object is not in managed memory or not in a slab
       *          of this cache.
       * @param object An address inside one of this cache's slabs.
       * @return The header of the slab containing the object.
       */
      [[nodiscard]] Slab& GetSlab(void* object) const;

      /**
       * @brief Gets an object's position within its slab.
       * @details Panics if the address is not the start of an object of the
       *          slab.
       * @param slab The slab containing the object.
       * @param object The object.
       * @return The object's index in the slab.
       */
      [[nodiscard]] Size GetIndexInSlab(const Slab& slab, void* object) const;

      /**
       * @brief Gets the free-list link stored in a free object.
       * @param object A free object.
       * @return A reference to the link, at @ref FreeLinkOffset in the object.
       */
      [[nodiscard]] void*& GetFreeLink(void* object) const;

      /**
       * @brief Gets the object at a position in a slab.
       * @param slab The slab.
       * @param index The object's index in the slab.
       * @return The object's address.
       */
      [[nodiscard]] UInt8* ObjectAt(Slab& slab, Size index) const;

      /**
       * @brief Gets the debug-build bitmap of a slab's allocated objects.
       * @details Only meaningful in debug builds, where the bitmap follows the
       *          header.
       * @param slab The slab.
       * @return The bitmap's first word, one bit per object.
       */
      [[nodiscard]] UInt32* AllocatedBitmap(const Slab& slab) const;

      /**
       * @brief Checks an object about to be handed out (debug builds only).
       * @details Marks it allocated in its slab's bitmap, panicking if it
       *          already is, and in poisoned caches panics if the object was
       *          written to after it was freed.
       * @param object The object being allocated.
       */
      void CheckAllocate(void* object);

      /**
       * @brief Checks an object being freed (debug builds only).
       * @details Clears its bit in its slab's bitmap, panicking if it was not
       *          allocated (a double free), and in poisoned caches fills it
       *          with poison.
       * @param object The object being freed.
       */
      void CheckFree(void* object);

      /**
       * @brief Takes an object from a partial slab, else an empty one, else
       *        a new slab.
       * @details The caller holds @ref SlabLock.
       * @return The object, or `nullptr` if a new slab could not be allocated.
       */
      [[nodiscard]] void* AllocateFromSlabs();

      /**
       * @brief Returns an object to its slab's free list.
       * @details Destroys a slab once more than the allowed number of empty
       *          slabs are kept. The caller holds @ref SlabLock.
       * @param object The object to free.
       */
      void FreeToSlabs(void* object);

      /**
       * @brief Allocates a slab, constructs (or poisons) its objects and puts
       *        it on the empty list.
       * @details The caller holds @ref SlabLock.
       * @return The new slab, or `nullptr` when out of memory.
       */
      [[nodiscard]] Slab* CreateSlab();

      /**
       * @brief Removes a slab from its list and gives its pages back.
       * @details The caller holds @ref SlabLock.
       * @param slab The slab to destroy.
       */
      void DestroySlab(Slab& slab);

      /**
       * @brief Gets a slab's state from how many of its objects are in use.
       * @param slab The slab.
       * @return @ref Empty, @ref Partial or @ref Full.
       */
      [[nodiscard]] SlabState GetState(const Slab& slab) const;

      /**
       * @brief Adds a slab at the head of a list.
       * @param list The list.
       * @param slab The slab, which must not be on any list.
       */
      void Insert(SlabList& list, Slab& slab);

      /**
       * @brief Unlinks a slab from a list.
       * @param list The list the slab is on.
       * @param slab The slab.
       */
      void Remove(SlabList& list, Slab& slab);

      /**
       * @brief Gets the calling CPU's magazines.
       * @note As with @ref PageCache's per-CPU pages, this is safe only while
       *       nothing can move the thread to another CPU between reading the
       *       index and taking the lock.
       * @return The current CPU's magazines.
       */
      [[nodiscard]] CPUMagazines& GetCurrentCPUMagazines();

      /**
       * @brief Takes an object from a CPU's magazines.
       * @details
       *   When @ref CPUMagazines::Loaded is empty, swaps in
       *   @ref CPUMagazines::Previous if it has objects; otherwise trades with
       *   the depot for a full magazine, pushing @ref CPUMagazines::Previous
       *   onto the depot's empty list. The caller holds the CPU's lock.
       * @param cpu The CPU's magazines.
       * @return The object, or `nullptr` if no magazine has one.
       */
      [[nodiscard]] void* TakeFromMagazines(CPUMagazines& cpu);

      /**
       * @brief Puts an object in a CPU's magazines.
       * @details
       *   When @ref CPUMagazines::Loaded is full, swaps in
       *   @ref CPUMagazines::Previous if it has room; otherwise gets an empty
       *   magazine from the depot or the magazine cache and pushes
       *   @ref CPUMagazines::Previous onto the depot's full list. The caller
       *   holds the CPU's lock.
       * @param cpu The CPU's magazines.
       * @param object The object to store.
       * @return `false` if no empty magazine could be had.
       */
      [[nodiscard]] bool PutInMagazines(CPUMagazines& cpu, void* object);

      /**
       * @brief Pops a magazine off a depot list.
       * @details The caller holds @ref DepotLock.
       * @param list The depot list.
       * @return The magazine, or `nullptr` if the list is empty.
       */
      [[nodiscard]] Magazine* PopDepot(Magazine*& list);

      /**
       * @brief Pushes a magazine onto a depot list.
       * @details The caller holds @ref DepotLock.
       * @param list The depot list.
       * @param magazine The magazine.
       */
      void PushDepot(Magazine*& list, Magazine* magazine);

      /**
       * @brief Frees a magazine's objects to their slabs and the magazine
       *        to the magazine cache.
       * @details Takes @ref SlabLock itself.
       * @param magazine The magazine, or `nullptr` to do nothing.
       */
      void ReturnMagazine(Magazine* magazine);
  };
}
