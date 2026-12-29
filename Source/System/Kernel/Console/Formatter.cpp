/**
 * @file System/Kernel/Console/Formatter.cpp
 * @brief Implements @ref Kernel::Formatter, which turns a format string and
 *        its arguments into text.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/Formatter.hpp>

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
  }

  void Formatter::Format(const char* format, ...) {
    VariableArguments arguments;

    VA_START(arguments, format);
    FormatArguments(format, arguments);
    VA_END(arguments);
  }

  void Formatter::FormatArguments(
    const char* format,
    VariableArguments& arguments
  ) {
    for (; *format != '\0'; ++format) {
      if (*format != '%') {
        Sink.Put(*format);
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

  void Formatter::PutRepeated(char character, Size count) {
    for (; count > 0; --count) {
      Sink.Put(character);
    }
  }

  void Formatter::PutString(const char* text) {
    for (; *text != '\0'; ++text) {
      Sink.Put(*text);
    }
  }

  void Formatter::PutPadded(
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

  void Formatter::PutDecimal(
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

  void Formatter::PutHexadecimal(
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

  Int64 Formatter::TakeSigned(VariableArguments& arguments, NumberType type) {
    switch (type) {
      case NumberType::Long: {
        return VA_ARG(arguments, long);
      }

      case NumberType::LongLong: {
        return VA_ARG(arguments, long long);
      }

      case NumberType::PointerSized: {
        return VA_ARG(arguments, Offset);
      }

      case NumberType::Bits64: {
        return VA_ARG(arguments, Int64);
      }

      default: {
        return VA_ARG(arguments, int);
      }
    }
  }

  UInt64 Formatter::TakeUnsigned(
    VariableArguments& arguments,
    NumberType type
  ) {
    switch (type) {
      case NumberType::Long: {
        return VA_ARG(arguments, unsigned long);
      }

      case NumberType::LongLong: {
        return VA_ARG(arguments, unsigned long long);
      }

      case NumberType::PointerSized: {
        return VA_ARG(arguments, Size);
      }

      case NumberType::Bits64: {
        return VA_ARG(arguments, UInt64);
      }

      default: {
        return VA_ARG(arguments, unsigned int);
      }
    }
  }

  const char* Formatter::ParseSpecifier(
    const char* text,
    FormatSpecifier& specifier
  ) {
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

  bool Formatter::PutArgument(
    const FormatSpecifier& specifier,
    VariableArguments& arguments
  ) {
    switch (specifier.Conversion) {
      case '%': {
        Sink.Put('%');

        return true;
      }

      case 'c': {
        char text[2] = {
          static_cast<char>(VA_ARG(arguments, int)),
          '\0'
        };

        PutPadded(specifier, "", text);

        return true;
      }

      case 's': {
        const char* text = VA_ARG(arguments, const char*);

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
        const void* pointer = VA_ARG(arguments, const void*);

        PutHexadecimal(
          specifier,
          "0x",
          reinterpret_cast<UIntPtr>(pointer),
          PointerDigits,
          UppercaseDigits
        );

        return true;
      }

      default: {
        return false;
      }
    }
  }
}
