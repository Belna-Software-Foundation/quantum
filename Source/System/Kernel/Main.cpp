/**
 * @file System/Kernel/Main.cpp
 * @brief The kernel's C++ entry point.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Types.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The value a Multiboot2 bootloader leaves in `EAX` when it enters
     *        the kernel.
     */
    constexpr UInt32 Multiboot2BootloaderMagic = 0x36D7'6289;
  }

  /**
   * @brief The kernel's C++ entry point, called by the arch entry code.
   * @details Brings up the serial console, prints a banner, warns if the
   *          bootloader magic is not the Multiboot2 one, then halts this
   *          processor forever.
   * @param bootloaderMagic The magic value the bootloader passed in `EAX`.
   * @param bootInformation The physical address of the Multiboot2 boot
   *        information structure (not used yet).
   */
  extern "C" [[noreturn]] void Main(
    UInt32 bootloaderMagic,
    [[maybe_unused]] UIntPtr bootInformation
  ) {
    Arch::InitializeSerial();
    Arch::WriteSerial("Quantum\n");

    if (bootloaderMagic != Multiboot2BootloaderMagic) {
      Arch::WriteSerial("Not started by a Multiboot2 bootloader.\n");
    }

    Arch::HaltForever();
  }
}
