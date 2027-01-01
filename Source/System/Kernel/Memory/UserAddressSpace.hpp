/**
 * @file System/Kernel/Memory/UserAddressSpace.hpp
 * @brief Declares a program's memory: an address space of its own.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>
#include <Memory/AddressSpace.hpp>
#include <Memory/KernelAddressSpace.hpp>
#include <Memory/PageCache.hpp>
#include <Memory/Types.hpp>
#include <Result.hpp>
#include <Sync/Mutex.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The memory of one program, which other programs can't reach.
   * @details
   *   Every one has the same addresses, the user area, but maps them to frames
   *   of its own. The addresses mean something only while the address space is
   *   active, which it is while a @ref Thread created with it runs.
   *
   *   The object owns the memory, and frees it all when it is destroyed. By
   *   then, every thread created with it must be finished.
   *
   *   The functions here may wait, so only threads can call them, with
   *   interrupts enabled.
   */
  class UserAddressSpace final : public AddressSpace {
    public:
      /**
       * @brief Creates the object, without any page tables; see
       *        @ref Initialize.
       */
      UserAddressSpace() = default;

      /**
       * @brief Frees the memory and the page tables.
       * @details Panics if the address space is active.
       */
      ~UserAddressSpace();

      UserAddressSpace(const UserAddressSpace&) = delete;
      UserAddressSpace& operator=(const UserAddressSpace&) = delete;

      /**
       * @brief Sets up the address space, with nothing in it.
       * @details Call once, after memory management is up.
       * @param kernelSpace The kernel's address space, for reaching the frames
       *                    and for its cache of range records. It must outlive
       *                    this one.
       * @param pageCache The cache that frames come from. It must outlive the
       *                  address space.
       * @return Success, or @ref Error::OutOfMemory. The object can then only
       *         be destroyed.
       */
      [[nodiscard]] Result<void> Initialize(
        KernelAddressSpace& kernelSpace,
        PageCache& pageCache
      );

      /**
       * @brief Allocates memory, every byte of which is 0.
       * @details An unmapped guard page follows it.
       * @param bytes The size; rounded up to whole pages.
       * @return
       *   The first address, page-aligned; @ref Error::InvalidArgument if
       *   `bytes` is 0, @ref Error::OutOfMemory if there are not enough
       *   addresses or memory.
       */
      [[nodiscard]] Result<VirtualAddress> Allocate(Size bytes);

      /**
       * @brief Keeps the program from writing to some pages from now on.
       * @details For its code, after that was copied there. The processors
       *          Quantum runs on can't keep a program from running what is in
       *          its memory, only from changing it.
       * @param start The first page.
       * @param pageCount The number of pages.
       * @return Success, or @ref Error::InvalidArgument if `start` is not
       *         page-aligned or the pages are not all in one allocation.
       */
      [[nodiscard]] Result<void> MakeReadOnly(
        VirtualAddress start,
        Size pageCount
      );

      /**
       * @brief Frees memory from @ref Allocate.
       * @details The address can come from a program, so a wrong one is an
       *          error and not a panic.
       * @param start The address @ref Allocate returned.
       * @return Success, or @ref Error::InvalidArgument if no memory in use
       *         starts at the address.
       */
      [[nodiscard]] Result<void> Free(VirtualAddress start);

      /**
       * @brief Copies bytes from the program's memory to the kernel's.
       * @details The address can come from a program: any wrong one is an
       *          error. The address space need not be active.
       * @param address The first byte to copy.
       * @param destination Where to copy the bytes to, in the kernel's memory.
       * @param size The number of bytes.
       * @return
       *   Success; @ref Error::InvalidArgument if the bytes are not all in one
       *   allocation, @ref Error::OutOfMemory if the kernel can't reach the
       *   memory for lack of its own. Some of the bytes may be copied then.
       */
      [[nodiscard]] Result<void> CopyFrom(
        VirtualAddress address,
        void* destination,
        Size size
      );

      /**
       * @brief Copies bytes from the kernel's memory to the program's.
       * @details The address can come from a program: any wrong one is an
       *          error, and so is memory that the program itself may not write
       *          to. The address space need not be active.
       * @param address Where to copy the first byte to.
       * @param source The bytes, in the kernel's memory.
       * @param size The number of bytes.
       * @return Success, or an error as for @ref CopyFrom.
       */
      [[nodiscard]] Result<void> CopyTo(
        VirtualAddress address,
        const void* source,
        Size size
      );

      /**
       * @brief Tells whether the program may write to some memory.
       * @details To find out before doing something whose result has to be
       *          stored there. The address can come from a program.
       * @param address The first byte.
       * @param size The number of bytes.
       * @return `true` if the bytes are all in one allocation, and none is on
       *         a page that is read-only.
       */
      [[nodiscard]] bool CanWrite(VirtualAddress address, Size size);

    private:
      /**
       * @brief The page tables.
       */
      Arch::UserPageTable Table;

      /**
       * @brief The kernel's address space, or `nullptr` before
       *        @ref Initialize.
       */
      KernelAddressSpace* KernelMemory = nullptr;

      /**
       * @brief Held while the memory changes. The base class and the page
       *        tables rely on it.
       */
      Mutex ChangeLock;

      /**
       * @brief Tells whether some memory is there for a purpose.
       * @details The caller holds @ref ChangeLock.
       * @param address The first byte.
       * @param size The number of bytes.
       * @param writable Whether the program must be allowed to write to it.
       * @return `true` if the bytes are all in one allocation, and writable if
       *         they have to be.
       */
      [[nodiscard]] bool Includes(
        VirtualAddress address,
        Size size,
        bool writable
      ) const;

      /**
       * @brief Goes through a part of the memory page by page, with each page
       *        reachable by the kernel.
       * @tparam ActionType The type of `action`.
       * @param address The first byte.
       * @param size The number of bytes.
       * @param writable Whether the program must be allowed to write to them.
       * @param action Called as `action(memory, offset, count)`: `count` bytes
       *               are at `memory`, `offset` bytes from the start.
       * @return Success, or an error as for @ref CopyFrom.
       */
      template<typename ActionType>
      [[nodiscard]] Result<void> ForEachPart(
        VirtualAddress address,
        Size size,
        bool writable,
        ActionType action
      );
  };
}
