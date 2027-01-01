/**
 * @file System/Kernel/Testing/Host/Console/OutputBufferTests.cpp
 * @brief Implements tests for the @ref Kernel::OutputBuffer.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <Arch.hpp>
#include <Console/OutputBuffer.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief The character that makes a @ref RecordingSink run its action.
   */
  constexpr char Trigger = '!';

  /**
   * @brief Thrown by an action to leave the interrupted code for good, as a
   *        panic does.
   */
  struct Stopped {};

  /**
   * @brief A sink that keeps what it receives, and can act in the middle of it
   *        like an interrupt handler or an exception.
   */
  class RecordingSink final : public IOutputSink {
    public:
      void Put(char character) override {
        if (character == Trigger && Action) {
          std::function<void()> action = std::move(Action);

          Action = nullptr;
          action();
        }

        Text += character;
        InterruptsWereEnabled = Arch::AreInterruptsEnabled();
      }

      /**
       * @brief The text received.
       */
      std::string Text;

      /**
       * @brief What to run, once, before taking the first @ref Trigger.
       */
      std::function<void()> Action;

      /**
       * @brief Whether interrupts were enabled at the last character.
       */
      bool InterruptsWereEnabled = false;
  };

  /**
   * @brief A sink so slow that a timer interrupt arrives at every character.
   */
  class SlowSink final : public IOutputSink {
    public:
      /**
       * @brief Creates the sink.
       * @param machine The machine whose timer interrupts it.
       */
      explicit SlowSink(SchedulerMachine& machine) : Machine(machine) {}

      void Put(char character) override {
        Machine.Tick();

        Text += character;
      }

      /**
       * @brief The text received.
       */
      std::string Text;

    private:
      /**
       * @brief The machine whose timer interrupts the sink.
       */
      SchedulerMachine& Machine;
  };

  /**
   * @brief Writes a message.
   * @param buffer The buffer to write it to.
   * @param text The message.
   * @return The number of messages lost, as reported by the buffer.
   */
  Size Write(OutputBuffer& buffer, const std::string& text) {
    buffer.BeginMessage();

    for (char character : text) {
      buffer.Append(character);
    }

    return buffer.EndMessage();
  }
}

TEST(OutputBufferSendsMessagesRightAway) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;

  Expect(buffer->AddSink(sink) == 0);
  Expect(Write(*buffer, "one") == 0);
  Expect(sink.Text == "one");
  Expect(Write(*buffer, "two") == 0);
  Expect(sink.Text == "onetwo");
}

TEST(OutputBufferKeepsMessagesForTheFirstSink) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink first;
  RecordingSink second;

  Expect(Write(*buffer, "early ") == 0);
  Expect(buffer->AddSink(first) == 0);
  Expect(first.Text == "early ");
  Expect(buffer->AddSink(second) == 0);
  Expect(Write(*buffer, "late") == 0);
  Expect(first.Text == "early late");
  Expect(second.Text == "late");
}

TEST(OutputBufferDisablesInterruptsOnlyWhileStoring) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;

  Expect(buffer->AddSink(sink) == 0);

  Arch::EnableInterrupts();
  buffer->BeginMessage();

  Expect(!Arch::AreInterruptsEnabled());

  buffer->Append('a');

  Expect(buffer->EndMessage() == 0);
  Expect(sink.InterruptsWereEnabled);
  Expect(Arch::AreInterruptsEnabled());
}

TEST(OutputBufferFinishesAMessageBeforeOneFromAnInterrupt) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;

  Expect(buffer->AddSink(sink) == 0);

  sink.Action = [&] {
    Expect(Write(*buffer, "[interrupt]") == 0);
    Expect(sink.Text == "[mes");
  };

  Expect(Write(*buffer, "[mes!sage]") == 0);
  Expect(sink.Text == "[mes!sage][interrupt]");
}

TEST(OutputBufferHoldsExactlyItsCapacity) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;
  std::string full(OutputBuffer::Capacity, 'x');

  Expect(Write(*buffer, full) == 0);
  Expect(Write(*buffer, "y") == 0);
  Expect(Write(*buffer, "z") == 0);
  Expect(buffer->AddSink(sink) == 2);
  Expect(sink.Text == full);
  Expect(Write(*buffer, full + "x") == 1);
  Expect(Write(*buffer, full) == 0);
  Expect(sink.Text == full + full);
}

TEST(OutputBufferLosesOnlyMessagesThatDoNotFit) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;
  std::string most(OutputBuffer::Capacity - 4, 'x');

  Expect(Write(*buffer, most) == 0);
  Expect(Write(*buffer, "12345") == 0);
  Expect(Write(*buffer, "1234") == 0);
  Expect(buffer->AddSink(sink) == 1);
  Expect(sink.Text == most + "1234");
}

