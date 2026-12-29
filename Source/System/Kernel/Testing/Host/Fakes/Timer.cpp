/**
 * @file System/Kernel/Testing/Host/Fakes/Timer.cpp
 * @brief Implements the host fake of the x86 periodic timer.
 * @details Only records the rate it was started at; it never ticks. A test
 *          makes a tick by raising the timer's interrupt line on the fake
 *          interrupt controller.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/Time/Timer.hpp>

namespace Kernel::Arch::x86 {
  Timer KernelTimer;

  void Timer::Start(UInt32 frequency) {
    Frequency = frequency;
  }
}
