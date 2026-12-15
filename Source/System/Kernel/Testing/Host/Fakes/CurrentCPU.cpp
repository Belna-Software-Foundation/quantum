/**
 * @file System/Kernel/Testing/Host/Fakes/CurrentCPU.cpp
 * @brief
 *   Implements the host fake of the current-CPU lookup: one fake processor per
 *   thread.
 * @details
 *   Each host thread is one fake processor. A thread takes the lowest free CPU
 *   index on first use and gives it back when it exits, so indexes stay below
 *   @ref Kernel::MaximumCPUCount however many threads the tests start.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright
 *   Copyright 2026 Belna Software Foundation.
 *   Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <mutex>

#include <Arch/x86/CurrentCPU.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief Guards @ref IndexInUse.
     */
    std::mutex IndexLock;

    /**
     * @brief Which CPU indexes a live thread currently holds.
     */
    bool IndexInUse[MaximumCPUCount] = {};

    /**
     * @brief A thread's fake processor, holding a CPU index for the thread's
     *        lifetime.
     */
    struct FakeCPU {
        /**
         * @brief The fake processor's per-CPU data.
         */
        PerCPU CPU;

        /**
         * @brief Claims the lowest free CPU index.
         * @details Panics if every index below @ref MaximumCPUCount is in use.
         */
        FakeCPU() {
          std::lock_guard guard(IndexLock);

          for (UInt32 index = 0; index < MaximumCPUCount; ++index) {
            if (!IndexInUse[index]) {
              IndexInUse[index] = true;
              CPU.Index = index;

              return;
            }
          }

          Panic("fake CPUs: more threads than MaximumCPUCount");
        }

        /**
         * @brief Releases the CPU index for reuse by later threads.
         */
        ~FakeCPU() {
          std::lock_guard guard(IndexLock);

          IndexInUse[CPU.Index] = false;
        }
    };

    /**
     * @brief The calling thread's fake processor, created on first use.
     */
    thread_local FakeCPU CurrentCPU;
  }

  PerCPU& GetCurrentCPU() {
    return CurrentCPU.CPU;
  }
}
