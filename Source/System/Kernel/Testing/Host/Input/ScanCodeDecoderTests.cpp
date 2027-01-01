/**
 * @file System/Kernel/Testing/Host/Input/ScanCodeDecoderTests.cpp
 * @brief Implements tests for the @ref Kernel::ScanCodeDecoder.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <initializer_list>
#include <set>

#include <Input/ScanCodeDecoder.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief Decodes a sequence of bytes, of which only the last completes a key.
   * @param decoder The decoder.
   * @param scanCodes The bytes.
   * @return What the last one gives.
   */
  KeyMovement DecodeAll(
    ScanCodeDecoder& decoder,
    std::initializer_list<UInt8> scanCodes
  ) {
    KeyMovement movement;

    for (UInt8 scanCode : scanCodes) {
      Expect(movement.Code == Key::None);

      movement = decoder.Decode(scanCode);
    }

    return movement;
  }

  /**
   * @brief Tells whether a movement is a certain key, pressed or released.
   * @param movement The movement.
   * @param key The key.
   * @param isPressed Whether it was pressed.
   * @return `true` if the movement is that.
   */
  bool Is(const KeyMovement& movement, Key key, bool isPressed) {
    return movement.Code == key && movement.IsPressed == isPressed;
  }
}

TEST(ScanCodeDecoderDecodesPlainKeys) {
  ScanCodeDecoder decoder;

  Expect(Is(decoder.Decode(0x01), Key::Escape, true));
  Expect(Is(decoder.Decode(0x1E), Key::A, true));
  Expect(Is(decoder.Decode(0x9E), Key::A, false));
  Expect(Is(decoder.Decode(0x0B), Key::Digit0, true));
  Expect(Is(decoder.Decode(0x1C), Key::Enter, true));
  Expect(Is(decoder.Decode(0x39), Key::Space, true));
  Expect(Is(decoder.Decode(0x48), Key::Keypad8, true));
  Expect(Is(decoder.Decode(0xD8), Key::F12, false));
}

TEST(ScanCodeDecoderDecodesExtendedKeys) {
  ScanCodeDecoder decoder;

  Expect(Is(DecodeAll(decoder, {0xE0, 0x48}), Key::Up, true));
  Expect(Is(DecodeAll(decoder, {0xE0, 0xC8}), Key::Up, false));
  Expect(Is(DecodeAll(decoder, {0xE0, 0x1D}), Key::RightControl, true));
  Expect(Is(decoder.Decode(0x1D), Key::LeftControl, true));
}

TEST(ScanCodeDecoderLeavesOutTheShiftsAroundExtendedKeys) {
  ScanCodeDecoder decoder;

  Expect(
    Is(DecodeAll(decoder, {0xE0, 0x2A, 0xE0, 0x37}), Key::PrintScreen, true)
  );
  Expect(
    Is(DecodeAll(decoder, {0xE0, 0xB7}), Key::PrintScreen, false)
  );
  Expect(DecodeAll(decoder, {0xE0, 0xAA}).Code == Key::None);
}

TEST(ScanCodeDecoderDecodesThePauseKey) {
  ScanCodeDecoder decoder;

  Expect(Is(DecodeAll(decoder, {0xE1, 0x1D, 0x45}), Key::Pause, true));
  Expect(Is(DecodeAll(decoder, {0xE1, 0x9D, 0xC5}), Key::Pause, false));
  Expect(Is(decoder.Decode(0x45), Key::NumLock, true));
}

TEST(ScanCodeDecoderLeavesOutUnknownCodes) {
  ScanCodeDecoder decoder;

  for (UInt8 scanCode : {0x00, 0x55, 0x59, 0x7F, 0xFA, 0xFF}) {
    Expect(decoder.Decode(scanCode).Code == Key::None);
  }

  Expect(DecodeAll(decoder, {0xE0, 0x01}).Code == Key::None);
  Expect(Is(decoder.Decode(0x1E), Key::A, true));
}

TEST(ScanCodeDecoderReachesEveryKey) {
  ScanCodeDecoder decoder;
  std::set<Key> keys;

  for (int code = 0; code < 0x80; ++code) {
    keys.insert(decoder.Decode(static_cast<UInt8>(code)).Code);
    static_cast<void>(decoder.Decode(0xE0));
    keys.insert(decoder.Decode(static_cast<UInt8>(code)).Code);
  }

  Expect(keys.size() == KeyCount);
}
