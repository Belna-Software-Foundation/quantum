/**
 * @file System/Kernel/Arch/x86.hpp
 * @brief Declares what the x86 arch offers portable code through `Arch::`.
 * @details Headers left out (port I/O, paging control, the memory layout,
 *          page table entries, interrupt entry) are for x86 code only.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch/x86/Console/VGADisplay.hpp>
#include <Arch/x86/CPU.hpp>
#include <Arch/x86/CurrentCPU.hpp>
#include <Arch/x86/Input/KeyboardController.hpp>
#include <Arch/x86/Interrupts/InterruptController.hpp>
#include <Arch/x86/Memory/PageTable.hpp>
#include <Arch/x86/Memory/PhysicalMemory.hpp>
#include <Arch/x86/Memory/UserPageTable.hpp>
#include <Arch/x86/Serial.hpp>
#include <Arch/x86/Threads/ThreadContext.hpp>
#include <Arch/x86/Threads/UserMode.hpp>
#include <Arch/x86/Time/Timer.hpp>
