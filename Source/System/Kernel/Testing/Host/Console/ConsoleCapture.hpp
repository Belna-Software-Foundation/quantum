/**
 * @file System/Kernel/Testing/Host/Console/ConsoleCapture.hpp
 * @brief Implements a console sink that tests read the output from.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <string>

#include <Console/Console.hpp>
#include <Console/IOutputSink.hpp>

namespace Kernel::Testing {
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
   * @details The console has no way to remove a sink, so all tests share one.
   * @return The sink, with nothing in it.
   */
  inline CapturingSink& GetCapture() {
    static CapturingSink capture;
    static bool added = false;

    if (!added) {
      AddOutputSink(capture);
      added = true;
    }

    static_cast<void>(capture.Take());

    return capture;
  }
}
