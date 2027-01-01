/**
 * @file System/Kernel/Arch/x86/i586/DescriptorTables.cpp
 * @brief Implements the i586 processor's descriptor tables: the GDT, the task
 *        states and the IDT.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/DescriptorTables.hpp>
#include <Arch/x86/i586/Interrupts/Exceptions.hpp>
#include <Arch/x86/i586/Interrupts/Interrupts.hpp>
#include <Arch/x86/Memory/PageTable.hpp>
#include <Macros.hpp>

extern "C" {
  /**
   * @brief Loads `CS` and the data segment registers, from
   *        `DescriptorTables.asm`.
   * @param codeSelector The selector for `CS`.
   * @param dataSelector The selector for `DS`, `ES`, `FS`, `GS` and `SS`.
   */
  void LoadSegmentRegisters(UInt32 codeSelector, UInt32 dataSelector);
}

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The operand of `LGDT` and `LIDT`.
     */
    struct Q_PACKED DescriptorTablePointer {
        /**
         * @brief The size of the table in bytes, less one.
         */
        UInt16 Limit;

        /**
         * @brief The table's linear address.
         */
        UInt32 Base;
    };

    /**
     * @brief An entry of the GDT.
     */
    struct SegmentDescriptor {
        /**
         * @brief Bits 0 to 15 of the limit.
         */
        UInt16 LimitLow;

        /**
         * @brief Bits 0 to 15 of the base.
         */
        UInt16 BaseLow;

        /**
         * @brief Bits 16 to 23 of the base.
         */
        UInt8 BaseMiddle;

        /**
         * @brief The type, privilege level and present bit.
         */
        UInt8 Access;

        /**
         * @brief Bits 16 to 19 of the limit, then the flags nibble.
         */
        UInt8 LimitHighAndFlags;

        /**
         * @brief Bits 24 to 31 of the base.
         */
        UInt8 BaseHigh;
    };

    /**
     * @brief An entry of the IDT.
     */
    struct GateDescriptor {
        /**
         * @brief Bits 0 to 15 of the handler's address.
         */
        UInt16 OffsetLow;

        /**
         * @brief The handler's code segment, or a task gate's task state.
         */
        UInt16 Selector;

        /**
         * @brief Always 0.
         */
        UInt8 Reserved;

        /**
         * @brief The gate type, privilege level and present bit.
         */
        UInt8 Access;

        /**
         * @brief Bits 16 to 31 of the handler's address.
         */
        UInt16 OffsetHigh;
    };

    static_assert(sizeof(SegmentDescriptor) == 8);
    static_assert(sizeof(GateDescriptor) == 8);

    /**
     * @brief Access bit: the descriptor is valid.
     */
    constexpr UInt8 DescriptorPresent = 1 << 7;

    /**
     * @brief Access bits: user code may use the descriptor.
     */
    constexpr UInt8 DescriptorUser = UserRing << 5;

    /**
     * @brief Access bit: a code or data segment, not a system one.
     */
    constexpr UInt8 SegmentCodeOrData = 1 << 4;

    /**
     * @brief Access bit: a code segment.
     */
    constexpr UInt8 SegmentExecutable = 1 << 3;

    /**
     * @brief Access bit: code is readable, data is writable.
     */
    constexpr UInt8 SegmentReadWrite = 1 << 1;

    /**
     * @brief System type: a 32-bit task state that is not busy.
     */
    constexpr UInt8 AvailableTaskState = 0x9;

    /**
     * @brief System type: a 32-bit interrupt gate.
     */
    constexpr UInt8 InterruptGate = 0xE;

    /**
     * @brief System type: a task gate.
     */
    constexpr UInt8 TaskGate = 0x5;

    /**
     * @brief Flag: the limit counts 4 KiB pages.
     */
    constexpr UInt8 FlagPageGranular = 1 << 3;

    /**
     * @brief Flag: 32-bit code and stack.
     */
    constexpr UInt8 FlagDefault32 = 1 << 2;

    /**
     * @brief The flags `EFLAGS` must have: bit 1 is always set.
     */
    constexpr UInt32 FlagsReserved = 1 << 1;

    /**
     * @brief The number of GDT entries: null, kernel code and data, two tasks,
     *        user code and data.
     */
    constexpr Size SegmentDescriptorCount = 7;

    /**
     * @brief The number of interrupt vectors.
     */
    constexpr Size GateDescriptorCount = 256;

    /**
     * @brief The size of the double fault task's stack.
     */
    constexpr Size DoubleFaultStackSize = 8 * 1024;

    /**
     * @brief The GDT; filled by @ref InitializeDescriptorTables.
     */
    SegmentDescriptor SegmentDescriptors[SegmentDescriptorCount];

    /**
     * @brief The IDT; filled by @ref InitializeDescriptorTables.
     */
    GateDescriptor GateDescriptors[GateDescriptorCount];

    /**
     * @brief The task state `TR` holds while the kernel runs.
     */
    TaskState KernelTaskState;

    /**
     * @brief The task state a double fault switches to.
     */
    TaskState DoubleFaultTaskState;

    /**
     * @brief The double fault task's stack.
     */
    alignas(16) UInt8 DoubleFaultStack[DoubleFaultStackSize];

    /**
     * @brief Builds a GDT entry.
     * @param base The segment's first byte.
     * @param limit The segment's last byte or page, 20 bits.
     * @param access The access byte.
     * @param flags The flags nibble.
     * @return The entry.
     */
    SegmentDescriptor MakeSegment(
      UInt32 base,
      UInt32 limit,
      UInt8 access,
      UInt8 flags
    ) {
      return {
        .LimitLow = static_cast<UInt16>(limit & 0xFFFF),
        .BaseLow = static_cast<UInt16>(base & 0xFFFF),
        .BaseMiddle = static_cast<UInt8>((base >> 16) & 0xFF),
        .Access = access,
        .LimitHighAndFlags = static_cast<UInt8>(
          ((limit >> 16) & 0xF) | (flags << 4)
        ),
        .BaseHigh = static_cast<UInt8>(base >> 24)
      };
    }

    /**
     * @brief Builds a GDT entry for a task state.
     * @param state The task state.
     * @return The entry.
     */
    SegmentDescriptor MakeTaskStateSegment(const TaskState& state) {
      return MakeSegment(
        static_cast<UInt32>(reinterpret_cast<UIntPtr>(&state)),
        sizeof(TaskState) - 1,
        DescriptorPresent | AvailableTaskState,
        0
      );
    }

    /**
     * @brief Builds an IDT entry.
     * @param selector The code segment, or the task state for a task gate.
     * @param offset The handler's address; 0 for a task gate.
     * @param type The gate type, and @ref DescriptorUser if `INT` may raise the
     *             interrupt from user code.
     * @return The entry.
     */
    GateDescriptor MakeGate(UInt16 selector, UIntPtr offset, UInt8 type) {
      return {
        .OffsetLow = static_cast<UInt16>(offset & 0xFFFF),
        .Selector = selector,
        .Reserved = 0,
        .Access = static_cast<UInt8>(DescriptorPresent | type),
        .OffsetHigh = static_cast<UInt16>(offset >> 16)
      };
    }

    /**
     * @brief Fills in the double fault task, ready to run.
     */
    void InitializeDoubleFaultTask() {
      UInt32 stackTop = static_cast<UInt32>(
        reinterpret_cast<UIntPtr>(DoubleFaultStack + DoubleFaultStackSize)
      );

      DoubleFaultTaskState.ESP0 = stackTop;
      DoubleFaultTaskState.SS0 = KernelDataSelector;
      DoubleFaultTaskState.CR3 = static_cast<UInt32>(
        KernelPageTable.GetRootAddress().GetValue()
      );
      DoubleFaultTaskState.EIP = static_cast<UInt32>(
        reinterpret_cast<UIntPtr>(&DoubleFaultEntry)
      );
      DoubleFaultTaskState.EFlags = FlagsReserved;
      DoubleFaultTaskState.ESP = stackTop;
      DoubleFaultTaskState.ES = KernelDataSelector;
      DoubleFaultTaskState.CS = KernelCodeSelector;
      DoubleFaultTaskState.SS = KernelDataSelector;
      DoubleFaultTaskState.DS = KernelDataSelector;
      DoubleFaultTaskState.FS = KernelDataSelector;
      DoubleFaultTaskState.GS = KernelDataSelector;
      DoubleFaultTaskState.InputOutputMapBase = sizeof(TaskState);
    }

    /**
     * @brief Fills in and loads the GDT, then reloads the segments.
     */
    void LoadGlobalDescriptorTable() {
      DescriptorTablePointer pointer {
        .Limit = sizeof(SegmentDescriptors) - 1,
        .Base = static_cast<UInt32>(
          reinterpret_cast<UIntPtr>(SegmentDescriptors)
        )
      };

      SegmentDescriptors[KernelCodeSelector / 8] = MakeSegment(
        0,
        0xF'FFFF,
        DescriptorPresent |
          SegmentCodeOrData |
          SegmentExecutable |
          SegmentReadWrite,
        FlagPageGranular | FlagDefault32
      );
      SegmentDescriptors[KernelDataSelector / 8] = MakeSegment(
        0,
        0xF'FFFF,
        DescriptorPresent | SegmentCodeOrData | SegmentReadWrite,
        FlagPageGranular | FlagDefault32
      );
      SegmentDescriptors[UserCodeSelector / 8] = MakeSegment(
        0,
        0xF'FFFF,
        DescriptorPresent |
          DescriptorUser |
          SegmentCodeOrData |
          SegmentExecutable |
          SegmentReadWrite,
        FlagPageGranular | FlagDefault32
      );
      SegmentDescriptors[UserDataSelector / 8] = MakeSegment(
        0,
        0xF'FFFF,
        DescriptorPresent |
          DescriptorUser |
          SegmentCodeOrData |
          SegmentReadWrite,
        FlagPageGranular | FlagDefault32
      );
      SegmentDescriptors[TaskStateSelector / 8] =
        MakeTaskStateSegment(KernelTaskState);
      SegmentDescriptors[DoubleFaultTaskSelector / 8] =
        MakeTaskStateSegment(DoubleFaultTaskState);

      asm volatile("lgdt [%0]" : : "r"(&pointer) : "memory");

      LoadSegmentRegisters(KernelCodeSelector, KernelDataSelector);
    }

    /**
     * @brief Fills in and loads the IDT.
     */
    void LoadInterruptDescriptorTable() {
      DescriptorTablePointer pointer {
        .Limit = sizeof(GateDescriptors) - 1,
        .Base = static_cast<UInt32>(
          reinterpret_cast<UIntPtr>(GateDescriptors)
        )
      };

      for (UInt32 vector = 0; vector < InterruptEntryCount; ++vector) {
        if (vector == DoubleFaultVector) {
          GateDescriptors[vector] =
            MakeGate(DoubleFaultTaskSelector, 0, TaskGate);
        } else {
          UInt8 type = vector == SystemCallVector
            ? InterruptGate | DescriptorUser
            : InterruptGate;

          GateDescriptors[vector] =
            MakeGate(KernelCodeSelector, InterruptEntries[vector], type);
        }
      }

      asm volatile("lidt [%0]" : : "r"(&pointer) : "memory");
    }
  }

  void InitializeDescriptorTables() {
    KernelTaskState.SS0 = KernelDataSelector;
    KernelTaskState.InputOutputMapBase = sizeof(TaskState);

    InitializeDoubleFaultTask();
    LoadGlobalDescriptorTable();

    asm volatile("ltr %0" : : "r"(TaskStateSelector) : "memory");

    LoadInterruptDescriptorTable();
  }

  void SetKernelStack(VirtualAddress stackTop) {
    KernelTaskState.ESP0 = static_cast<UInt32>(stackTop.GetValue());
  }

  const TaskState& GetTaskState() {
    return KernelTaskState;
  }
}
