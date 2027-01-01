/**
 * @file System/Kernel/Arch/x86/Console/TextScreen.cpp
 * @brief Implements the grid of characters behind a text mode display.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/Console/TextScreen.hpp>

namespace Kernel::Arch::x86 {
  void TextScreen::Initialize(volatile UInt16* cells) {
    Cells = cells;
    Row = 0;
    Column = 0;

    for (Size row = 0; row < RowCount; ++row) {
      ClearRow(row);
    }
  }

  void TextScreen::Put(char character) {
    if (Cells == nullptr) {
      return;
    } else {
      switch (character) {
        case '\n': {
          StartRow();

          break;
        }

        case '\r': {
          Column = 0;

          break;
        }

        case '\b': {
          MoveBack();

          break;
        }

        case '\t': {
          do {
            PutVisible(' ');
          } while (Column % TabWidth != 0);

          break;
        }

        default: {
          UInt8 code = static_cast<UInt8>(character);

          if (code >= 0x20 && code != 0x7F) {
            PutVisible(character);
          }

          break;
        }
      }
    }
  }

  Size TextScreen::GetCursor() const {
    Size column = Column < ColumnCount ? Column : ColumnCount - 1;

    return Row * ColumnCount + column;
  }

  void TextScreen::PutVisible(char character) {
    if (Column == ColumnCount) {
      StartRow();
    }

    Cells[Row * ColumnCount + Column] =
      static_cast<UInt16>(Colors | static_cast<UInt8>(character));
    ++Column;
  }

  void TextScreen::MoveBack() {
    if (Column > 0) {
      --Column;
    } else if (Row > 0) {
      --Row;
      Column = ColumnCount - 1;
    }
  }

  void TextScreen::StartRow() {
    Column = 0;

    if (Row + 1 < RowCount) {
      ++Row;
    } else {
      for (Size cell = 0; cell < CellCount - ColumnCount; ++cell) {
        Cells[cell] = Cells[cell + ColumnCount];
      }

      ClearRow(RowCount - 1);
    }
  }

  void TextScreen::ClearRow(Size row) {
    for (Size column = 0; column < ColumnCount; ++column) {
      Cells[row * ColumnCount + column] = Colors | ' ';
    }
  }
}
