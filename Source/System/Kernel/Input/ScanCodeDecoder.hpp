/**
 * @file System/Kernel/Input/ScanCodeDecoder.hpp
 * @brief Declares the decoder that turns scan codes into keys.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/KeyEvent.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Turns the bytes a keyboard sends, scan codes of set 1, into keys.
   * @details
   *   A key sends its code when it is pressed, and again and again while it is
   *   held, and the code plus `0x80` when it is released. Keys that the first
   *   PC keyboards did not have send `0xE0` first, and the Pause key sends
   *   `0xE1` and two bytes.
   */
  class ScanCodeDecoder {
    public:
      /**
       * @brief Takes the next byte.
       * @param scanCode The byte.
       * @return
       *   The key that the byte completes, and whether it was pressed. The
       *   other members are not set. The key is @ref Key::None if the byte is
       *   only part of a sequence, or not from a key known here.
       */
      [[nodiscard]] KeyEvent Decode(UInt8 scanCode);

    private:
      /**
       * @brief Whether the last byte was `0xE0`.
       */
      bool IsExtended = false;

      /**
       * @brief The bytes of the Pause key's sequence that are still to come.
       */
      UInt8 PauseBytesLeft = 0;
  };
}
