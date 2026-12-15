/**
 * @file System/Kernel/Console.hpp
 * @brief Declares the kernel console: formatted text output to every
 *        registered @ref Kernel::IOutputSink.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <IOutputSink.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Starts sending console output to a sink.
   * @details
   *   Output goes to every sink added so far, in the order they were added.
   *   What is written before the first sink is added is kept and sent to that
   *   one. Later sinks only receive what is written after they were added.
   *
   *   Panics if there are already @ref OutputBuffer::MaximumSinks sinks.
   * @param sink
   *   The sink, ready to take output. It is never removed, so it must exist
   *   for as long as the kernel runs. Adding it twice repeats its output.
   */
  void AddOutputSink(IOutputSink& sink);

  /**
   * @brief Makes the console safe to use for code that stops the kernel.
   * @details
   *   Normal output takes a lock, and may leave the sending to the code it
   *   interrupted. If that code never runs again, the output never appears, or
   *   the lock is never free. After this call, output goes straight to the
   *   sinks instead, following whatever was still waiting to be sent.
   *
   *   There is no way back, so call it only when the kernel can't continue,
   *   with interrupts disabled, before reporting why. @ref Panic calls it too.
   *   Further calls do nothing.
   */
  void BeginEmergencyOutput();

  /**
   * @brief Writes one character to the console, without formatting.
   * @param character The character. `\n` ends the line.
   */
  void Put(char character);

  /**
   * @brief Writes formatted text to the console.
   * @details
   *   Characters in `format` are written as they are, except for specifiers.
   *   Each specifier starts with `%` and is replaced by the next argument:
   *
   *   - `%s`: a null-terminated string; `(null)` if the pointer is null.
   *   - `%c`: one character; nothing if it is `\0`.
   *   - `%d` or `%i`: a signed number in decimal.
   *   - `%u`: an unsigned number in decimal.
   *   - `%x` or `%X`: an unsigned number in hexadecimal, with lowercase or
   *     uppercase digits and no `0x`.
   *   - `%p`: a pointer, as `0x` and every digit, so addresses line up:
   *     `0xC0101000`.
   *   - `%%`: a single `%`; takes no argument.
   *
   *   A number wider than 32 bits, or whose width depends on the architecture,
   *   needs its size before the letter: `%zu` for @ref Size and @ref UIntPtr,
   *   `%ju` for @ref UInt64, and `%lu` and `%llu` for `unsigned long` and
   *   `unsigned long long`. The same goes for `d`, `i`, `x` and `X`.
   *
   *   A number right after the `%` is the least number of characters to write.
   *   Shorter values get spaces in front: `%5u` writes 42 as `   42`. Starting
   *   it with `0` fills with zeros instead (`%08X`), and starting it with `-`
   *   puts the spaces after the value (`%-5u`).
   *
   *   Nothing else is supported, floating-point numbers and precisions (`%.3s`)
   *   included. From the first unsupported specifier on, `format` is written
   *   out as it is. The compiler checks that the arguments match `format`, but
   *   does not know which specifiers are unsupported here.
   *
   *   The text of one call stays together, also when interrupt handlers or
   *   other threads write at the same time. Separate calls don't, so write a
   *   whole line with one call.
   *
   *   Allocates nothing and can be called with interrupts disabled, so it works
   *   in interrupt handlers. It returns before the text is sent if other output
   *   is being sent already. Text that doesn't fit among what is still waiting
   *   (@ref OutputBuffer::Capacity characters) is lost, and the console writes
   *   a note with the number of calls whose text was lost.
   *
   *   Code that stops the kernel must call @ref BeginEmergencyOutput first.
   * @param format
   *   The null-terminated text to write. Always a string literal: write other
   *   strings with `%s`, since a `%` in them would be taken for a specifier.
   */
  [[gnu::format(printf, 1, 2)]] void Print(const char* format, ...);

  /**
   * @brief Writes formatted text to the console, then ends the line.
   * @param format The text to write, as for @ref Print, without a final `\n`.
   */
  [[gnu::format(printf, 1, 2)]] void PrintLine(const char* format, ...);

  /**
   * @brief Ends the line, or writes an empty one if nothing is on it yet.
   */
  void PrintLine();
}
