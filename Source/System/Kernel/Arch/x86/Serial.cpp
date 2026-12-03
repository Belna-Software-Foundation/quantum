#include <Arch/x86/Serial.hpp>

#include <Arch/x86/PortInputOutput.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    constexpr UInt16 Com1Base = 0x3F8;

    constexpr UInt16 DataRegister = 0;
    constexpr UInt16 InterruptEnableRegister = 1;
    constexpr UInt16 DivisorLowRegister = 0;
    constexpr UInt16 DivisorHighRegister = 1;
    constexpr UInt16 FifoControlRegister = 2;
    constexpr UInt16 LineControlRegister = 3;
    constexpr UInt16 ModemControlRegister = 4;
    constexpr UInt16 LineStatusRegister = 5;

    constexpr UInt8 LineStatusTransmitterEmpty = 1 << 5;
  }

  void InitializeSerial() {
    WritePortByte(Com1Base + InterruptEnableRegister, 0x00);
    WritePortByte(Com1Base + LineControlRegister, 0x80);
    WritePortByte(Com1Base + DivisorLowRegister, 0x03);
    WritePortByte(Com1Base + DivisorHighRegister, 0x00);
    WritePortByte(Com1Base + LineControlRegister, 0x03);
    WritePortByte(Com1Base + FifoControlRegister, 0xC7);
    WritePortByte(Com1Base + ModemControlRegister, 0x03);
  }

  void WriteSerialCharacter(char character) {
    while ((ReadPortByte(Com1Base + LineStatusRegister) &
            LineStatusTransmitterEmpty) == 0) {}

    WritePortByte(Com1Base + DataRegister, static_cast<UInt8>(character));
  }

  void WriteSerial(const char* text) {
    for (; *text != '\0'; ++text) {
      if (*text == '\n') {
        WriteSerialCharacter('\r');
      }

      WriteSerialCharacter(*text);
    }
  }
}
