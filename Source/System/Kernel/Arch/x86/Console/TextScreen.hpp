/**
 * @file System/Kernel/Arch/x86/Console/TextScreen.hpp
 * @brief Declares the grid of characters behind a text mode display.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief Writes text into the memory of a text mode display, and scrolls it.
   * @details
   *   The memory holds one 16-bit cell for each character on the screen, row by
   *   row from the top left: the character in the low byte and its colors in
   *   the high byte. This class only works on that memory. Moving the cursor
   *   the user sees is up to the display.
   */
  class TextScreen {
    public:
      /**
       * @brief The number of characters in a row.
       */
      static constexpr Size ColumnCount = 80;

      /**
       * @brief The number of rows.
       */
      static constexpr Size RowCount = 25;

      /**
       * @brief The number of cells.
       */
      static constexpr Size CellCount = ColumnCount * RowCount;

      /**
       * @brief Sets the memory to use, clears it, and starts at the top left.
       * @param cells The first of the @ref CellCount cells.
       */
      void Initialize(volatile UInt16* cells);

      /**
       * @brief Writes a character at the cursor, and moves the cursor.
       * @details
       *   Text that reaches the end of a row continues on the next one, and
       *   text that reaches the end of the screen scrolls it up by a row. These
       *   control characters only move the cursor:
       *   - `\n`: to the start of the next row.
       *   - `\r`: to the start of the row.
       *   - `\b`: back by one character, to the end of the row above if it is
       *     at the start of a row. The character stays.
       *   - `\t`: to the next column that is a multiple of 8, writing spaces.
       *
       *   Other control characters are left out. Does nothing before
       *   @ref Initialize.
       * @param character The character.
       */
      void Put(char character);

      /**
       * @brief Returns where the cursor is.
       * @return The index of the cell it is on.
       */
      [[nodiscard]] Size GetCursor() const;

    private:
      /**
       * @brief The colors of all text: light gray on black, in the high byte of
       *        a cell.
       */
      static constexpr UInt16 Colors = 0x07 << 8;

      /**
       * @brief The distance between the columns `\t` moves to.
       */
      static constexpr Size TabWidth = 8;

      /**
       * @brief The first cell, or `nullptr` before @ref Initialize.
       */
      volatile UInt16* Cells = nullptr;

      /**
       * @brief The cursor's row.
       */
      Size Row = 0;

      /**
       * @brief The cursor's column.
       * @details @ref ColumnCount after a character in the last column: the
       *          next row starts only with the next character, so that a full
       *          row and a `\n` don't leave an empty row.
       */
      Size Column = 0;

      /**
       * @brief Writes a visible character at the cursor.
       * @param character The character.
       */
      void PutVisible(char character);

      /**
       * @brief Moves the cursor back by one character.
       */
      void MoveBack();

      /**
       * @brief Moves the cursor to the start of the next row, scrolling if
       *        there is none.
       */
      void StartRow();

      /**
       * @brief Fills a row with spaces.
       * @param row The row.
       */
      void ClearRow(Size row);
  };
}
