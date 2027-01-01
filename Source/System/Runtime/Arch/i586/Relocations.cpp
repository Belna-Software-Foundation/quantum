/**
 * @file System/Runtime/Arch/i586/Relocations.cpp
 * @brief Implements the step that makes a program work at the address it was
 *        loaded at, for i586.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Macros.hpp>
#include <Relocations.hpp>
#include <Types.hpp>

namespace Runtime::Detail {
  namespace {
    /**
     * @brief An entry in the linker's list of places to correct.
     */
    struct Relocation {
        /**
         * @brief Where the place is, if the program were at address 0.
         */
        UInt32 Offset;

        /**
         * @brief How to correct it, in the lowest 8 bits.
         */
        UInt32 Information;
    };

    /**
     * @brief The only way there is in a program without shared libraries: to
     *        add the address the program was loaded at.
     */
    constexpr UInt32 RelativeRelocation = 8;
  }

  // These are hidden so that the compiler computes their addresses from the
  // address of the code, and does not look them up in data that is not
  // corrected yet.
  extern "C" {
    /**
     * @brief The first byte of the program, from the linker.
     */
    [[gnu::visibility("hidden")]] extern char __ehdr_start[];

    /**
     * @brief The list of places to correct, from the linker script.
     */
    [[gnu::visibility("hidden")]] extern const Relocation RelocationsStart[];

    /**
     * @brief One past the last entry of the list, from the linker script.
     */
    [[gnu::visibility("hidden")]] extern const Relocation RelocationsEnd[];
  }

  void ApplyRelocations() {
    for (
      const Relocation* relocation = RelocationsStart;
      relocation != RelocationsEnd;
      ++relocation
    ) {
      if ((relocation->Information & 0xFF) != RelativeRelocation) {
        Q_TRAP();
      } else {
        auto* place =
          reinterpret_cast<UInt32*>(__ehdr_start + relocation->Offset);

        *place += reinterpret_cast<UInt32>(__ehdr_start);
      }
    }
  }
}
