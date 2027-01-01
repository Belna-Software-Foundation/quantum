/**
 * @file System/Kernel/Arch/x86/Console/VGADevice.cpp
 * @brief Implements the screen: a VGA display in text mode.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/Console/VGADevice.hpp>
#include <Arch/x86/Memory/PhysicalMemory.hpp>
#include <Arch/x86/PortIO.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief Where the cells of the color text modes are in physical memory.
     */
    constexpr PhysicalAddress TextMemory {0xB8000};

    /**
     * @brief The port that selects a register of the display controller.
     */
    constexpr UInt16 RegisterSelectPort = 0x3D4;

    /**
     * @brief The port that accesses the selected register.
     */
    constexpr UInt16 RegisterDataPort = 0x3D5;

    /**
     * @brief The register of the cursor's first pixel line; bit 5 hides it.
     */
    constexpr UInt8 CursorStartRegister = 0x0A;

    /**
     * @brief The register of the cursor's last pixel line.
     */
    constexpr UInt8 CursorEndRegister = 0x0B;

    /**
     * @brief The register of the first cell shown, high byte.
     */
    constexpr UInt8 StartHighRegister = 0x0C;

    /**
     * @brief The register of the first cell shown, low byte.
     */
    constexpr UInt8 StartLowRegister = 0x0D;

    /**
     * @brief The register of the cell the cursor is on, high byte.
     */
    constexpr UInt8 CursorHighRegister = 0x0E;

    /**
     * @brief The register of the cell the cursor is on, low byte.
     */
    constexpr UInt8 CursorLowRegister = 0x0F;

    /**
     * @brief The first pixel line of an underline cursor.
     */
    constexpr UInt8 UnderlineStart = 13;

    /**
     * @brief The last pixel line of an underline cursor.
     */
    constexpr UInt8 UnderlineEnd = 14;

    /**
     * @brief Writes a register of the display controller.
     * @param index The register.
     * @param value The value.
     */
    void WriteRegister(UInt8 index, UInt8 value) {
      PortIO::WriteByte(RegisterSelectPort, index);
      PortIO::WriteByte(RegisterDataPort, value);
    }
  }

  Result<void> VGADevice::Initialize() {
    Screen.Initialize(
      PhysicalMemory::ToVirtual(TextMemory).ToPointer<volatile UInt16>()
    );

    WriteRegister(StartHighRegister, 0);
    WriteRegister(StartLowRegister, 0);
    WriteRegister(CursorStartRegister, UnderlineStart);
    WriteRegister(CursorEndRegister, UnderlineEnd);
    ShowCursor();

    return Result<void>::Success();
  }

  void VGADevice::Put(char character) {
    Screen.Put(character);
    ShowCursor();
  }

  void VGADevice::ShowCursor() const {
    Size cursor = Screen.GetCursor();

    WriteRegister(CursorHighRegister, static_cast<UInt8>(cursor >> 8));
    WriteRegister(CursorLowRegister, static_cast<UInt8>(cursor & 0xFF));
  }
}
