/**
 * @file System/Kernel/Testing/Host/Console/ConsoleTests.cpp
 * @brief Implements tests for the console's formatting and output sinks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <climits>
#include <cstdio>
#include <string>

#include <Console/Console.hpp>
#include <Console/OutputBuffer.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief A sink that keeps what it receives.
   */
  class CapturingSink final : public IOutputSink {
    public:
      void Put(char character) override {
        Text += character;
      }

      /**
       * @brief Returns the text received since the last call.
       * @return The text.
       */
      std::string Take() {
        std::string text = Text;

        Text.clear();

        return text;
      }

    private:
      /**
       * @brief The text received and not yet taken.
       */
      std::string Text;
  };

  /**
   * @brief Returns the sink the tests read, added to the console once.
   * @details The console has no way to remove a sink, so the tests share one.
   * @return The sink, with nothing in it.
   */
  CapturingSink& GetCapture() {
    static CapturingSink capture;
    static bool added = false;

    if (!added) {
      AddOutputSink(capture);
      added = true;
    }

    static_cast<void>(capture.Take());

    return capture;
  }

  /**
   * @brief Formats with both @ref Kernel::Print and the standard library.
   * @tparam ArgumentTypes The types of the arguments.
   * @param format The format string.
   * @param arguments Its arguments.
   * @return Whether both gave the same text.
   */
  template<typename... ArgumentTypes>
  bool MatchesStandard(const char* format, ArgumentTypes... arguments) {
    CapturingSink& capture = GetCapture();
    char expected[256];

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wformat-security"
#pragma clang diagnostic ignored "-Wformat-nonliteral"
    std::snprintf(expected, sizeof(expected), format, arguments...);
    Print(format, arguments...);
#pragma clang diagnostic pop

    return capture.Take() == expected;
  }
}

TEST(ConsolePutWritesOneCharacter) {
  CapturingSink& capture = GetCapture();

  Put('%');
  Put('\n');

  Expect(capture.Take() == "%\n");
}

TEST(ConsolePrintLineEndsTheLine) {
  CapturingSink& capture = GetCapture();

  Print("no newline");

  Expect(capture.Take() == "no newline");

  PrintLine("%s %u", "line", 1u);

  Expect(capture.Take() == "line 1\n");

  PrintLine();

  Expect(capture.Take() == "\n");
}

TEST(ConsolePrintsText) {
  CapturingSink& capture = GetCapture();
  const char* missing = nullptr;

  Expect(MatchesStandard("%s and %s", "one", "two"));
  Expect(MatchesStandard("[%s]", ""));
  Expect(MatchesStandard("[%c%c]", 'a', '%'));
  Expect(MatchesStandard("[%8s] [%-8s] [%2s]", "abc", "abc", "abc"));
  Expect(MatchesStandard("[%3c] [%-3c]", 'x', 'y'));

  Print("100%% of %s", missing);

  Expect(capture.Take() == "100% of (null)");
}

TEST(ConsolePrintsDecimalNumbers) {
  Expect(MatchesStandard("%d %i %d", 0, -1, 42));
  Expect(MatchesStandard("%d %d", INT_MIN, INT_MAX));
  Expect(MatchesStandard("%u %u", 0u, UINT_MAX));
  Expect(MatchesStandard("%ld %lu", LONG_MIN, ULONG_MAX));
  Expect(MatchesStandard("%lld %lld", LLONG_MIN, LLONG_MAX));
  Expect(MatchesStandard("%llu", ULLONG_MAX));
  Expect(MatchesStandard("%zu %zd", ~Size(0), Offset(-5)));
  Expect(MatchesStandard("%ju %jd", ~UInt64(0), Int64(-5)));
}

TEST(ConsolePrintsEveryPowerOfTenAndItsNeighbors) {
  UInt64 power = 1;

  for (int exponent = 0; exponent < 20; ++exponent) {
    Expect(MatchesStandard("%ju", power - 1));
    Expect(MatchesStandard("%ju", power));
    Expect(MatchesStandard("%ju", power + 1));

    power *= 10;
  }
}

