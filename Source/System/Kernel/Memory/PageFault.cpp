/**
 * @file System/Kernel/Memory/PageFault.cpp
 * @brief Implements the portable part of page fault handling.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/Console.hpp>
#include <Memory/Memory.hpp>
#include <Memory/PageFault.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Writes what kind of access faulted, and where.
     * @param fault The fault.
     */
    void ReportAccess(const PageFault& fault) {
      const char* access = "read from";

      if (fault.InstructionFetch) {
        access = "instruction fetch from";
      } else if (fault.Write) {
        access = "write to";
      }

      PrintLine(
        "Page fault: %s %s %p (%s) at %p",
        fault.UserMode ? "user" : "kernel",
        access,
        fault.Address.ToPointer<void>(),
        fault.ProtectionViolation ? "protection violation" : "page not mapped",
        fault.InstructionAddress.ToPointer<void>()
      );
    }

    /**
     * @brief Writes which range of the mapping area an address belongs to.
     * @param position Where the address is relative to the range, such as
     *                 `"in"`.
     * @param address The description of the address.
     */
    void ReportRange(
      const char* position,
      const AddressDescription& address
    ) {
      PrintLine(
        "  The address is %s the %zu-page range at %p.",
        position,
        address.RangePageCount,
        address.RangeStart.ToPointer<void>()
      );
    }

    /**
     * @brief Writes what the faulting address is, when it is something the
     *        kernel knows about.
     * @param address The address.
     */
    void ReportAddress(VirtualAddress address) {
      AddressDescription area = KernelSpace.DescribeAddress(address);

      if (address < VirtualAddress(PageSize)) {
        PrintLine("  The address is in page 0: a null pointer?");
      } else if (area.Kind == AddressKind::GuardPage) {
        ReportRange("the guard page after", area);
      } else if (area.Kind == AddressKind::Mapped) {
        ReportRange("in", area);
      } else if (area.Kind == AddressKind::Unused) {
        PrintLine("  The address is in an unused part of the mapping area.");
      }
    }
  }

  bool HandlePageFault(const PageFault& fault) {
    // Nothing can resolve a fault yet, so the kernel can't continue.
    BeginEmergencyOutput();
    ReportAccess(fault);
    ReportAddress(fault.Address);

    return false;
  }
}
