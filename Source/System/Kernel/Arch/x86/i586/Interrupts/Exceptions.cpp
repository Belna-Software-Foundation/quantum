/**
 * @file System/Kernel/Arch/x86/i586/Interrupts/Exceptions.cpp
 * @brief Implements i586 CPU exception handling: reports the processor state,
 *        and hands page faults to portable code.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/CPU.hpp>
#include <Arch/x86/i586/DescriptorTables.hpp>
#include <Arch/x86/i586/Interrupts/Exceptions.hpp>
#include <Console/Console.hpp>
#include <Memory/PageFault.hpp>
#include <Panic.hpp>
#include <Processes/Process.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The name of each exception vector, for reports.
     */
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

    /**
     * @brief Page fault error code bit: the page was present.
     */
    constexpr UInt32 PageFaultPresent = 1 << 0;

    /**
     * @brief Page fault error code bit: the access was a write.
     */
    constexpr UInt32 PageFaultWrite = 1 << 1;

    /**
     * @brief Page fault error code bit: the processor was in ring 3.
     */
    constexpr UInt32 PageFaultUser = 1 << 2;

    /**
     * @brief Page fault error code bit: an instruction fetch.
     */
    constexpr UInt32 PageFaultInstructionFetch = 1 << 4;

    /**
     * @brief The value @ref CheckExceptions expects to survive `INT3`.
     */
    constexpr UInt32 CheckValue = 0x5155'414E;

    /**
     * @brief How many exceptions this processor is handling.
     * @details One processor until SMP bring-up exists.
     */
    UInt32 ExceptionDepth = 0;

    /**
     * @brief Set while @ref CheckExceptions waits for its breakpoint, which
     *        is then taken silently.
     */
    bool ExpectingBreakpoint = false;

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
     * @details Part of a line, so only for use after
     *          @ref BeginEmergencyOutput, when nothing else can write.
     * @param name The register's name.
     * @param value Its value.
     */
    void WriteRegister(const char* name, UInt32 value) {
      Print("  %s 0x%08X", name, value);
    }

    /**
     * @brief Writes the general registers to the console, four per line.
     * @param state Any record of them, such as a frame or a task state.
     * @param esp The interrupted code's stack pointer.
     */
    template<typename Registers>
    void WriteGeneralRegisters(const Registers& state, UInt32 esp) {
      WriteRegister("EAX", state.EAX);
      WriteRegister("EBX", state.EBX);
      WriteRegister("ECX", state.ECX);
      WriteRegister("EDX", state.EDX);
      PrintLine();
      WriteRegister("ESI", state.ESI);
      WriteRegister("EDI", state.EDI);
      WriteRegister("EBP", state.EBP);
      WriteRegister("ESP", esp);
      PrintLine();
    }

    /**
     * @brief Writes an exception's vector, name and error code.
     * @param vector The vector.
     * @param errorCode The error code.
     */
    void WriteExceptionHeader(UInt32 vector, UInt32 errorCode) {
      PrintLine(
        "CPU exception %u: %s, error code 0x%08X",
        vector,
        ExceptionNames[vector],
        errorCode
      );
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

      BeginEmergencyOutput();
      WriteExceptionHeader(frame.Vector, frame.ErrorCode);
      WriteRegister("EIP", frame.EIP);
      WriteRegister("CS", frame.CS);
      WriteRegister("EFLAGS", frame.EFlags);
      PrintLine();
      WriteGeneralRegisters(frame, esp);

      if (frame.Vector == PageFaultVector) {
        WriteRegister("CR2", faultAddress);
        PrintLine();
      }
    }

    /**
     * @brief Handles `INT3`: silently during @ref CheckExceptions, otherwise
     *        with a note of where it happened.
     * @details The kernel carries on afterwards, so the note is normal output.
     *          A breakpoint inside @ref OutputBuffer would wait forever for the
     *          lock held there.
     * @param frame The saved registers.
     * @return `true`: execution always resumes after a breakpoint.
     */
    bool HandleBreakpoint(const InterruptFrame& frame) {
      if (ExpectingBreakpoint) {
        ExpectingBreakpoint = false;
      } else {
        PrintLine("Breakpoint; resuming at 0x%08X", frame.EIP);
      }

      return true;
    }

    /**
     * @brief Decodes a page fault and passes it to @ref HandlePageFault.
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
        .InstructionAddress = VirtualAddress(frame.EIP),
        .Write = (frame.ErrorCode & PageFaultWrite) != 0,
        .InstructionFetch = (frame.ErrorCode & PageFaultInstructionFetch) != 0,
        .ProtectionViolation = (frame.ErrorCode & PageFaultPresent) != 0,
        .UserMode = (frame.ErrorCode & PageFaultUser) != 0
      };

      return HandlePageFault(fault);
    }

    /**
     * @brief Tells whether an exception is the doing of a program.
     * @param frame The saved registers.
     * @return `true` if it happened in user mode, except for reports of broken
     *         hardware, which can arrive at any time.
     */
    bool IsProgramFault(const InterruptFrame& frame) {
      return
        frame.IsFromUserMode() &&
        frame.Vector != NonMaskableInterruptVector &&
        frame.Vector != MachineCheckVector;
    }

    /**
     * @brief Handles an exception that a program caused: resolves it, or ends
     *        the program.
     * @param frame The program's registers.
     * @param faultAddress `CR2` as it was on entry.
     */
    void HandleProgramException(
      const InterruptFrame& frame,
      UInt32 faultAddress
    ) {
      Process* process = Process::GetCurrent();

      if (process == nullptr) {
        Panic("user code without a process");
      } else {
        // The kernel itself is fine, so this is an ordinary part of the
        // thread, which may wait and be preempted.
        EnableInterrupts();

        bool resolved =
          frame.Vector == PageFaultVector &&
          HandlePageFaultException(frame, faultAddress);

        if (!resolved) {
          PrintLine(
            "Program \"%s\" ended: %s at 0x%08X",
            process->GetName(),
            ExceptionNames[frame.Vector],
            frame.EIP
          );

          process->EndAfterFault();
        } else {
          DisableInterrupts();
        }
      }
    }
  }

  void HandleException(InterruptFrame& frame) {
    UInt32 faultAddress = ReadFaultAddress();

    if (IsProgramFault(frame)) {
      HandleProgramException(frame, faultAddress);
    } else if (ExceptionDepth != 0) {
      BeginEmergencyOutput();
      WriteExceptionHeader(frame.Vector, frame.ErrorCode);
      WriteRegister("EIP", frame.EIP);
      PrintLine();
      Panic("a CPU exception while handling another");
    } else {
      bool handled = false;

      ++ExceptionDepth;

      if (frame.Vector == BreakpointVector) {
        handled = HandleBreakpoint(frame);
      } else if (frame.Vector == PageFaultVector) {
        handled = HandlePageFaultException(frame, faultAddress);
      }

      if (!handled) {
        ReportException(frame, faultAddress);
        Panic("unhandled CPU exception");
      } else {
        --ExceptionDepth;
      }
    }
  }

  void HandleDoubleFault(UInt32 errorCode) {
    const TaskState& interrupted = GetTaskState();
    UInt32 faultAddress = ReadFaultAddress();

    BeginEmergencyOutput();
    WriteExceptionHeader(DoubleFaultVector, errorCode);

    if (!ReportStackOverflow(VirtualAddress(faultAddress))) {
      PrintLine(
        "  An exception could not be delivered; a kernel stack overflow?"
      );
    }

    WriteRegister("EIP", interrupted.EIP);
    WriteRegister("CS", interrupted.CS);
    WriteRegister("EFLAGS", interrupted.EFlags);
    PrintLine();
    WriteGeneralRegisters(interrupted, interrupted.ESP);
    WriteRegister("CR2", faultAddress);
    PrintLine();
    Panic("double fault");
  }

  void CheckExceptions() {
    UInt32 value = CheckValue;

    ExpectingBreakpoint = true;

    asm volatile("int3" : "+a"(value) : : "memory");

    if (ExpectingBreakpoint || value != CheckValue) {
      Panic("CheckExceptions: INT3 did not return through its handler");
    }
  }
}
