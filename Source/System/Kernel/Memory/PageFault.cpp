/**
 * @file System/Kernel/Memory/PageFault.cpp
 * @brief The portable part of page fault handling.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Console.hpp>
#include <Memory/MemoryManager.hpp>
#include <Memory/PageFault.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Writes what kind of access faulted, and where.
     * @param fault The fault.
     */
    void ReportAccess(const PageFault& fault) {
      Arch::WriteSerial("Page fault: ");
      Arch::WriteSerial(fault.UserMode ? "user " : "kernel ");

      if (fault.InstructionFetch) {
        Arch::WriteSerial("instruction fetch from ");
      } else if (fault.Write) {
        Arch::WriteSerial("write to ");
      } else {
        Arch::WriteSerial("read from ");
      }

      WriteHex(fault.Address.GetValue());
      Arch::WriteSerial(
        fault.ProtectionViolation
          ? " (protection violation)"
          : " (page not mapped)"
      );
      Arch::WriteSerial(" at ");
      WriteHex(fault.InstructionAddress.GetValue());
      Arch::WriteSerial("\n");
    }

    /**
     * @brief Writes which range of the mapping area an address belongs to.
     * @param address The description of the address.
     */
    void ReportRange(const AreaAddress& address) {
      Arch::WriteSerial(" the ");
      WriteDecimal(address.RangePageCount);
      Arch::WriteSerial("-page range at ");
      WriteHex(address.RangeStart.GetValue());
      Arch::WriteSerial(".\n");
    }

    /**
     * @brief Writes what the faulting address is, when it is something the
     *        kernel knows about.
     * @param address The address.
     */
    void ReportAddress(VirtualAddress address) {
      AreaAddress area = GetKernelVirtualMemory().DescribeAddress(address);

      if (address < VirtualAddress(PageSize)) {
        Arch::WriteSerial("  The address is in page 0: a null pointer?\n");
      } else if (area.Kind == AreaAddressKind::GuardPage) {
        Arch::WriteSerial("  The address is the guard page after");
        ReportRange(area);
      } else if (area.Kind == AreaAddressKind::Mapped) {
        Arch::WriteSerial("  The address is in");
        ReportRange(area);
      } else if (area.Kind == AreaAddressKind::Unused) {
        Arch::WriteSerial(
          "  The address is in an unused part of the mapping area.\n"
        );
      }
    }
  }

  bool HandlePageFault(const PageFault& fault) {
    ReportAccess(fault);
    ReportAddress(fault.Address);

    return false;
  }
}
