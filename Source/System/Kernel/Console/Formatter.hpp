/**
 * @file System/Kernel/Console/Formatter.hpp
 * @brief Declares @ref Kernel::Formatter, which turns a format string and its
 *        arguments into text.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Base/VariableArguments.hpp>
#include <Console/IOutputSink.hpp>

namespace Kernel {
  /**
   * @brief Writes formatted text to an @ref IOutputSink, one character at a
   *        time.
   * @details
   *   Characters in a format string are written as they are, except for
   *   specifiers. Each specifier starts with `%` and is replaced by the next
   *   argument:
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
   *   included. From the first unsupported specifier on, the format string is
   *   written out as it is.
   *
   *   A formatter keeps nothing but its sink. It allocates nothing and takes
   *   no lock, so it can be used wherever its sink can.
   */
  class Formatter {
    public:
      /**
       * @brief Creates a formatter that writes to a sink.
       * @param sink The sink, which must outlive the formatter.
       */
      constexpr explicit Formatter(IOutputSink& sink) : Sink(sink) {}

      /**
       * @brief Writes formatted text to the sink.
       * @details The compiler checks that the arguments match `format`, but
       *          does not know which specifiers are unsupported here.
       * @param format
       *   The null-terminated text to write, as the class describes. Always a
       *   string literal: write other strings with `%s`, since a `%` in them
       *   would be taken for a specifier.
       */
      [[gnu::format(printf, 2, 3)]] void Format(const char* format, ...);

      /**
       * @brief Writes formatted text to the sink, for a function that takes
       *        `...` itself.
       * @details Like @ref Format, but with the arguments in a list, which the
       *          caller starts with @ref VA_START and ends with @ref VA_END.
       * @param format The null-terminated text to write.
       * @param arguments The arguments for its specifiers. Left past the ones
       *                  that were written.
       */
      void FormatArguments(const char* format, VariableArguments& arguments);

    private:
      /**
       * @brief The type of a number argument, from the letters before its
       *        conversion.
       */
      enum class NumberType {
        /**
         * @brief No letters: `int`.
         */
        Int,

        /**
         * @brief `l`: `long`.
         */
        Long,

        /**
         * @brief `ll`: `long long`.
         */
        LongLong,

        /**
         * @brief `z`: @ref Size, or @ref Offset if signed.
         */
        PointerSized,

        /**
         * @brief `j`: @ref UInt64, or @ref Int64 if signed.
         */
        Bits64
      };

      /**
       * @brief A parsed format specifier, such as `%-8zu`.
       */
      struct FormatSpecifier {
          /**
           * @brief Whether the padding goes after the value (`-`).
           */
          bool AlignLeft = false;

          /**
           * @brief Whether the padding is zeros (`0`).
           */
          bool PadWithZeros = false;

          /**
           * @brief The least number of characters to write.
           */
          Size Width = 0;

          /**
           * @brief The type of the argument, if it is a number.
           */
          NumberType Type = NumberType::Int;

          /**
           * @brief The final letter, which says how to write the argument.
           */
          char Conversion = '\0';
      };

      /**
       * @brief Where the text goes.
       */
      IOutputSink& Sink;

      /**
       * @brief Writes a character a number of times.
       * @param character The character.
       * @param count How many times to write it.
       */
      void PutRepeated(char character, Size count);

      /**
       * @brief Writes a null-terminated string.
       * @param text The string.
       */
      void PutString(const char* text);

      /**
       * @brief Writes a value, padded to the specifier's width.
       * @param specifier The specifier.
       * @param prefix What goes before the value and any zeros: a sign, or
       *               nothing.
       * @param text The null-terminated value.
       */
      void PutPadded(
        const FormatSpecifier& specifier,
        const char* prefix,
        const char* text
      );

      /**
       * @brief Writes a number in decimal.
       * @param specifier The specifier, for padding.
       * @param prefix The sign, or an empty string.
       * @param value The number, without its sign.
       */
      void PutDecimal(
        const FormatSpecifier& specifier,
        const char* prefix,
        UInt64 value
      );

      /**
       * @brief Writes a number in hexadecimal.
       * @param specifier The specifier, for padding.
       * @param prefix What goes before the digits, or an empty string.
       * @param value The number.
       * @param minimumDigits The fewest digits to write, at least 1.
       * @param digitCharacters The 16 characters to use as digits.
       */
      void PutHexadecimal(
        const FormatSpecifier& specifier,
        const char* prefix,
        UInt64 value,
        Size minimumDigits,
        const char* digitCharacters
      );

      /**
       * @brief Takes the next argument as a signed number.
       * @param arguments The arguments.
       * @param type The argument's type.
       * @return The number.
       */
      [[nodiscard]] static Int64 TakeSigned(
        VariableArguments& arguments,
        NumberType type
      );

      /**
       * @brief Takes the next argument as an unsigned number.
       * @param arguments The arguments.
       * @param type The argument's type.
       * @return The number.
       */
      [[nodiscard]] static UInt64 TakeUnsigned(
        VariableArguments& arguments,
        NumberType type
      );

      /**
       * @brief Parses a specifier.
       * @param text The format string, right after the `%`.
       * @param specifier Receives the specifier. Its conversion is whatever
       *                  character is there, supported or not.
       * @return The conversion's place in the format string.
       */
      [[nodiscard]] static const char* ParseSpecifier(
        const char* text,
        FormatSpecifier& specifier
      );

      /**
       * @brief Writes the next argument the way a specifier says.
       * @param specifier The specifier.
       * @param arguments The arguments; moves past the one written.
       * @return `false` if the conversion is not supported. Nothing is written
       *         or taken from `arguments` then.
       */
      [[nodiscard]] bool PutArgument(
        const FormatSpecifier& specifier,
        VariableArguments& arguments
      );
  };
}
