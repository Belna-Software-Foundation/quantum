/**
 * @file System/Kernel/Testing/Host/Memory/TestMachines.hpp
 * @brief Implements boot memory maps for fake machines.
 * @details Each helper resets fake physical memory first, so every test starts
 *          from a clean machine.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/BootMemoryMap.hpp>
#include <Testing/Host/Fakes/FakeMappingArea.hpp>
#include <Testing/Host/Fakes/FakePhysicalMemory.hpp>

namespace Kernel::Testing {
  /**
   * @brief The number of bytes in a kibibyte.
   */
  inline constexpr UInt64 KiB = 1024;

  /**
   * @brief The number of bytes in a mebibyte.
   */
  inline constexpr UInt64 MiB = 1024 * KiB;

  /**
   * @brief Resets fake physical memory and the fake mapping area, and returns
   *        an empty boot memory map.
   * @return An empty map on a freshly reset machine.
   */
  inline BootMemoryMap EmptyMachine() {
    // Mappings alias physical memory, so they go first.
    ResetFakeMappingArea();
    ResetFakePhysicalMemory();

    return BootMemoryMap {};
  }

  /**
   * @brief Resets fake physical memory and builds the boot memory map of a PC
   *        with the given amount of RAM.
   * @details The map holds usable conventional memory, the reserved
   *          640 KiB-1 MiB hole, usable extended memory, and a reserved 1 MiB
   *          kernel image at 1 MiB.
   * @param memoryBytes The total RAM of the machine, in bytes.
   * @return The boot memory map of the machine.
   */
  inline BootMemoryMap PersonalComputer(UInt64 memoryBytes) {
    BootMemoryMap map = EmptyMachine();

    map.Add(0, 640 * KiB, BootMemoryMap::RegionType::Usable);
    map.Add(640 * KiB, 384 * KiB, BootMemoryMap::RegionType::Reserved);
    map.Add(1 * MiB, memoryBytes - 1 * MiB, BootMemoryMap::RegionType::Usable);
    map.Add(1 * MiB, 1 * MiB, BootMemoryMap::RegionType::Reserved);

    return map;
  }
}