TEST(ConsolePrintsHexadecimalNumbers) {
  Expect(MatchesStandard("%x %X", 0u, 0u));
  Expect(MatchesStandard("%x %X", 0xC010'1ABFu, 0xC010'1ABFu));
  Expect(MatchesStandard("%zx", ~Size(0)));
  Expect(MatchesStandard("%jX %llx", ~UInt64(0), 0x1234'5678'9ABC'DEF0ull));
}

TEST(ConsolePadsNumbers) {
  Expect(MatchesStandard("[%5u] [%-5u] [%05u]", 42u, 42u, 42u));
  Expect(MatchesStandard("[%5d] [%-5d] [%05d]", -42, -42, -42));
  Expect(MatchesStandard("[%08X] [%8x] [%-8x]", 0xABCu, 0xABCu, 0xABCu));
  Expect(MatchesStandard("[%2u] [%02d]", 12345u, -12345));
  Expect(MatchesStandard("[%30ju] [%030jd]", ~UInt64(0), Int64(-1)));
  Expect(MatchesStandard("[%-05u]", 42u));
}

TEST(ConsolePrintsEveryDigitOfPointers) {
  CapturingSink& capture = GetCapture();
  std::string zeros(sizeof(void*) * 2 - 8, '0');

  Print("%p", reinterpret_cast<void*>(UIntPtr(0xC010'1ABF)));

  Expect(capture.Take() == "0x" + zeros + "C0101ABF");

  Print("%p", static_cast<void*>(nullptr));

  Expect(capture.Take() == "0x" + zeros + "00000000");
}

TEST(ConsoleKeepsArgumentsOfMixedSizesInStep) {
  Expect(
    MatchesStandard(
      "%u %ju %c %zu %s %llx %d %lu",
      1u,
      ~UInt64(0),
      'c',
      Size(3),
      "four",
      5ull,
      -6,
      7ul
    )
  );
}

TEST(ConsoleWritesUnsupportedSpecifiersAsTheyAre) {
  CapturingSink& capture = GetCapture();

  Print("%u then %.3s and %u", 1u, "text", 2u);

  Expect(capture.Take() == "1 then %.3s and %u");

  Print("%f", 1.0);

  Expect(capture.Take() == "%f");

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wformat"
  Print("cut short %");

  Expect(capture.Take() == "cut short %");

  Print("cut short %-5l");

  Expect(capture.Take() == "cut short %-5l");
#pragma clang diagnostic pop
}

TEST(ConsoleNotesLostMessages) {
  // Prints more than the buffer holds while the console is sending, as an
  // interrupt handler could.
  class FloodingSink final : public IOutputSink {
    public:
      void Put(char character) override {
        if (character == '!') {
          for (Size sent = 0; sent < OutputBuffer::Capacity + 8; sent += 4) {
            Print("%s", "wait");
          }
        }
      }
  };

  static FloodingSink flood;

  CapturingSink& capture = GetCapture();

  AddOutputSink(flood);
  Print("!");

  std::string text = capture.Take();

  // The `!` still takes up its place in the buffer while it is being sent, so
  // one message less fits.
  Expect(text.size() > OutputBuffer::Capacity - 4);
  Expect(text.starts_with("!waitwait"));
  Expect(text.ends_with("waitwaitConsole: messages lost: 3\n"));

  PrintLine("after");

  Expect(capture.Take() == "after\n");
}

TEST(ConsoleWritesToEverySinkUpToTheLimit) {
  // The tests' own sink and the flooding one are there already.
  static CapturingSink others[OutputBuffer::MaximumSinks - 2];
  static CapturingSink oneTooMany;

  CapturingSink& capture = GetCapture();

  for (CapturingSink& other : others) {
    AddOutputSink(other);
  }

  ExpectPanic(AddOutputSink(oneTooMany));

  PrintLine("to all");

  Expect(capture.Take() == "to all\n");
  Expect(oneTooMany.Take().empty());

  for (CapturingSink& other : others) {
    Expect(other.Take() == "to all\n");
  }
}
