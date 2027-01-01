/**
 * @file System/Programs/Hello/Main.cpp
 * @brief Implements the first program, which greets and shows a file.
 * @details The kernel runs it at every start. Its exit code is 0, or says what
 *          went wrong, so it also checks that programs work.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <ObjectHandle.hpp>
#include <Program.hpp>
#include <Result.hpp>
#include <StringView.hpp>
#include <Types.hpp>

using Kernel::Result;
using Kernel::StringView;
using Runtime::ObjectHandle;

namespace {
  /**
   * @brief The exit codes.
   */
  enum class Outcome : UInt32 {
    /**
     * @brief All is well.
     */
    Success = 0,

    /**
     * @brief The console did not take the text.
     */
    ConsoleFailed = 1,

    /**
     * @brief The file could not be opened.
     */
    FileNotOpened = 2,

    /**
     * @brief The file could not be read.
     */
    FileNotRead = 3,

    /**
     * @brief A handle could still be used after it was closed.
     */
    HandleNotClosed = 4
  };

  /**
   * @brief The file to show.
   */
  constexpr StringView WelcomePath = "Welcome.txt";

  /**
   * @brief Copies the rest of a file to the console.
   * @param file The file.
   * @param console The console.
   * @return How it went.
   */
  Outcome ShowFile(const ObjectHandle& file, const ObjectHandle& console) {
    char text[64];

    while (true) {
      Result<Size> read = file.Read(text, sizeof(text));

      if (!read) {
        return Outcome::FileNotRead;
      } else if (read.GetValue() == 0) {
        return Outcome::Success;
      } else if (!console.Write(StringView(text, read.GetValue()))) {
        return Outcome::ConsoleFailed;
      }
    }
  }

  /**
   * @brief Closes a file, and checks that its number means nothing afterwards.
   * @param file The file.
   * @return How it went.
   */
  Outcome CheckClosing(ObjectHandle& file) {
    ObjectHandle copy(file.GetNumber());
    char byte = 0;
    bool isClosed =
      file.Close().HasValue() &&
      copy.Read(&byte, 1).HasError() &&
      copy.Close().HasError();

    return isClosed ? Outcome::Success : Outcome::HandleNotClosed;
  }

  /**
   * @brief Greets and shows the file.
   * @param objects What the program starts with.
   * @return How it went.
   */
  Outcome Greet(const Runtime::StartingObjects& objects) {
    if (!objects.Console.Write("Hello from user mode!\n")) {
      return Outcome::ConsoleFailed;
    } else {
      Result<ObjectHandle> file = objects.Files.Open(WelcomePath);

      if (!file) {
        return Outcome::FileNotOpened;
      } else {
        Outcome shown = ShowFile(file.GetValue(), objects.Console);

        return shown == Outcome::Success
          ? CheckClosing(file.GetValue())
          : shown;
      }
    }
  }
}

UInt32 Main(Runtime::StartingObjects& objects) {
  return static_cast<UInt32>(Greet(objects));
}