TEST(OutputBufferKeepsMessagesWholeWhenWrappingAround) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;
  std::string expected;

  Expect(buffer->AddSink(sink) == 0);

  for (int number = 0; expected.size() < OutputBuffer::Capacity * 3; ++number) {
    std::string message = "message " + std::to_string(number) + "\n";

    expected += message;

    Expect(Write(*buffer, message) == 0);
  }

  Expect(sink.Text == expected);
}

TEST(OutputBufferEmergencyContinuesACutOffMessage) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;

  Expect(buffer->AddSink(sink) == 0);

  sink.Action = [&] {
    Expect(Write(*buffer, "[waiting]") == 0);
    Expect(buffer->BeginEmergency() == 0);
    Expect(Write(*buffer, "[panic]") == 0);

    throw Stopped {};
  };

  bool stopped = false;

  try {
    static_cast<void>(Write(*buffer, "[mes!sage]"));
  } catch (const Stopped&) {
    stopped = true;
  }

  Expect(stopped);
  Expect(sink.Text == "[mes!sage][waiting][panic]");
}

TEST(OutputBufferEmergencyIgnoresAHeldLock) {
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;

  Expect(buffer->AddSink(sink) == 0);

  buffer->BeginMessage();
  buffer->Append('x');

  Expect(buffer->BeginEmergency() == 0);
  Expect(Write(*buffer, "[panic]") == 0);
  Expect(buffer->BeginEmergency() == 0);
  Expect(sink.Text == "[panic]");
}

TEST(OutputBufferEmergencyReportsLostMessages) {
  auto buffer = std::make_unique<OutputBuffer>();

  Expect(Write(*buffer, std::string(OutputBuffer::Capacity + 1, 'x')) == 0);
  Expect(buffer->BeginEmergency() == 1);
  Expect(buffer->BeginEmergency() == 0);
}

TEST(OutputBufferKeepsMessagesFromThreadsWhole) {
  constexpr int ThreadCount = 4;
  constexpr int MessagesPerThread = 500;

  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;
  std::vector<std::thread> threads;
  std::vector<Size> lost(ThreadCount);

  Expect(buffer->AddSink(sink) == 0);

  for (int thread = 0; thread < ThreadCount; ++thread) {
    threads.emplace_back([&, thread] {
      for (int number = 0; number < MessagesPerThread; ++number) {
        lost[thread] += Write(
          *buffer,
          "thread " + std::to_string(thread) + " " + std::to_string(number) +
            "\n"
        );
      }
    });
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  std::istringstream lines(sink.Text);
  std::string line;
  std::vector<int> last(ThreadCount, -1);
  Size received = 0;

  while (std::getline(lines, line)) {
    std::istringstream words(line);
    std::string word;
    int thread = -1;
    int number = -1;

    words >> word >> thread >> number;

    Assert(word == "thread" && thread >= 0 && thread < ThreadCount);
    Expect(words.eof());
    Expect(number > last[thread]);

    last[thread] = number;
    ++received;
  }

  for (Size count : lost) {
    received += count;
  }

  Expect(received == Size(ThreadCount) * MessagesPerThread);
}

TEST(OutputBufferMakesThreadsWaitForASlowSink) {
  SchedulerMachine machine;
  auto buffer = std::make_unique<OutputBuffer>();
  SlowSink sink(machine);
  std::string message(99, 'x');
  Size lost = 0;
  FunctionWork work([&] {
    for (int number = 0; number < 1000; ++number) {
      lost += Write(*buffer, message + "\n");
    }
  });
  Thread first("First", work);
  Thread second("Second", work);

  machine.Boot();

  Expect(buffer->AddSink(sink) == 0);

  Assert(machine.Threads.Start(first).HasValue());
  Assert(machine.Threads.Start(second).HasValue());

  machine.Threads.Join(first);
  machine.Threads.Join(second);

  Expect(lost == 0);
  Expect(sink.Text.size() == 2000 * (message.size() + 1));

  std::istringstream lines(sink.Text);
  std::string line;

  while (std::getline(lines, line)) {
    Expect(line == message);
  }
}

TEST(OutputBufferDoesNotWaitWithInterruptsDisabled) {
  SchedulerMachine machine;
  auto buffer = std::make_unique<OutputBuffer>();
  RecordingSink sink;
  std::string half(OutputBuffer::WaitThreshold, 'x');

  machine.Boot();

  Expect(buffer->AddSink(sink) == 0);

  sink.Action = [&] {
    InterruptGuard guard;

    Expect(Write(*buffer, half) == 0);
    Expect(Write(*buffer, "[interrupt]") == 0);
  };

  Expect(Write(*buffer, "!") == 0);
  Expect(sink.Text == "!" + half + "[interrupt]");
}
