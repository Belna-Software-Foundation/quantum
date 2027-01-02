/**
 * @file System/Kernel/Testing/Host/Threads/FairQueueTests.cpp
 * @brief Implements tests for the @ref Kernel::FairQueue.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <memory>
#include <vector>

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/FairQueue.hpp>
#include <Threads/RunTimer.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Charges a thread for several ticks.
   * @param queue The queue.
   * @param thread The thread, which is not in the queue.
   * @param ticks The number of ticks.
   */
  void Charge(FairQueue& queue, Thread& thread, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
      queue.Charge(thread, RunTimer::PartsPerTick);
    }
  }
}

TEST(FairQueueTakesTheThreadThatUsedTheLeast) {
  FunctionWork work([] {});
  FairQueue queue;
  Thread first("First", work);
  Thread second("Second", work);
  Thread third("Third", work);

  Expect(queue.IsEmpty());
  Expect(queue.TakeFirst() == nullptr);

  Charge(queue, first, 3);
  Charge(queue, second, 1);
  Charge(queue, third, 2);
  queue.Add(first);
  queue.Add(second);
  queue.Add(third);

  Expect(!queue.IsEmpty());
  Expect(queue.TakeFirst() == &second);
  Expect(queue.TakeFirst() == &third);
  Expect(queue.TakeFirst() == &first);
  Expect(queue.IsEmpty());
}

TEST(FairQueueTakesEqualsInTheOrderTheyCame) {
  FunctionWork work([] {});
  FairQueue queue;
  std::vector<std::unique_ptr<Thread>> threads;

  for (int number = 0; number < 50; ++number) {
    threads.push_back(std::make_unique<Thread>("Equal", work));
    queue.AddNew(*threads.back());
  }

  for (const std::unique_ptr<Thread>& thread : threads) {
    Expect(queue.TakeFirst() == thread.get());
  }
}

TEST(FairQueueCountsTimeForLessTheHigherThePriority) {
  FunctionWork work([] {});

  for (int priority = 0; priority < 15; ++priority) {
    FairQueue queue;
    Thread lower("Lower", work, static_cast<ThreadPriority>(priority));
    Thread higher("Higher", work, static_cast<ThreadPriority>(priority + 1));

    Charge(queue, lower, 10);
    Charge(queue, higher, 10);
    queue.Add(lower);
    queue.Add(higher);

    Expect(queue.TakeFirst() == &higher);
  }
}

TEST(FairQueueSplitsTheTargetLatency) {
  FunctionWork work([] {});
  FairQueue queue;
  std::vector<std::unique_ptr<Thread>> threads;

  // The running thread counts, though it is not in the queue.
  Expect(queue.GetTimeSlice() == FairQueue::TargetLatency);

  for (UInt32 count = 2; count <= 100; ++count) {
    threads.push_back(std::make_unique<Thread>("Ready", work));
    queue.AddNew(*threads.back());

    UInt32 slice = queue.GetTimeSlice();

    Expect(slice >= FairQueue::MinimumTimeSlice);
    Expect(
      slice * count <= FairQueue::TargetLatency ||
      slice == FairQueue::MinimumTimeSlice
    );
  }
}

TEST(FairQueuePutsANewThreadLevelWithTheOthers) {
  FunctionWork work([] {});
  FairQueue queue;
  Thread ready("Ready", work);
  Thread running("Running", work);
  Thread late("Late", work);

  Charge(queue, ready, 1000);
  queue.Add(ready);
  Charge(queue, running, 1001);
  queue.AddNew(late);
  queue.Add(running);

  // Level with the one that used less, and after it.
  Expect(queue.TakeFirst() == &ready);
  Expect(queue.TakeFirst() == &late);
  Expect(queue.TakeFirst() == &running);
}

TEST(FairQueueLimitsTheLeadOfAWokenThread) {
  FunctionWork work([] {});
  FairQueue queue;
  Thread busy("Busy", work);
  Thread woken("Woken", work);

  Charge(queue, busy, 1000);
  queue.Add(woken);
  queue.Add(busy);

  Assert(queue.TakeFirst() == &woken);

  // It has a lead of four ticks, and no more.
  Charge(queue, woken, 3);
  queue.Add(woken);

  Assert(queue.TakeFirst() == &woken);

  Charge(queue, woken, 2);
  queue.Add(woken);

  Expect(queue.TakeFirst() == &busy);
}

TEST(FairQueueLetsAWokenThreadGainNothingIfItUsedMore) {
  FunctionWork work([] {});
  FairQueue queue;
  Thread behind("Behind", work);
  Thread ahead("Ahead", work);

  Charge(queue, ahead, 20);
  Charge(queue, behind, 10);

  // It only waited for a moment, and has still used more than the other.
  queue.Add(ahead);
  queue.Add(behind);

  Expect(queue.TakeFirst() == &behind);
}

TEST(FairQueuePutsAYieldingThreadBehindAnother) {
  FunctionWork work([] {});
  FairQueue queue;
  Thread yielding("Yielding", work);
  Thread other("Other", work);
  Thread last("Last", work);

  Charge(queue, other, 500);
  Charge(queue, last, 600);
  queue.Add(other);
  queue.Add(last);

  // It has used far less than both, and would otherwise come first again.
  queue.AddYielding(yielding);

  Expect(queue.TakeFirst() == &other);
  Expect(queue.TakeFirst() == &yielding);
  Expect(queue.TakeFirst() == &last);

  // With nobody else, it comes first.
  queue.AddYielding(yielding);

  Expect(queue.TakeFirst() == &yielding);
}

TEST(FairQueueCountsPartsOfATick) {
  FunctionWork work([] {});

  for (int priority = 0; priority < 16; ++priority) {
    FairQueue queue;
    Thread often("Often", work, static_cast<ThreadPriority>(priority));
    Thread once("Once", work, static_cast<ThreadPriority>(priority));

    // The same time in small pieces may count for a little less, but not for
    // less than it would with one piece fewer.
    for (UInt32 piece = 0; piece < 32; ++piece) {
      queue.Charge(often, RunTimer::PartsPerTick / 32);
    }

    queue.Charge(once, RunTimer::PartsPerTick / 32 * 31);

    queue.Add(often);
    queue.Add(once);

    Expect(queue.TakeFirst() == &once);
  }
}

TEST(FairQueueTellsWhichThreadsAreFarBehind) {
  FunctionWork work([] {});
  FairQueue queue;
  Thread running("Running", work);
  Thread normal("Normal", work);
  Thread high("High", work, ThreadPriority::High);
  Thread low("Low", work, ThreadPriority::Low);

  Expect(!FairQueue::IsFarBehind(normal, running));

  // One tick of their own is not enough, and that of a low priority counts for
  // more.
  Charge(queue, running, 1);

  Expect(!FairQueue::IsFarBehind(normal, running));
  Expect(FairQueue::IsFarBehind(high, running));

  Charge(queue, running, 1);

  Expect(FairQueue::IsFarBehind(normal, running));
  Expect(!FairQueue::IsFarBehind(low, running));
  Expect(!FairQueue::IsFarBehind(running, normal));
}

TEST(FairQueueRemovesAThreadFromAnywhere) {
  FunctionWork work([] {});
  FairQueue queue;
  Thread first("First", work);
  Thread second("Second", work);
  Thread third("Third", work);

  queue.AddNew(first);
  queue.AddNew(second);
  queue.AddNew(third);
  queue.Remove(second);

  Expect(queue.TakeFirst() == &first);
  Expect(queue.TakeFirst() == &third);
  Expect(queue.IsEmpty());
}
