/**
 * @file System/Kernel/Testing/Host/Arch/TextScreenTests.cpp
 * @brief Implements tests for the @ref Kernel::Arch::x86::TextScreen.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <Arch/x86/Console/TextScreen.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;
using Kernel::Arch::x86::TextScreen;

namespace {
  /**
   * @brief A screen with memory of its own, and one cell too many to notice
   *        writes past the end.
   */
  struct ScreenMachine {
      /**
       * @brief What the extra cell holds.
       */
      static constexpr UInt16 Untouched = 0xABCD;

      /**
       * @brief The screen's memory.
       */
      volatile UInt16 Cells[TextScreen::CellCount + 1];

      /**
       * @brief The screen under test.
       */
      TextScreen Screen;

      /**
       * @brief Creates the screen over memory full of old text.
       */
      ScreenMachine() {
        for (volatile UInt16& cell : Cells) {
          cell = Untouched;
        }

        Screen.Initialize(Cells);
      }

      /**
       * @brief Writes text to the screen.
       * @param text The text.
       */
      void Write(const std::string& text) {
        for (char character : text) {
          Screen.Put(character);
        }
      }

      /**
       * @brief Returns a row's text.
       * @param row The row.
       * @return The text, without the spaces at the end.
       */
      std::string GetRow(Size row) const {
        std::string text;

        for (Size column = 0; column < TextScreen::ColumnCount; ++column) {
          UInt16 cell = Cells[row * TextScreen::ColumnCount + column];

          Expect(cell >> 8 == 0x07);

          text += static_cast<char>(cell & 0xFF);
        }

        return text.substr(0, text.find_last_not_of(' ') + 1);
      }

      /**
       * @brief Tells whether the cursor is somewhere.
       * @param row The row.
       * @param column The column.
       * @return `true` if it is there.
       */
      bool IsCursorAt(Size row, Size column) const {
        return Screen.GetCursor() == row * TextScreen::ColumnCount + column;
      }
  };
}

TEST(TextScreenStartsEmpty) {
  ScreenMachine machine;

  for (Size row = 0; row < TextScreen::RowCount; ++row) {
    Expect(machine.GetRow(row).empty());
  }

  Expect(machine.IsCursorAt(0, 0));
  Expect(machine.Cells[TextScreen::CellCount] == ScreenMachine::Untouched);
}

TEST(TextScreenWritesLines) {
  ScreenMachine machine;

  machine.Write("one\ntwo\rT\n\nfour");

  Expect(machine.GetRow(0) == "one");
  Expect(machine.GetRow(1) == "Two");
  Expect(machine.GetRow(2).empty());
  Expect(machine.GetRow(3) == "four");
  Expect(machine.IsCursorAt(3, 4));
}

TEST(TextScreenContinuesLongLinesOnTheNextRow) {
  ScreenMachine machine;
  std::string full(TextScreen::ColumnCount, 'x');

  machine.Write(full);

  Expect(machine.IsCursorAt(0, TextScreen::ColumnCount - 1));

  // A full row and a new line leave no empty row.
  machine.Write("\n" + full + "y");

  Expect(machine.GetRow(0) == full);
  Expect(machine.GetRow(1) == full);
  Expect(machine.GetRow(2) == "y");
}

TEST(TextScreenScrollsAtTheEnd) {
  ScreenMachine machine;

  for (Size line = 0; line < TextScreen::RowCount + 5; ++line) {
    machine.Write("\nline " + std::to_string(line));
  }

  for (Size row = 0; row < TextScreen::RowCount; ++row) {
    Expect(machine.GetRow(row) == "line " + std::to_string(row + 5));
  }

  machine.Write("\n");

  Expect(machine.GetRow(TextScreen::RowCount - 1).empty());
  Expect(machine.IsCursorAt(TextScreen::RowCount - 1, 0));
  Expect(machine.Cells[TextScreen::CellCount] == ScreenMachine::Untouched);
}

TEST(TextScreenErasesAcrossRows) {
  ScreenMachine machine;
  std::string text(TextScreen::ColumnCount + 2, 'x');

  machine.Write(text);

  for (Size index = 0; index < text.size() - 1; ++index) {
    machine.Write("\b \b");
  }

  Expect(machine.GetRow(0) == "x");
  Expect(machine.GetRow(1).empty());
  Expect(machine.IsCursorAt(0, 1));

  // There is nothing before the top left.
  machine.Write("\b\b\b");

  Expect(machine.IsCursorAt(0, 0));
}

TEST(TextScreenMovesToTabStops) {
  ScreenMachine machine;

  machine.Write("a\tb\t\tc");

  Expect(machine.GetRow(0) == "a       b               c");
}

TEST(TextScreenLeavesOutOtherControlCharacters) {
  ScreenMachine machine;

  machine.Write(std::string("a\0\x1B\x7F", 4) + "b");

  Expect(machine.GetRow(0) == "ab");
}

TEST(TextScreenIgnoresTextBeforeItHasMemory) {
  TextScreen screen;

  screen.Put('a');

  Expect(screen.GetCursor() == 0);
}
