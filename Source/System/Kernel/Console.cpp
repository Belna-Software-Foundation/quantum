/**
 * @file System/Kernel/Console.cpp
 * @brief Implements the kernel console: formats messages and hands them
 *        to the @ref Kernel::OutputBuffer.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console.hpp>
#include <OutputBuffer.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The most digits a number can have: 2^64 - 1 in decimal.
     */
    constexpr Size MaximumDigits = 20;

    /**
     * @brief The digits of a pointer in hexadecimal.
     */
    constexpr Size PointerDigits = sizeof(UIntPtr) * 2;

    /**
     * @brief The digits of `%x`.
     */
    constexpr const char* LowercaseDigits = "0123456789abcdef";

    /**
     * @brief The digits of every other number.
     */
    constexpr const char* UppercaseDigits = "0123456789ABCDEF";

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
     * @brief The arguments after a format string that are still to be written.
     * @details A struct, so that functions can take it by reference and leave
     *          it at the next argument on every architecture.
     */
    struct FormatArguments {
      /**
       * @brief The compiler's record of where the next argument is.
       */
      __builtin_va_list List;
    };

    /**
     * @brief Holds the console's messages and sinks.
     * @details
     *   Constant initialized: no constructor runs for globals. The helpers
     *   below all add to the message that is being written to it.
     */
    OutputBuffer ConsoleOutput;

    /**
     * @brief Writes a character a number of times.
     * @param character The character.
     * @param count How many times to write it.
     */
    void PutRepeated(char character, Size count) {
      for (; count > 0; --count) {
        ConsoleOutput.Append(character);
      }
    }

    /**
     * @brief Writes a null-terminated string.
     * @param text The string.
     */
    void PutString(const char* text) {
      for (; *text != '\0'; ++text) {
        ConsoleOutput.Append(*text);
      }
    }

    /**
     * @brief Returns the length of a null-terminated string.
     * @param text The string.
     * @return The number of characters before the null.
     */
    Size GetLength(const char* text) {
      Size length = 0;

      while (text[length] != '\0') {
        ++length;
      }

      return length;
    }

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
    ) {
      Size length = GetLength(prefix) + GetLength(text);
      Size padding = specifier.Width > length ? specifier.Width - length : 0;

      if (specifier.AlignLeft) {
        PutString(prefix);
        PutString(text);
        PutRepeated(' ', padding);
      } else if (specifier.PadWithZeros) {
        PutString(prefix);
        PutRepeated('0', padding);
        PutString(text);
      } else {
        PutRepeated(' ', padding);
        PutString(prefix);
        PutString(text);
      }
    }

    /**
     * @brief Divides a number by 10.
     * @details Divides 16 bits at a time, as in long division on paper. A
     *          plain 64-bit division can compile to a call into the compiler's
     *          runtime library on 32-bit processors, which the kernel lacks.
     * @param value The number; becomes the quotient.
     * @return The remainder.
     */
    UInt32 DivideByTen(UInt64& value) {
      UInt64 quotient = 0;
      UInt32 remainder = 0;

      for (UInt32 shift = 64; shift > 0; shift -= 16) {
        UInt32 digit = static_cast<UInt32>(value >> (shift - 16)) & 0xFFFF;
        UInt32 part = (remainder << 16) | digit;

        quotient = (quotient << 16) | (part / 10);
        remainder = part % 10;
      }

      value = quotient;

      return remainder;
    }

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
    ) {
      char digits[MaximumDigits + 1];
      Size start = MaximumDigits;

      digits[start] = '\0';

      do {
        digits[--start] = static_cast<char>('0' + DivideByTen(value));
      } while (value != 0);

      PutPadded(specifier, prefix, &digits[start]);
    }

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
    ) {
      char digits[MaximumDigits + 1];
      Size start = MaximumDigits;

      digits[start] = '\0';

      while (value != 0 || MaximumDigits - start < minimumDigits) {
        digits[--start] = digitCharacters[value & 0xF];
        value >>= 4;
      }

      PutPadded(specifier, prefix, &digits[start]);
    }

    /**
     * @brief Takes the next argument as a signed number.
     * @param arguments The arguments.
     * @param type The argument's type.
     * @return The number.
     */
    Int64 TakeSigned(FormatArguments& arguments, NumberType type) {
      switch (type) {
        case NumberType::Long:
          return __builtin_va_arg(arguments.List, long);

        case NumberType::LongLong:
          return __builtin_va_arg(arguments.List, long long);

        case NumberType::PointerSized:
          return __builtin_va_arg(arguments.List, Offset);

        case NumberType::Bits64:
          return __builtin_va_arg(arguments.List, Int64);

        default:
          return __builtin_va_arg(arguments.List, int);
      }
    }

    /**
     * @brief Takes the next argument as an unsigned number.
     * @param arguments The arguments.
     * @param type The argument's type.
     * @return The number.
     */
    UInt64 TakeUnsigned(FormatArguments& arguments, NumberType type) {
      switch (type) {
        case NumberType::Long:
          return __builtin_va_arg(arguments.List, unsigned long);

        case NumberType::LongLong:
          return __builtin_va_arg(arguments.List, unsigned long long);

        case NumberType::PointerSized:
          return __builtin_va_arg(arguments.List, Size);

        case NumberType::Bits64:
          return __builtin_va_arg(arguments.List, UInt64);

        default:
          return __builtin_va_arg(arguments.List, unsigned int);
      }
    }

    /**
     * @brief Parses a specifier.
     * @param text The format string, right after the `%`.
     * @param specifier Receives the specifier. Its conversion is whatever
     *                  character is there, supported or not.
     * @return The conversion's place in the format string.
     */
    const char* ParseSpecifier(const char* text, FormatSpecifier& specifier) {
      for (; *text == '-' || *text == '0'; ++text) {
        if (*text == '-') {
          specifier.AlignLeft = true;
        } else {
          specifier.PadWithZeros = true;
        }
      }

      for (; *text >= '0' && *text <= '9'; ++text) {
        specifier.Width = specifier.Width * 10 + static_cast<Size>(*text - '0');
      }

      if (text[0] == 'l' && text[1] == 'l') {
        specifier.Type = NumberType::LongLong;
        text += 2;
      } else if (*text == 'l') {
        specifier.Type = NumberType::Long;
        ++text;
      } else if (*text == 'z') {
        specifier.Type = NumberType::PointerSized;
        ++text;
      } else if (*text == 'j') {
        specifier.Type = NumberType::Bits64;
        ++text;
      }

      specifier.Conversion = *text;

      return text;
    }

    /**
     * @brief Writes the next argument the way a specifier says.
     * @param specifier The specifier.
     * @param arguments The arguments; moves past the one written.
     * @return `false` if the conversion is not supported. Nothing is written
     *         or taken from `arguments` then.
     */
    bool PutArgument(
      const FormatSpecifier& specifier,
      FormatArguments& arguments
    ) {
      switch (specifier.Conversion) {
        case '%': {
          ConsoleOutput.Append('%');

          return true;
        }

        case 'c': {
          char text[2] = {
            static_cast<char>(__builtin_va_arg(arguments.List, int)),
            '\0'
          };

          PutPadded(specifier, "", text);

          return true;
        }

        case 's': {
          const char* text = __builtin_va_arg(arguments.List, const char*);

          PutPadded(specifier, "", text != nullptr ? text : "(null)");

          return true;
        }

        case 'd':
        case 'i': {
          Int64 value = TakeSigned(arguments, specifier.Type);
          UInt64 magnitude = static_cast<UInt64>(value);

          // Negated as unsigned: the lowest number has no positive counterpart.
          if (value < 0) {
            magnitude = 0 - magnitude;
          }

          PutDecimal(specifier, value < 0 ? "-" : "", magnitude);

          return true;
        }

        case 'u': {
          PutDecimal(specifier, "", TakeUnsigned(arguments, specifier.Type));

          return true;
        }

        case 'x':
        case 'X': {
          PutHexadecimal(
            specifier,
            "",
            TakeUnsigned(arguments, specifier.Type),
            1,
            specifier.Conversion == 'x' ? LowercaseDigits : UppercaseDigits
          );

          return true;
        }

        case 'p': {
          const void* pointer = __builtin_va_arg(arguments.List, const void*);

          PutHexadecimal(
            specifier,
            "0x",
            reinterpret_cast<UIntPtr>(pointer),
            PointerDigits,
            UppercaseDigits
          );

          return true;
        }

        default:
          return false;
      }
    }

    /**
     * @brief Writes a format string with its specifiers replaced.
     * @param format The format string.
     * @param arguments The arguments for its specifiers.
     */
    void PutFormatted(const char* format, FormatArguments& arguments) {
      for (; *format != '\0'; ++format) {
        if (*format != '%') {
          ConsoleOutput.Append(*format);
        } else {
          FormatSpecifier specifier;
          const char* conversion = ParseSpecifier(format + 1, specifier);

          if (PutArgument(specifier, arguments)) {
            format = conversion;
          } else {
            // The size of its argument is unknown, so the ones after it can't
            // be found either.
            PutString(format);

            break;
          }
        }
      }
    }

    /**
     * @brief Writes a note about lost messages, if there are any.
     * @param lost The number of messages lost.
     */
    void ReportLostMessages(Size lost) {
      while (lost > 0) {
        ConsoleOutput.BeginMessage();
        PutString("Console: messages lost: ");
        PutDecimal(FormatSpecifier {}, "", lost);
        ConsoleOutput.Append('\n');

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

  void Print(const char* format, ...) {
    FormatArguments arguments;

    __builtin_va_start(arguments.List, format);
    ConsoleOutput.BeginMessage();
    PutFormatted(format, arguments);
    ReportLostMessages(ConsoleOutput.EndMessage());
    __builtin_va_end(arguments.List);
  }

  void PrintLine(const char* format, ...) {
    FormatArguments arguments;

    __builtin_va_start(arguments.List, format);
    ConsoleOutput.BeginMessage();
    PutFormatted(format, arguments);
    ConsoleOutput.Append('\n');
    ReportLostMessages(ConsoleOutput.EndMessage());
    __builtin_va_end(arguments.List);
  }

  void PrintLine() {
    Put('\n');
  }
}
