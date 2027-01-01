/**
 * @file System/Kernel/Arch/x86/i586/Interrupts/Interrupts.cpp
 * @brief Implements i586 interrupt entry: sends each vector to its handler.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/CPU.hpp>
#include <Arch/x86/i586/Interrupts/Exceptions.hpp>
#include <Arch/x86/i586/Interrupts/Interrupts.hpp>
#include <Arch/x86/Interrupts/Intel8259Device.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Panic.hpp>
#include <Processes/SystemCalls.hpp>

namespace Kernel::Arch::x86 {
  static_assert(
    Intel8259Device::FirstVector == ExceptionVectorCount &&
    Intel8259Device::FirstVector + Intel8259Device::LineCount ==
      SystemCallVector &&
    SystemCallVector + 1 == InterruptEntryCount,
    "Interrupts.asm has an entry for each exception, each line and the "
    "system call"
  );

  namespace {
    /**
     * @brief Passes a system call to @ref Kernel::HandleSystemCall, and its
     *        result to the program.
     * @details The request is in `EAX`, its arguments in `EBX`, `ECX` and
     *          `EDX`. The error is returned in `EAX`, 0 if there is none, and
     *          the result in `EDX`. The other registers stay as they are.
     * @param frame The program's registers.
     */
    void HandleSystemCallInterrupt(InterruptFrame& frame) {
      Process* process = Process::GetCurrent();

      if (process == nullptr || !frame.IsFromUserMode()) {
        Panic("a system call that no program made");
      } else {
        // It is an ordinary part of the thread, which may wait and be
        // preempted.
        EnableInterrupts();

        Result<UIntPtr> result = HandleSystemCall(
          *process,
          {
            .Number = frame.EAX,
            .Arguments = {frame.EBX, frame.ECX, frame.EDX}
          }
        );

        DisableInterrupts();

        frame.EAX = result ? 0 : static_cast<UInt32>(result.GetError());
        frame.EDX = result ? static_cast<UInt32>(result.GetValue()) : 0;
      }
    }
  }

  void HandleInterrupt(InterruptFrame& frame) {
    if (frame.Vector < ExceptionVectorCount) {
      HandleException(frame);
    } else if (frame.Vector == SystemCallVector) {
      HandleSystemCallInterrupt(frame);
    } else {
      KernelInterrupts.HandleInterrupt(
        frame.Vector - Intel8259Device::FirstVector
      );
    }
  }
}
