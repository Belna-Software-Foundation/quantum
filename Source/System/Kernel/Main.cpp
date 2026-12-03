#include <Arch.hpp>
#include <Types.hpp>

namespace Kernel {
  namespace {
    constexpr UInt32 Multiboot2BootloaderMagic = 0x36D7'6289;
  }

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
