/**
 * @file System/Kernel/Base/Types.hpp
 * @brief Defines fixed-width integer and other fundamental type aliases.
 * @details Global (outside namespace @ref Kernel) and built on compiler
 *          predefined macros, so they need no standard library headers.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

/**
 * @brief An unsigned 8-bit integer.
 */
using UInt8 = __UINT8_TYPE__;

/**
 * @brief An unsigned 16-bit integer.
 */
using UInt16 = __UINT16_TYPE__;

/**
 * @brief An unsigned 32-bit integer.
 */
using UInt32 = __UINT32_TYPE__;

/**
 * @brief An unsigned 64-bit integer.
 */
using UInt64 = __UINT64_TYPE__;

/**
 * @brief A signed 8-bit integer.
 */
using Int8 = __INT8_TYPE__;

/**
 * @brief A signed 16-bit integer.
 */
using Int16 = __INT16_TYPE__;

/**
 * @brief A signed 32-bit integer.
 */
using Int32 = __INT32_TYPE__;

/**
 * @brief A signed 64-bit integer.
 */
using Int64 = __INT64_TYPE__;

/**
 * @brief An unsigned size or count of bytes or objects (`size_t`).
 */
using Size = __SIZE_TYPE__;

/**
 * @brief A signed difference between addresses (`ptrdiff_t`).
 */
using Offset = __PTRDIFF_TYPE__;

/**
 * @brief An unsigned integer wide enough to hold a pointer.
 */
using UIntPtr = __UINTPTR_TYPE__;

/**
 * @brief The type of `nullptr`.
 */
using NullPointer = decltype(nullptr);
