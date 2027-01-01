/**
 * @file System/Kernel/Memory/PageFault.cpp
 * @brief Implements the portable part of page fault handling.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/Console.hpp>
#include <Memory/AddressSpace.hpp>
#include <Memory/Memory.hpp>
#include <Memory/PageFault.hpp>
#include <Threads/Thread.hpp>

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
     * @brief Writes which range of an address space an address belongs to.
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
     *        address space knows about.
     * @param space The address space.
     * @param name What to call the part of the addresses it manages.
     * @param address The address.
     */
    void ReportAddress(
      const AddressSpace& space,
      const char* name,
      VirtualAddress address
    ) {
      AddressDescription area = space.DescribeAddress(address);

      if (
        area.Kind == AddressKind::GuardPage &&
        area.RangePageCount == 0
      ) {
        PrintLine("  The address is in the guard page below the %s.", name);
      } else if (area.Kind == AddressKind::GuardPage) {
        ReportRange("the guard page after", area);
      } else if (area.Kind == AddressKind::Mapped) {
        ReportRange("in", area);
      } else if (area.Kind == AddressKind::Unused) {
        PrintLine("  The address is in an unused part of the %s.", name);
      } else if (area.Kind == AddressKind::Unknown) {
        PrintLine("  The address is in the %s, which was changing.", name);
      }
    }

    /**
     * @brief Writes what the faulting address is, when it is something the
     *        kernel knows about.
     * @param address The address.
     */
    void ReportAddress(VirtualAddress address) {
      const Thread* thread = Thread::GetCurrent();

      if (address < VirtualAddress(PageSize)) {
        PrintLine("  The address is in page 0: a null pointer?");
      } else {
        ReportAddress(KernelSpace, "mapping area", address);

        if (thread != nullptr && thread->GetAddressSpace() != nullptr) {
          ReportAddress(*thread->GetAddressSpace(), "user area", address);
        }
      }
    }
  }

  bool HandlePageFault(const PageFault& fault) {
    // Nothing can resolve a fault yet, so what caused it can't continue. If
    // that is a program, the kernel still can.
    if (!fault.UserMode) {
      BeginEmergencyOutput();
    }

    ReportAccess(fault);

    if (fault.UserMode || !ReportStackOverflow(fault.Address)) {
      ReportAddress(fault.Address);
    }

    return false;
  }

  bool ReportStackOverflow(VirtualAddress address) {
    const Thread* thread = Thread::GetCurrent();

    if (thread == nullptr || !thread->IsStackOverflow(address)) {
      return false;
    } else {
      PrintLine("  Thread \"%s\" overflowed its stack.", thread->GetName());

      return true;
    }
  }
}
