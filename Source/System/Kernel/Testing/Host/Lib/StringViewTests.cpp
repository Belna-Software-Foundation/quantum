/**
 * @file System/Kernel/Testing/Host/Lib/StringViewTests.cpp
 * @brief Implements tests for @ref Kernel::StringView.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <StringView.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

static_assert(StringView().IsEmpty());
static_assert(StringView("").IsEmpty());
static_assert(StringView("abc").GetLength() == 3);
static_assert(StringView("abc") == "abc");
static_assert(StringView("abc") != "abd");
static_assert(StringView("abc") != "ab");
static_assert(StringView("abc") != "ABC");
static_assert(StringView("") == StringView());

TEST(StringViewFindsAndCuts) {
  StringView text = "one/two/";

  Expect(text.Find('/') == 3);
  Expect(text.GetFirst(3) == "one");
  Expect(text.GetRest(4) == "two/");
  Expect(text.GetRest(8).IsEmpty());
  Expect(text.GetFirst(0).IsEmpty());
  Expect(text.Find('x') == text.GetLength());
  Expect(StringView().Find('x') == 0);
}

TEST(StringViewNeedsNoNullCharacter) {
  const char characters[] = {'a', 'b', '\0', 'c'};
  StringView text(characters, 4);

  Expect(text.GetLength() == 4);
  Expect(text.GetData() == characters);
  Expect(text.Find('c') == 3);
  Expect(text != "ab");
  Expect(text.GetFirst(text.Find('\0')) == "ab");
}
