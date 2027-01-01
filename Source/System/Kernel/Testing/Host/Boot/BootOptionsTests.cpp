/**
 * @file System/Kernel/Testing/Host/Boot/BootOptionsTests.cpp
 * @brief Implements tests for the @ref Kernel::BootOptions.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Boot/BootOptions.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

TEST(BootOptionsFindsValuesByName) {
  BootOptions options("FirstProgram=/Programs/Hello Empty= Last=a=b");

  Expect(options.Find("FirstProgram").GetValue() == "/Programs/Hello");
  Expect(options.Find("Empty").GetValue().IsEmpty());
  Expect(options.Find("Last").GetValue() == "a=b");
}

TEST(BootOptionsReportsMissingOptions) {
  BootOptions options("  Word Name=Value  ");

  Expect(options.Find("Name").GetValue() == "Value");
  Expect(options.Find("Word").GetError() == Error::NotFound);
  Expect(options.Find("name").GetError() == Error::NotFound);
  Expect(options.Find("Nam").GetError() == Error::NotFound);
  Expect(options.Find("Value").GetError() == Error::NotFound);
  Expect(options.Find("").GetError() == Error::NotFound);
  Expect(BootOptions("").Find("Name").GetError() == Error::NotFound);
}

TEST(BootOptionsReturnsTheFirstOfSeveral) {
  Expect(BootOptions("A=1 A=2").Find("A").GetValue() == "1");
}
