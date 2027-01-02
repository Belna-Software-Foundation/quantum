/**
 * @file System/Kernel/Threads/RunTimer.cpp
 * @brief Implements the timer that measures how long threads run.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Threads/RunTimer.hpp>

namespace Kernel {
  void RunTimer::Start() {
    StartCycle = Arch::ReadCycleCounter();
    LastTickCycle = StartCycle;
  }

  void RunTimer::HandleTick() {
    UInt32 length = CountCycles(LastTickCycle);

    if (SampleCount < MaximumSampleCount) {
      ++SampleCount;
    }

    // Move the average towards the new length.
    if (length > TickLength) {
      TickLength += (length - TickLength) / SampleCount;
    } else {
      TickLength -= (TickLength - length) / SampleCount;
    }
  }

  UInt32 RunTimer::Restart() {
    UInt32 cycles = CountCycles(StartCycle);
    UInt32 cyclesPerPart = TickLength / PartsPerTick;

    if (cyclesPerPart == 0) {
      return 0;
    } else {
      return cycles / cyclesPerPart + (cycles % cyclesPerPart != 0 ? 1 : 0);
    }
  }

  UInt32 RunTimer::CountCycles(UInt64& since) {
    UInt64 now = Arch::ReadCycleCounter();
    UInt64 cycles = now - since;

    since = now;

    return cycles > ~UInt32(0) ? ~UInt32(0) : static_cast<UInt32>(cycles);
  }
}
