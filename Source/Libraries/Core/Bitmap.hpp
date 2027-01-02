/**
 * @file Libraries/Core/Bitmap.hpp
 * @brief Implements @ref Bitmap, an array of bits in memory that
 *        someone else provides.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Atomic.hpp>
#include <Types.hpp>

/**
 * @brief An array of bits, stored in 32-bit words that its user provides.
 * @details
 *   A bitmap is only a pointer to its words: it does not own them, does not
 *   know how many there are, and never checks an index. Copying a bitmap
 *   gives a second view of the same bits.
 *
 *   Apart from @ref SetAtomically and @ref ClearAtomically, the functions
 *   are not safe to use on the same word from two processors at once; the
 *   user locks.
 */
class Bitmap {
  public:
    /**
     * @brief The number of bits in each word.
     */
    static constexpr Size BitsPerWord = 32;

    /**
     * @brief Returns the number of words a bitmap needs.
     * @param bitCount The number of bits.
     * @return The number of 32-bit words that hold `bitCount` bits.
     */
    [[nodiscard]] static constexpr Size GetWordCount(Size bitCount) {
      return (bitCount + BitsPerWord - 1) / BitsPerWord;
    }

    /**
     * @brief Creates a bitmap with no words, which must not be used.
     */
    constexpr Bitmap() = default;

    /**
     * @brief Creates a bitmap over existing words.
     * @param words The words, which must outlive the bitmap. They are left
     *              as they are; see @ref ClearAll.
     */
    constexpr explicit Bitmap(UInt32* words) : Words(words) {}

    /**
     * @brief Clears every bit.
     * @param bitCount The number of bits in the bitmap. Every word that
     *                 holds one of them is cleared whole.
     */
    constexpr void ClearAll(Size bitCount) {
      for (Size word = 0; word < GetWordCount(bitCount); ++word) {
        Words[word] = 0;
      }
    }

    /**
     * @brief Tells whether a bit is set.
     * @param index The bit's index.
     * @return `true` if the bit is 1.
     */
    [[nodiscard]] constexpr bool IsSet(Size index) const {
      return (Words[index / BitsPerWord] & MaskOf(index)) != 0;
    }

    /**
     * @brief Finds the last bit that is set.
     * @details Looks at whole words, so it is fast even for a large bitmap with
     *          few bits set.
     * @param bitCount The number of bits in the bitmap. No bit after them in
     *                 the last word may be set.
     * @return The bit's index, or `bitCount` if no bit is set.
     */
    [[nodiscard]] constexpr Size FindLast(Size bitCount) const {
      for (Size word = GetWordCount(bitCount); word > 0; --word) {
        UInt32 bits = Words[word - 1];

        if (bits != 0) {
          return word * BitsPerWord - 1 - CountLeadingZeros(bits);
        }
      }

      return bitCount;
    }

    /**
     * @brief Sets a bit to 1.
     * @param index The bit's index.
     */
    constexpr void Set(Size index) {
      Words[index / BitsPerWord] |= MaskOf(index);
    }

    /**
     * @brief Sets a bit to 0.
     * @param index The bit's index.
     */
    constexpr void Clear(Size index) {
      Words[index / BitsPerWord] &= ~MaskOf(index);
    }

    /**
     * @brief Sets a bit to 1 in one step that no other processor can
     *        interrupt.
     * @param index The bit's index.
     * @return `true` if the bit was already 1.
     */
    bool SetAtomically(Size index) {
      UInt32 mask = MaskOf(index);
      UInt32 before = AtomicOr(
        Words[index / BitsPerWord],
        mask,
        MemoryOrder::Relaxed
      );

      return (before & mask) != 0;
    }

    /**
     * @brief Sets a bit to 0 in one step that no other processor can
     *        interrupt.
     * @param index The bit's index.
     * @return `true` if the bit was 1 before.
     */
    bool ClearAtomically(Size index) {
      UInt32 mask = MaskOf(index);
      UInt32 before = AtomicAnd(
        Words[index / BitsPerWord],
        ~mask,
        MemoryOrder::Relaxed
      );

      return (before & mask) != 0;
    }

  private:
    /**
     * @brief The words that hold the bits, bit 0 of word 0 first.
     */
    UInt32* Words = nullptr;

    /**
     * @brief Counts the bits above the highest one that is set.
     * @param word The word, not 0.
     * @return The number of zeros, below @ref BitsPerWord.
     */
    [[nodiscard]] static constexpr Size CountLeadingZeros(UInt32 word) {
      return static_cast<Size>(__builtin_clz(word));
    }

    /**
     * @brief Returns the mask that selects a bit within its word.
     * @param index The bit's index.
     * @return A word with only that bit set.
     */
    [[nodiscard]] static constexpr UInt32 MaskOf(Size index) {
      return UInt32(1) << (index % BitsPerWord);
    }
};
