#pragma once

namespace Kernel::Arch::x86 {
  /// Brings up COM1 at 38400 baud, 8N1, polled (no interrupts).
  void InitializeSerial();

  void WriteSerialCharacter(char character);

  /// Writes a null-terminated string.
  void WriteSerial(const char* text);
}
