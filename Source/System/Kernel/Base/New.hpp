/**
 * @file System/Kernel/Base/New.hpp
 * @brief Implements placement new.
 * @details The kernel defines it; hosted builds (the host tests) must use the
 *          standard library's, which is defined inline in `<new>`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>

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
#endif
