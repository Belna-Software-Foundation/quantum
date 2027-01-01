/**
 * @file System/Kernel/Memory/PageFault.hpp
 * @brief Declares what the arch code knows about a page fault, and the portable
 *        code that handles it.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>

namespace Kernel {
  /**
   * @brief A page fault, as the arch code decoded it.
   */
  struct PageFault {
      /**
       * @brief The address that faulted.
       */
      VirtualAddress Address;

      /**
       * @brief The address of the faulting instruction.
       */
      VirtualAddress InstructionAddress;

      /**
       * @brief `true` for a write, `false` for a read or fetch.
       */
      bool Write = false;

      /**
       * @brief `true` if the instruction was fetched from the address.
       */
      bool InstructionFetch = false;

      /**
       * @brief `true` if the page was mapped and the access broke its
       *        protection; `false` if the page was not mapped.
       */
      bool ProtectionViolation = false;

      /**
       * @brief `true` if the processor was running user code.
       */
      bool UserMode = false;
  };

  /**
   * @brief Handles a page fault, called by the arch exception handler.
   * @details
   *   Nothing can be handled yet: the kernel maps all its memory up front. When
   *   the fault is not handled, writes what was accessed and what the address
   *   is (a null pointer, the guard page after a range of the mapping area,
   *   ...) to the console. The caller then ends the program that caused the
   *   fault, or reports the processor state and panics if it was the kernel.
   *   A fault in user mode must be passed with interrupts enabled.
   * @param fault The fault.
   * @return
   *   `true` if the fault was resolved and the instruction can run again.
   */
  bool HandlePageFault(const PageFault& fault);

  /**
   * @brief Writes to the console that the current thread overflowed its stack,
   *        if an address says so.
   * @details For reporting a fatal fault, after @ref BeginEmergencyOutput.
   * @param address The address that faulted.
   * @return `true` if the address is in the guard page below the thread's
   *         stack; otherwise nothing was written.
   */
  bool ReportStackOverflow(VirtualAddress address);
}
