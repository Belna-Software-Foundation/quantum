/**
 * @file System/Kernel/Tests/Host/Fakes/CurrentCpu.cpp
 * @brief Host fake of the current-CPU lookup: one fake processor per thread.
 * @details Each host thread is one fake processor. A thread takes the lowest
 *          free CPU index on first use and gives it back when it exits, so
 *          indexes stay below `MaximumCpuCount` however many threads the
 *          tests start.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <mutex>

#include <Arch/x86/CurrentCpu.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /** @brief Guards `indexInUse`. */
    std::mutex KIndexLock;

    /** @brief Which CPU indexes a live thread currently holds. */
    bool indexInUse[MaximumCpuCount] = {};

    /**
     * @brief A thread's fake processor, holding a CPU index for the thread's
     *        lifetime.
     */
    struct FakeCpu {
        /** @brief The fake processor's per-CPU data. */
        PerCpu Cpu;

        /**
         * @brief Claims the lowest free CPU index.
         * @details Panics if every index below `MaximumCpuCount` is in use.
         */
        FakeCpu() {
          std::lock_guard guard(KIndexLock);

          for (UInt32 index = 0; index < MaximumCpuCount; ++index) {
            if (!indexInUse[index]) {
              indexInUse[index] = true;
              Cpu.Index = index;

              return;
            }
          }

          Panic("fake CPUs: more threads than MaximumCpuCount");
        }

        /**
         * @brief Releases the CPU index for reuse by later threads.
         */
        ~FakeCpu() {
          std::lock_guard guard(KIndexLock);

          indexInUse[Cpu.Index] = false;
        }
    };

    /** @brief The calling thread's fake processor, created on first use. */
    thread_local FakeCpu KCurrentCpu;
  }

  PerCpu& GetCurrentCpu() {
    return KCurrentCpu.Cpu;
  }
}
