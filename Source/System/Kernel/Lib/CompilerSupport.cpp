/**
 * @file System/Kernel/Lib/CompilerSupport.cpp
 * @brief Implements the functions the compiler calls on its own: @ref memcpy,
 *        @ref memmove, @ref memset, @ref memcmp and @ref __cxa_pure_virtual.
 * @details The compiler may emit calls to these even in freestanding code, so
 *          the kernel must provide them.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Types.hpp>

extern "C" {
  /**
   * @brief Copies bytes between buffers that must not overlap.
   * @param destination The buffer to copy into.
   * @param source The buffer to copy from.
   * @param count The number of bytes to copy.
   * @return `destination`.
   */
  void* memcpy(void* destination, const void* source, Size count) {
    auto* destinationBytes = static_cast<UInt8*>(destination);
    const auto* sourceBytes = static_cast<const UInt8*>(source);

    for (Size index = 0; index < count; ++index) {
      destinationBytes[index] = sourceBytes[index];
    }

    return destination;
  }

  /**
   * @brief Copies bytes between buffers that may overlap.
   * @details Copies forward when `destination` is below `source` and backward
   *          otherwise, so overlapping bytes are read before they are
   *          overwritten.
   * @param destination The buffer to copy into.
   * @param source The buffer to copy from.
   * @param count The number of bytes to copy.
   * @return `destination`.
   */
  void* memmove(void* destination, const void* source, Size count) {
    auto* destinationBytes = static_cast<UInt8*>(destination);
    const auto* sourceBytes = static_cast<const UInt8*>(source);

    if (destinationBytes < sourceBytes) {
      for (Size index = 0; index < count; ++index) {
        destinationBytes[index] = sourceBytes[index];
      }
    } else {
      for (Size index = count; index > 0; --index) {
        destinationBytes[index - 1] = sourceBytes[index - 1];
      }
    }

    return destination;
  }

  /**
   * @brief Fills a buffer with one byte value.
   * @param destination The buffer to fill.
   * @param value The value to store, converted to @ref UInt8.
   * @param count The number of bytes to fill.
   * @return `destination`.
   */
  void* memset(void* destination, int value, Size count) {
    auto* destinationBytes = static_cast<UInt8*>(destination);

    for (Size index = 0; index < count; ++index) {
      destinationBytes[index] = static_cast<UInt8>(value);
    }

    return destination;
  }

  /**
   * @brief Compares two buffers byte by byte as unsigned bytes.
   * @param left The first buffer.
   * @param right The second buffer.
   * @param count The number of bytes to compare.
   * @return `-1` if the first differing byte of `left` is smaller, `1` if it is
   *         larger, or `0` if the buffers are equal.
   */
  int memcmp(const void* left, const void* right, Size count) {
    const auto* leftBytes = static_cast<const UInt8*>(left);
    const auto* rightBytes = static_cast<const UInt8*>(right);

    for (Size index = 0; index < count; ++index) {
      if (leftBytes[index] != rightBytes[index]) {
        return leftBytes[index] < rightBytes[index] ? -1 : 1;
      }
    }

    return 0;
  }
}
