/**
 * @file System/Kernel/Arch/x86/PortIO.hpp
 * @brief Implements x86 I/O port access.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Macros.hpp>
#include <Base/Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief Access to the processor's I/O ports.
   */
  class PortIO {
    public:
      /**
       * @brief Writes a byte to an I/O port (`OUT`).
       * @param port The port number.
       * @param value The byte to write.
       */
      Q_ALWAYS_INLINE static void WriteByte(UInt16 port, UInt8 value) {
        asm volatile("out %1, %0" : : "a"(value), "Nd"(port) : "memory");
      }

      /**
       * @brief Reads a byte from an I/O port (`IN`).
       * @param port The port number.
       * @return The byte read.
       */
      Q_ALWAYS_INLINE static UInt8 ReadByte(UInt16 port) {
        UInt8 value;

        asm volatile("in %0, %1" : "=a"(value) : "Nd"(port) : "memory");

        return value;
      }
  };
}
