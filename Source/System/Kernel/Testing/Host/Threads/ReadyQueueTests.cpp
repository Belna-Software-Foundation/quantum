/**
 * @file System/Kernel/Testing/Host/Threads/ReadyQueueTests.cpp
 * @brief Implements tests for the @ref Kernel::ReadyQueue.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/FairQueue.hpp>
#include <Threads/ReadyQueue.hpp>
#include <Threads/RealTimeQueue.hpp>
#include <Threads/RunTimer.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Counts several clock ticks against a thread.
   * @param queue The queue.
   * @param thread The thread, which is not in the queue.
   * @param ticks The number of ticks.
   */
  void CountTicks(ReadyQueue& queue, Thread& thread, UInt32 ticks) {
    for (UInt32 tick = 0; tick < ticks; ++tick) {
      queue.CountTime(thread, RunTimer::PartsPerTick);
    }
  }
}

TEST(ReadyQueueTakesRealTimeThreadsFirst) {
  FunctionWork work([] {});
  ReadyQueue queue;
  Thread normal("Normal", work);
  Thread high("High", work, ThreadPriority::High);
  Thread urgent("Urgent", work, ThreadPriority::RealTime);

  Expect(queue.IsEmpty());
  Expect(queue.TakeNext() == nullptr);

  queue.AddNew(normal);
  queue.AddNew(high);
  queue.AddNew(urgent);

  // In the time-sharing band, only the time used so far decides.
  Expect(queue.TakeNext() == &urgent);
  Expect(!queue.IsEmpty());
  Expect(queue.TakeNext() == &normal);
  Expect(queue.TakeNext() == &high);
  Expect(queue.IsEmpty());
}

TEST(ReadyQueueKnowsWhichThreadsAreMoreUrgent) {
  FunctionWork work([] {});
  Thread low("Low", work, ThreadPriority::Low);
  Thread high("High", work, ThreadPriority::High);
  Thread urgent("Urgent", work, ThreadPriority::RealTime);
  Thread input("Input", work, ThreadPriority::Input);
  Thread other("Other", work, ThreadPriority::Input);

  Expect(!ReadyQueue::IsMoreUrgent(high, low));
  Expect(!ReadyQueue::IsMoreUrgent(high, urgent));
  Expect(!ReadyQueue::IsMoreUrgent(urgent, input));
  Expect(!ReadyQueue::IsMoreUrgent(other, input));
  Expect(ReadyQueue::IsMoreUrgent(urgent, high));
  Expect(ReadyQueue::IsMoreUrgent(input, urgent));
}

TEST(ReadyQueueEndsTurnsAfterTheTimeSlice) {
  FunctionWork work([] {});
  ReadyQueue queue;
  Thread running("Running", work);
  Thread ready("Ready", work);
  Thread urgent("Urgent", work, ThreadPriority::Input);

  CountTicks(queue, running, FairQueue::TargetLatency - 1);

  Expect(!queue.IsTurnOver(running));

  // The more threads are ready, the shorter the turn.
  queue.AddNew(ready);

  Expect(queue.IsTurnOver(running));

  CountTicks(
    queue,
    urgent,
    RealTimeQueue::GetTimeSlice(ThreadPriority::Input) - 1
  );

  Expect(!queue.IsTurnOver(urgent));

  CountTicks(queue, urgent, 1);

  Expect(queue.IsTurnOver(urgent));
}

TEST(ReadyQueueChargesNothingForYielding) {
  FunctionWork work([] {});
  ReadyQueue queue;
  Thread yielding("Yielding", work);
  Thread other("Other", work);

  CountTicks(queue, yielding, 10);
  queue.AddYielding(yielding);

  // Both have used the same, so the first one added comes first.
  CountTicks(queue, other, 10);
  queue.AddInterrupted(other);

  Expect(queue.TakeNext() == &yielding);
}

TEST(ReadyQueueEndsTurnsAtTheNearestTick) {
  FunctionWork work([] {});
  ReadyQueue queue;
  Thread running("Running", work);

  // The turn started a moment after a tick.
  CountTicks(queue, running, FairQueue::TargetLatency - 1);
  queue.CountTime(running, RunTimer::PartsPerTick - 10);

  Expect(queue.IsTurnOver(running));
}

TEST(ReadyQueueMovesAThreadWhosePriorityChanges) {
  FunctionWork work([] {});
  ReadyQueue queue;
  Thread first("First", work);
  Thread second("Second", work);
  Thread urgent("Urgent", work, ThreadPriority::RealTime);

  queue.AddNew(first);
  queue.AddNew(second);
  queue.AddNew(urgent);

  // Up into the real-time band, and within it.
  queue.SetPriority(second, ThreadPriority::RealTime);
  queue.SetPriority(second, ThreadPriority::Input);

  Expect(second.GetPriority() == ThreadPriority::Input);
  Expect(queue.TakeNext() == &second);

  // Down again, both while it is in the queue and while it is not.
  queue.SetPriority(second, ThreadPriority::Normal);
  queue.AddYielding(second);
  queue.SetPriority(urgent, ThreadPriority::Normal);

  Expect(queue.TakeNext() == &first);
  Expect(queue.TakeNext() != nullptr);
  Expect(queue.TakeNext() != nullptr);
  Expect(queue.IsEmpty());
}

TEST(ReadyQueueChargesTimeWithALentPriority) {
  FunctionWork work([] {});
  ReadyQueue queue;
  Thread lent("Lent", work);
  Thread other("Other", work);

  queue.SetPriority(lent, ThreadPriority::Input);
  CountTicks(queue, lent, 40);
  queue.SetPriority(lent, ThreadPriority::Normal);

  // It counted like the highest priority of the time-sharing band, which is
  // less than for its own, but not nothing.
  CountTicks(queue, other, 1);
  queue.AddInterrupted(lent);
  queue.AddInterrupted(other);

  Expect(queue.TakeNext() == &other);
}
