/**
 * @file System/Kernel/Arch/x86/i586/Exceptions.cpp
 * @brief i586 CPU exception handling: reports the processor state, and hands
 *        page faults to portable code.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/Cpu.hpp>
#include <Arch/x86/Serial.hpp>
#include <Arch/x86/i586/DescriptorTables.hpp>
#include <Arch/x86/i586/Exceptions.hpp>
#include <Console.hpp>
#include <Memory/PageFault.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /** @brief The name of each exception vector, for reports. */
    constexpr const char* ExceptionNames[ExceptionVectorCount] = {
      "divide error (#DE)",
      "debug (#DB)",
      "non-maskable interrupt",
      "breakpoint (#BP)",
      "overflow (#OF)",
      "bound range exceeded (#BR)",
      "invalid opcode (#UD)",
      "device not available (#NM)",
      "double fault (#DF)",
      "coprocessor segment overrun",
      "invalid TSS (#TS)",
      "segment not present (#NP)",
      "stack-segment fault (#SS)",
      "general protection fault (#GP)",
      "page fault (#PF)",
      "reserved",
      "x87 floating-point error (#MF)",
      "alignment check (#AC)",
      "machine check (#MC)",
      "SIMD floating-point exception (#XM)",
      "virtualization exception (#VE)",
      "control protection exception (#CP)",
      "reserved",
      "reserved",
      "reserved",
      "reserved",
      "reserved",
      "reserved",
      "hypervisor injection exception (#HV)",
      "VMM communication exception (#VC)",
      "security exception (#SX)",
      "reserved"
    };

    /** @brief Page fault error code bit: the page was present. */
    constexpr UInt32 PageFaultPresent = 1 << 0;

    /** @brief Page fault error code bit: the access was a write. */
    constexpr UInt32 PageFaultWrite = 1 << 1;

    /** @brief Page fault error code bit: the processor was in ring 3. */
    constexpr UInt32 PageFaultUser = 1 << 2;

    /** @brief Page fault error code bit: an instruction fetch. */
    constexpr UInt32 PageFaultInstructionFetch = 1 << 4;

    /** @brief The value `CheckExceptions()` expects to survive `INT3`. */
    constexpr UInt32 CheckValue = 0x5155'414E;

    /**
     * @brief How many exceptions this processor is handling.
     * @details One processor until SMP bring-up exists.
     */
    UInt32 KExceptionDepth = 0;

    /**
     * @brief Set while `CheckExceptions()` waits for its breakpoint, which
     *        is then taken silently.
     */
    bool KExpectingBreakpoint = false;

    /**
     * @brief Reads `CR2`, the address of the last page fault.
     * @return The address.
     */
    UInt32 ReadFaultAddress() {
      UInt32 address;

      asm volatile("mov %0, cr2" : "=r"(address));

      return address;
    }

    /**
     * @brief Writes one register to the console, as `"  NAME 0x..."`.
     * @param name The register's name.
     * @param value Its value.
     */
    void WriteRegister(const char* name, UInt32 value) {
      WriteSerial("  ");
      WriteSerial(name);
      WriteSerial(" ");
      WriteHex(value);
    }

    /**
     * @brief Writes the general registers to the console, four per line.
     * @param state Any record of them, such as a frame or a task state.
     * @param esp The interrupted code's stack pointer.
     */
    template<typename Registers>
    void WriteGeneralRegisters(const Registers& state, UInt32 esp) {
      WriteRegister("EAX", state.Eax);
      WriteRegister("EBX", state.Ebx);
      WriteRegister("ECX", state.Ecx);
      WriteRegister("EDX", state.Edx);
      WriteSerial("\n");
      WriteRegister("ESI", state.Esi);
      WriteRegister("EDI", state.Edi);
      WriteRegister("EBP", state.Ebp);
      WriteRegister("ESP", esp);
      WriteSerial("\n");
    }

    /**
     * @brief Writes an exception's vector, name and error code.
     * @param vector The vector.
     * @param errorCode The error code.
     */
    void WriteExceptionHeader(UInt32 vector, UInt32 errorCode) {
      WriteSerial("CPU exception ");
      WriteDecimal(vector);
      WriteSerial(": ");
      WriteSerial(ExceptionNames[vector]);
      WriteSerial(", error code ");
      WriteHex(errorCode);
      WriteSerial("\n");
    }

    /**
     * @brief Writes an exception and the interrupted processor state.
     * @param frame The saved registers.
     * @param faultAddress `CR2` as it was on entry.
     */
    void ReportException(const InterruptFrame& frame, UInt32 faultAddress) {
      UInt32 esp = static_cast<UInt32>(
        reinterpret_cast<UIntPtr>(&frame.EFlags + 1)
      );

      WriteExceptionHeader(frame.Vector, frame.ErrorCode);
      WriteRegister("EIP", frame.Eip);
      WriteRegister("CS", frame.Cs);
      WriteRegister("EFLAGS", frame.EFlags);
      WriteSerial("\n");
      WriteGeneralRegisters(frame, esp);

      if (frame.Vector == PageFaultVector) {
        WriteRegister("CR2", faultAddress);
        WriteSerial("\n");
      }
    }

    /**
     * @brief Handles `INT3`: silently during `CheckExceptions()`, otherwise
     *        with a note of where it happened.
     * @param frame The saved registers.
     * @return `true`: execution always resumes after a breakpoint.
     */
    bool HandleBreakpoint(const InterruptFrame& frame) {
      if (KExpectingBreakpoint) {
        KExpectingBreakpoint = false;
      } else {
        WriteSerial("Breakpoint; resuming at ");
        WriteHex(frame.Eip);
        WriteSerial("\n");
      }

      return true;
    }

    /**
     * @brief Decodes a page fault and passes it to `HandlePageFault()`.
     * @param frame The saved registers.
     * @param faultAddress `CR2` as it was on entry.
     * @return `true` if the fault was resolved.
     */
    bool HandlePageFaultException(
      const InterruptFrame& frame,
      UInt32 faultAddress
    ) {
      PageFault fault {
        .Address = VirtualAddress(faultAddress),
        .InstructionAddress = VirtualAddress(frame.Eip),
        .Write = (frame.ErrorCode & PageFaultWrite) != 0,
        .InstructionFetch = (frame.ErrorCode & PageFaultInstructionFetch) != 0,
        .ProtectionViolation = (frame.ErrorCode & PageFaultPresent) != 0,
        .UserMode = (frame.ErrorCode & PageFaultUser) != 0
      };

      return HandlePageFault(fault);
    }
  }

  void HandleException(InterruptFrame& frame) {
    UInt32 faultAddress = ReadFaultAddress();

    if (KExceptionDepth != 0) {
      WriteExceptionHeader(frame.Vector, frame.ErrorCode);
      WriteRegister("EIP", frame.Eip);
      WriteSerial("\n");
      Panic("a CPU exception while handling another");
    } else {
      bool handled = false;

      ++KExceptionDepth;

      if (frame.Vector == BreakpointVector) {
        handled = HandleBreakpoint(frame);
      } else if (frame.Vector == PageFaultVector) {
        handled = HandlePageFaultException(frame, faultAddress);
      }

      if (!handled) {
        ReportException(frame, faultAddress);
        Panic("unhandled CPU exception");
      } else {
        --KExceptionDepth;
      }
    }
  }

  void HandleDoubleFault(UInt32 errorCode) {
    const TaskState& interrupted = GetTaskState();

    WriteExceptionHeader(DoubleFaultVector, errorCode);
    WriteSerial(
      "  An exception could not be delivered; a kernel stack overflow?\n"
    );
    WriteRegister("EIP", interrupted.Eip);
    WriteRegister("CS", interrupted.Cs);
    WriteRegister("EFLAGS", interrupted.EFlags);
    WriteSerial("\n");
    WriteGeneralRegisters(interrupted, interrupted.Esp);
    WriteRegister("CR2", ReadFaultAddress());
    WriteSerial("\n");
    Panic("double fault");
  }

  void CheckExceptions() {
    UInt32 value = CheckValue;

    KExpectingBreakpoint = true;

    asm volatile("int3" : "+a"(value) : : "memory");

    if (KExpectingBreakpoint || value != CheckValue) {
      Panic("CheckExceptions: INT3 did not return through its handler");
    }
  }
}
