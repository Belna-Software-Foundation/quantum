/**
 * @file System/Kernel/Testing/Host/Console/FormatterTests.cpp
 * @brief Implements tests for @ref Kernel::Formatter. The console's tests
 *        cover each specifier, since the console formats with one.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <Base/Types.hpp>
#include <Base/VariableArguments.hpp>
#include <Console/Formatter.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief A sink that keeps what it receives in a string.
   */
  class StringSink final : public IOutputSink {
    public:
      /**
       * @brief The text received so far.
       */
      std::string Text;

      /**
       * @brief Adds a character to @ref Text.
       * @param character The character.
       */
      void Put(char character) override {
        Text += character;
      }
  };

  /**
   * @brief Formats through @ref Kernel::Formatter::FormatArguments, the way a
   *        function that takes `...` itself does.
   * @param sink The sink to write to.
   * @param format The format string.
   */
  [[gnu::format(printf, 2, 3)]] void FormatWithList(
    IOutputSink& sink,
    const char* format,
    ...
  ) {
    VariableArguments arguments;

    VA_START(arguments, format);
    Formatter(sink).FormatArguments(format, arguments);
    VA_END(arguments);
  }
}

TEST(FormatterWritesToItsSink) {
  StringSink sink;
  Formatter formatter(sink);

  formatter.Format("%s has %u pages", "Normal", 42u);

  Expect(sink.Text == "Normal has 42 pages");

  formatter.Format(" (%zu KiB)", Size(168));

  Expect(sink.Text == "Normal has 42 pages (168 KiB)");
}

TEST(FormatterWritesTextWithoutSpecifiersAsItIs) {
  StringSink sink;

  Formatter(sink).Format("100%% plain\n");

  Expect(sink.Text == "100% plain\n");
}

TEST(FormatterTakesAnArgumentList) {
  StringSink sink;

  FormatWithList(sink, "%-4d|%04X|%c|%ju", -7, 0xBEEFu, 'q', UInt64(1) << 40);

  Expect(sink.Text == "-7  |BEEF|q|1099511627776");
}

TEST(FormattersShareNothingButTheirSinks) {
  StringSink first;
  StringSink second;
  Formatter toFirst(first);
  Formatter toSecond(second);

  toFirst.Format("%d", 1);
  toSecond.Format("%d", 2);
  toFirst.Format("%d", 3);

  Expect(first.Text == "13");
  Expect(second.Text == "2");
}
