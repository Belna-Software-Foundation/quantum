/**
 * @file System/Kernel/Arch/x86/i586/Threads/UserMode.cpp
 * @brief Implements the way from the kernel to user mode on i586.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/DescriptorTables.hpp>
#include <Arch/x86/Threads/UserMode.hpp>

extern "C" {
  /**
   * @brief Loads the user segments and jumps to user code, from `UserMode.asm`.
   * @param entryPoint The first instruction.
   * @param stackTop The program's stack pointer.
   * @param firstArgument The value of `EBX`.
   * @param secondArgument The value of `ECX`.
   * @param codeSelector The selector for `CS`.
   * @param dataSelector The selector for the other segment registers.
   */
  [[noreturn]] void JumpToUserCode(
    UIntPtr entryPoint,
    UIntPtr stackTop,
    UInt32 firstArgument,
    UInt32 secondArgument,
    UInt32 codeSelector,
    UInt32 dataSelector
  );
}

namespace Kernel::Arch::x86 {
  void EnterUserMode(
    VirtualAddress entryPoint,
    VirtualAddress stackTop,
    UInt32 firstArgument,
    UInt32 secondArgument
  ) {
    JumpToUserCode(
      entryPoint.GetValue(),
      stackTop.GetValue(),
      firstArgument,
      secondArgument,
      UserCodeSelector,
      UserDataSelector
    );
  }
}
