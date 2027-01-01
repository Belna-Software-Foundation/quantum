/**
 * @file Libraries/Core/New.hpp
 * @brief Implements placement new, and declares `new` that can fail.
 * @details For freestanding code. Hosted builds (the host tests) must use the
 *          standard library's, which is defined inline in `<new>`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

#if __STDC_HOSTED__
#include <new>
#else
/**
 * @brief Placement new: constructs an object in existing storage.
 * @param storage The storage to construct the object in.
 * @return `storage`.
 */
[[nodiscard]] inline void* operator new(Size, void* storage) noexcept {
  return storage;
}

/**
 * @brief Placement delete, called only if a placement-new constructor
 *        throws; does nothing.
 */
inline void operator delete(void*, void*) noexcept {}

namespace std {
  /**
   * @brief The type of `std::nothrow`.
   */
  struct nothrow_t {};

  /**
   * @brief Passed to `new` to get `nullptr` when there is no memory, instead of
   *        a panic: `new (std::nothrow) Type`.
   */
  inline constexpr nothrow_t nothrow;
}

/**
 * @brief Allocates memory, or fails.
 * @details This library only declares it. Code that has a heap defines it, as
 *          the kernel does.
 * @param bytes The number of bytes to allocate.
 * @return The allocated memory, or `nullptr` if there is none left.
 */
[[nodiscard]] void* operator new(Size bytes, const std::nothrow_t&) noexcept;
#endif
