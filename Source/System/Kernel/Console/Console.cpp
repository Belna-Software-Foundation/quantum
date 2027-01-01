/**
 * @file System/Kernel/Console/Console.cpp
 * @brief Implements the kernel console: hands formatted messages to the
 *        @ref Kernel::OutputBuffer.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/Console.hpp>
#include <Console/Formatter.hpp>
#include <Console/OutputBuffer.hpp>
#include <VariableArguments.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Holds the console's messages and sinks.
     * @details Constant initialized: no constructor runs for globals.
     */
    OutputBuffer ConsoleOutput;

    /**
     * @brief Adds what it is given to the message being written to
     *        @ref ConsoleOutput.
     * @details What a @ref Formatter for the console writes to. Only usable
     *          between @ref OutputBuffer::BeginMessage and
     *          @ref OutputBuffer::EndMessage.
     */
    class ConsoleMessageSink final : public IOutputSink {
      public:
        /**
         * @brief Adds a character to the message.
         * @param character The character.
         */
        void Put(char character) override {
          ConsoleOutput.Append(character);
        }
    };

    /**
     * @brief The sink of the message being written.
     * @details Constant initialized, like @ref ConsoleOutput.
     */
    ConsoleMessageSink ConsoleMessage;

    /**
     * @brief Writes a note about lost messages, if there are any.
     * @param lost The number of messages lost.
     */
    void ReportLostMessages(Size lost) {
      while (lost > 0) {
        ConsoleOutput.BeginMessage();
        Formatter(ConsoleMessage).Format("Console: messages lost: %zu\n", lost);

        lost = ConsoleOutput.EndMessage();
      }
    }
  }

  void AddOutputSink(IOutputSink& sink) {
    ReportLostMessages(ConsoleOutput.AddSink(sink));
  }

  void BeginEmergencyOutput() {
    ReportLostMessages(ConsoleOutput.BeginEmergency());
  }

  void Put(char character) {
    ConsoleOutput.BeginMessage();
    ConsoleOutput.Append(character);
    ReportLostMessages(ConsoleOutput.EndMessage());
  }

  void PutText(const char* text, Size length) {
    ConsoleOutput.BeginMessage();

    for (Size index = 0; index < length; ++index) {
      ConsoleOutput.Append(text[index]);
    }

    ReportLostMessages(ConsoleOutput.EndMessage());
  }

  void Print(const char* format, ...) {
    VariableArguments arguments;

    VA_START(arguments, format);
    ConsoleOutput.BeginMessage();
    Formatter(ConsoleMessage).FormatArguments(format, arguments);
    ReportLostMessages(ConsoleOutput.EndMessage());
    VA_END(arguments);
  }

  void PrintLine(const char* format, ...) {
    VariableArguments arguments;

    VA_START(arguments, format);
    ConsoleOutput.BeginMessage();
    Formatter(ConsoleMessage).FormatArguments(format, arguments);
    ConsoleOutput.Append('\n');
    ReportLostMessages(ConsoleOutput.EndMessage());
    VA_END(arguments);
  }

  void PrintLine() {
    Put('\n');
  }
}
