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

#include <Arch/x86/CPU.hpp>
#include <Arch/x86/CurrentCPU.hpp>
#include <Arch/x86/Interrupts.hpp>
#include <Arch/x86/MappingArea.hpp>
#include <Arch/x86/PhysicalMemory.hpp>
#include <Arch/x86/Serial.hpp>
#include <Arch/x86/Timer.hpp>
