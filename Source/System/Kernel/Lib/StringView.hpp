/**
 * @file System/Kernel/Lib/StringView.hpp
 * @brief Implements @ref Kernel::StringView, a piece of text that someone else
 *        keeps.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A piece of text in memory that belongs to someone else.
   * @details
   *   It is only a pointer and a length, so it is cheap to copy and to cut into
   *   pieces. The text need not end with a null character, and must exist for
   *   as long as the view is used.
   */
  class StringView {
    public:
      /**
       * @brief Creates a view of no text.
       */
      constexpr StringView() = default;

      /**
       * @brief Creates a view of a null-terminated text, such as a literal.
       * @param text The text. The null character is not part of the view.
       */
      constexpr StringView(const char* text) : Data(text) {
        while (text[Length] != '\0') {
          ++Length;
        }
      }

      /**
       * @brief Creates a view of some characters.
       * @param data The first character.
       * @param length The number of characters.
       */
      constexpr StringView(const char* data, Size length)
        : Data(data), Length(length) {}

      /**
       * @brief Returns the characters.
       * @return The first character. There may be no null character at the end.
       */
      [[nodiscard]] constexpr const char* GetData() const {
        return Data;
      }

      /**
       * @brief Returns the number of characters.
       * @return The length.
       */
      [[nodiscard]] constexpr Size GetLength() const {
        return Length;
      }

      /**
       * @brief Tells whether there are no characters.
       * @return `true` if the length is 0.
       */
      [[nodiscard]] constexpr bool IsEmpty() const {
        return Length == 0;
      }

      /**
       * @brief Returns the start of the text.
       * @param length The number of characters, at most @ref GetLength.
       * @return A view of the first `length` characters.
       */
      [[nodiscard]] constexpr StringView GetFirst(Size length) const {
        return StringView(Data, length);
      }

      /**
       * @brief Returns the text without its start.
       * @param length How many characters to leave out, at most
       *               @ref GetLength.
       * @return A view of the rest.
       */
      [[nodiscard]] constexpr StringView GetRest(Size length) const {
        return StringView(Data + length, Length - length);
      }

      /**
       * @brief Finds a character.
       * @param character The character.
       * @return The index of the first one, or @ref GetLength if there is none.
       */
      [[nodiscard]] constexpr Size Find(char character) const {
        Size index = 0;

        while (index < Length && Data[index] != character) {
          ++index;
        }

        return index;
      }

      /**
       * @brief Tells whether two texts are the same, character by character.
       * @param left One text.
       * @param right The other text.
       * @return `true` if they are. Small and capital letters are different.
       */
      [[nodiscard]] friend constexpr bool operator==(
        StringView left,
        StringView right
      ) {
        if (left.Length != right.Length) {
          return false;
        } else {
          Size index = 0;

          while (index < left.Length && left.Data[index] == right.Data[index]) {
            ++index;
          }

          return index == left.Length;
        }
      }

    private:
      /**
       * @brief The first character.
       */
      const char* Data = nullptr;

      /**
       * @brief The number of characters.
       */
      Size Length = 0;
  };
}
