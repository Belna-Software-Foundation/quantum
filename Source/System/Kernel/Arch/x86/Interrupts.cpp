/**
 * @file System/Kernel/Arch/x86/Interrupts.cpp
 * @brief Implements the interrupt controller: the two cascaded 8259 PICs.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/CPU.hpp>
#include <Arch/x86/HardwareInterrupts.hpp>
#include <Arch/x86/Interrupts.hpp>
#include <Arch/x86/PortIO.hpp>
#include <Interrupts/Interrupts.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The primary PIC's command port.
     */
    constexpr UInt16 PrimaryCommandPort = 0x20;

    /**
     * @brief The primary PIC's data port.
     */
    constexpr UInt16 PrimaryDataPort = 0x21;

    /**
     * @brief The secondary PIC's command port.
     */
    constexpr UInt16 SecondaryCommandPort = 0xA0;

    /**
     * @brief The secondary PIC's data port.
     */
    constexpr UInt16 SecondaryDataPort = 0xA1;

    /**
     * @brief A port nothing uses; writing to it waits about 1 µs.
     */
    constexpr UInt16 DelayPort = 0x80;

    /**
     * @brief ICW1: start initialization, an ICW4 follows.
     */
    constexpr UInt8 InitializeWithFourthWord = 0x11;

    /**
     * @brief ICW3 for the primary: the secondary is on line 2.
     */
    constexpr UInt8 SecondaryOnLineTwo = 1 << 2;

    /**
     * @brief ICW3 for the secondary: its cascade identity.
     */
    constexpr UInt8 CascadeIdentity = 2;

    /**
     * @brief ICW4: 8086 mode.
     */
    constexpr UInt8 Mode8086 = 0x01;

    /**
     * @brief OCW2: end of interrupt.
     */
    constexpr UInt8 EndOfInterrupt = 0x20;

    /**
     * @brief OCW3: the next command port read returns the ISR.
     */
    constexpr UInt8 ReadInService = 0x0B;

    /**
     * @brief The primary's line the secondary is cascaded on.
     */
    constexpr UInt32 CascadeLine = 2;

    /**
     * @brief The number of lines on each PIC.
     */
    constexpr UInt32 LinesPerController = 8;

    /**
     * @brief The lines currently masked, the primary's in the low byte.
     * @details Starts with everything masked but the cascade.
     */
    UInt16 MaskedLines = 0xFFFF & ~(1 << CascadeLine);

    /**
     * @brief The number of spurious interrupts ignored.
     */
    Size SpuriousInterrupts = 0;

    /**
     * @brief Writes a byte to a PIC and gives it time to take it.
     * @param port The port.
     * @param value The byte.
     */
    void WriteController(UInt16 port, UInt8 value) {
      PortIO::WriteByte(port, value);
      PortIO::WriteByte(DelayPort, 0);
    }

    /**
     * @brief Writes @ref MaskedLines to both PICs.
     */
    void WriteMasks() {
      PortIO::WriteByte(PrimaryDataPort, static_cast<UInt8>(MaskedLines));
      PortIO::WriteByte(
        SecondaryDataPort,
        static_cast<UInt8>(MaskedLines >> 8)
      );
    }

    /**
     * @brief Sets or clears a line's mask bit.
     * @details Panics if the line does not exist.
     * @param line The line.
     * @param masked Whether to mask it.
     */
    void SetLineMasked(UInt32 line, bool masked) {
      if (line >= InterruptLineCount) {
        Panic("Interrupts: no such interrupt line");
      } else {
        bool wereEnabled = SaveAndDisableInterrupts();
        UInt16 bit = static_cast<UInt16>(1 << line);

        MaskedLines = masked
          ? static_cast<UInt16>(MaskedLines | bit)
          : static_cast<UInt16>(MaskedLines & ~bit);

        WriteMasks();
        RestoreInterrupts(wereEnabled);
      }
    }

    /**
     * @brief Tells whether a line's interrupt is really in service.
     * @details The PICs raise line 7 or 15 without setting its in-service
     *          bit when a request goes away before it is acknowledged.
     * @param line The line, 7 or 15.
     * @return `true` if the in-service bit is set.
     */
    bool IsInService(UInt32 line) {
      UInt16 port = line < LinesPerController
        ? PrimaryCommandPort
        : SecondaryCommandPort;

      PortIO::WriteByte(port, ReadInService);

      UInt8 inService = PortIO::ReadByte(port);

      return (inService & (1 << (line % LinesPerController))) != 0;
    }
  }

  void InitializeInterrupts() {
    WriteController(PrimaryCommandPort, InitializeWithFourthWord);
    WriteController(SecondaryCommandPort, InitializeWithFourthWord);
    WriteController(PrimaryDataPort, FirstInterruptLineVector);
    WriteController(
      SecondaryDataPort,
      FirstInterruptLineVector + LinesPerController
    );
    WriteController(PrimaryDataPort, SecondaryOnLineTwo);
    WriteController(SecondaryDataPort, CascadeIdentity);
    WriteController(PrimaryDataPort, Mode8086);
    WriteController(SecondaryDataPort, Mode8086);
    WriteMasks();
  }

  void MaskInterrupt(UInt32 line) {
    SetLineMasked(line, true);
  }

  void UnmaskInterrupt(UInt32 line) {
    SetLineMasked(line, false);
  }

  void HandleHardwareInterrupt(UInt32 line) {
    bool spurious = (line == 7 || line == 15) && !IsInService(line);

    if (spurious) {
      ++SpuriousInterrupts;

      // The primary did see a real request from the secondary on line 2.
      if (line == 15) {
        PortIO::WriteByte(PrimaryCommandPort, EndOfInterrupt);
      }
    } else {
      HandleInterruptLine(line);

      if (line >= LinesPerController) {
        PortIO::WriteByte(SecondaryCommandPort, EndOfInterrupt);
      }

      PortIO::WriteByte(PrimaryCommandPort, EndOfInterrupt);
    }
  }

  Size GetSpuriousInterruptCount() {
    return SpuriousInterrupts;
  }
}
