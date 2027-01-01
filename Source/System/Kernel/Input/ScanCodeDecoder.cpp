/**
 * @file System/Kernel/Input/ScanCodeDecoder.cpp
 * @brief Implements the decoder that turns scan codes into keys.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Input/ScanCodeDecoder.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The byte before the code of a key the first PC keyboards did not
     *        have.
     */
    constexpr UInt8 ExtendedPrefix = 0xE0;

    /**
     * @brief The byte the Pause key's sequence starts with.
     */
    constexpr UInt8 PausePrefix = 0xE1;

    /**
     * @brief The bytes of the Pause key's sequence after its first.
     */
    constexpr UInt8 PauseByteCount = 2;

    /**
     * @brief The bit that is set when a key is released.
     */
    constexpr UInt8 ReleasedBit = 0x80;

    /**
     * @brief The keys by code.
     */
    constexpr Key Keys[] = {
      // From 0x00.
      Key::None, Key::Escape, Key::Digit1, Key::Digit2, Key::Digit3,
      Key::Digit4, Key::Digit5, Key::Digit6, Key::Digit7, Key::Digit8,
      Key::Digit9, Key::Digit0, Key::Minus, Key::Equals, Key::Backspace,

      // From 0x0F.
      Key::Tab, Key::Q, Key::W, Key::E, Key::R, Key::T, Key::Y, Key::U, Key::I,
      Key::O, Key::P, Key::LeftBracket, Key::RightBracket, Key::Enter,

      // From 0x1D.
      Key::LeftControl, Key::A, Key::S, Key::D, Key::F, Key::G, Key::H, Key::J,
      Key::K, Key::L, Key::Semicolon, Key::Apostrophe, Key::Grave,

      // From 0x2A.
      Key::LeftShift, Key::Backslash, Key::Z, Key::X, Key::C, Key::V, Key::B,
      Key::N, Key::M, Key::Comma, Key::Period, Key::Slash, Key::RightShift,

      // From 0x37.
      Key::KeypadMultiply, Key::LeftAlt, Key::Space, Key::CapsLock,

      // From 0x3B.
      Key::F1, Key::F2, Key::F3, Key::F4, Key::F5, Key::F6, Key::F7, Key::F8,
      Key::F9, Key::F10,

      // From 0x45.
      Key::NumLock, Key::ScrollLock,

      // From 0x47.
      Key::Keypad7, Key::Keypad8, Key::Keypad9, Key::KeypadMinus, Key::Keypad4,
      Key::Keypad5, Key::Keypad6, Key::KeypadPlus, Key::Keypad1, Key::Keypad2,
      Key::Keypad3, Key::Keypad0, Key::KeypadPeriod,

      // From 0x54.
      Key::PrintScreen, Key::None, Key::None, Key::F11, Key::F12
    };

    /**
     * @brief The number of codes in @ref Keys.
     */
    constexpr Size PlainCodeCount = sizeof(Keys) / sizeof(Keys[0]);

    static_assert(PlainCodeCount == 0x59, "F12, the last key, has code 0x58");

    /**
     * @brief The code of a key after @ref ExtendedPrefix.
     */
    struct ExtendedCode {
        /**
         * @brief The code.
         */
        UInt8 Code;

        /**
         * @brief The key.
         */
        Key Meaning;
    };

    /**
     * @brief The keys with codes after @ref ExtendedPrefix.
     * @details
     *   Not in here, and so left out: the Shift codes (`0x2A` and `0x36`) that
     *   keyboards put around some of these keys. Nobody touched Shift then.
     */
    constexpr ExtendedCode ExtendedCodes[] = {
      {0x1C, Key::KeypadEnter},
      {0x1D, Key::RightControl},
      {0x35, Key::KeypadDivide},
      {0x37, Key::PrintScreen},
      {0x38, Key::RightAlt},
      {0x46, Key::Pause},
      {0x47, Key::Home},
      {0x48, Key::Up},
      {0x49, Key::PageUp},
      {0x4B, Key::Left},
      {0x4D, Key::Right},
      {0x4F, Key::End},
      {0x50, Key::Down},
      {0x51, Key::PageDown},
      {0x52, Key::Insert},
      {0x53, Key::Delete},
      {0x5B, Key::LeftSuper},
      {0x5C, Key::RightSuper},
      {0x5D, Key::Menu}
    };

    /**
     * @brief Finds the key with a code after @ref ExtendedPrefix.
     * @param code The code, without @ref ReleasedBit.
     * @return The key, or @ref Key::None.
     */
    Key FindExtendedKey(UInt8 code) {
      for (const ExtendedCode& extended : ExtendedCodes) {
        if (extended.Code == code) {
          return extended.Meaning;
        }
      }

      return Key::None;
    }
  }

  KeyMovement ScanCodeDecoder::Decode(UInt8 scanCode) {
    KeyMovement movement;
    UInt8 code = scanCode & static_cast<UInt8>(~ReleasedBit);

    movement.IsPressed = (scanCode & ReleasedBit) == 0;

    if (PauseBytesLeft > 0) {
      --PauseBytesLeft;

      if (PauseBytesLeft == 0) {
        movement.Code = Key::Pause;
      }
    } else if (scanCode == PausePrefix) {
      PauseBytesLeft = PauseByteCount;
      IsExtended = false;
    } else if (scanCode == ExtendedPrefix) {
      IsExtended = true;
    } else if (IsExtended) {
      IsExtended = false;
      movement.Code = FindExtendedKey(code);
    } else if (code < PlainCodeCount) {
      movement.Code = Keys[code];
    }

    return movement;
  }
}
