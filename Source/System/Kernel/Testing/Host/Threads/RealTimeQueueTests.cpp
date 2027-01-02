/**
 * @file System/Kernel/Testing/Host/Threads/RealTimeQueueTests.cpp
 * @brief Implements tests for the @ref Kernel::RealTimeQueue.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <deque>
#include <map>
#include <memory>
#include <random>
#include <vector>

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>
#include <Threads/RealTimeQueue.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(RealTimeQueueTakesTheHighestPriorityFirst) {
  FunctionWork work([] {});
  RealTimeQueue queue;
  Thread low("Low", work, ThreadPriority::RealTime);
  Thread high("High", work, ThreadPriority::Critical);
  Thread first("First", work, ThreadPriority::Input);
  Thread second("Second", work, ThreadPriority::Input);
  Thread returning("Returning", work, ThreadPriority::Input);

  Expect(queue.IsEmpty());
  Expect(queue.TakeFirst() == nullptr);

  queue.AddLast(low);
  queue.AddLast(first);
  queue.AddLast(high);
  queue.AddLast(second);
  queue.AddFirst(returning);

  Expect(!queue.IsEmpty());
  Expect(queue.TakeFirst() == &high);
  Expect(queue.TakeFirst() == &returning);
  Expect(queue.TakeFirst() == &first);
  Expect(queue.TakeFirst() == &second);
  Expect(queue.TakeFirst() == &low);
  Expect(queue.TakeFirst() == nullptr);
  Expect(queue.IsEmpty());
}

TEST(RealTimeQueueGivesUrgentThreadsShorterTurns) {
  UInt32 previous = RealTimeQueue::GetTimeSlice(ThreadPriority::RealTime);

  Expect(previous == 6);
  Expect(RealTimeQueue::GetTimeSlice(ThreadPriority::Input) == 4);
  Expect(RealTimeQueue::GetTimeSlice(ThreadPriority::Critical) == 1);

  for (int priority = 17; priority < int(ThreadPriorityCount); ++priority) {
    UInt32 slice =
      RealTimeQueue::GetTimeSlice(static_cast<ThreadPriority>(priority));

    Expect(slice > 0 && slice <= previous);

    previous = slice;
  }
}

TEST(RealTimeQueueKeepsTheOrderUnderRandomUse) {
  FunctionWork work([] {});
  RealTimeQueue queue;
  std::mt19937 random(7);
  std::vector<std::unique_ptr<Thread>> threads;
  std::vector<Thread*> outside;
  std::map<int, std::deque<Thread*>> expected;

  for (int number = 0; number < 100; ++number) {
    auto priority = static_cast<ThreadPriority>(16 + random() % 16);

    threads.push_back(std::make_unique<Thread>("Any", work, priority));
    outside.push_back(threads.back().get());
  }

  for (int step = 0; step < 20'000; ++step) {
    if (!expected.empty() && random() % 8 == 0) {
      // Any thread, not only the next one.
      auto level = std::next(expected.begin(), random() % expected.size());
      std::deque<Thread*>& waiting = level->second;
      auto thread = waiting.begin() + random() % waiting.size();

      queue.Remove(**thread);
      outside.push_back(*thread);
      waiting.erase(thread);

      if (waiting.empty()) {
        expected.erase(level);
      }
    } else if (!outside.empty() && random() % 2 == 0) {
      Size index = random() % outside.size();
      Thread* thread = outside[index];
      std::deque<Thread*>& level = expected[int(thread->GetPriority())];

      outside.erase(outside.begin() + index);

      if (random() % 4 == 0) {
        queue.AddFirst(*thread);
        level.push_front(thread);
      } else {
        queue.AddLast(*thread);
        level.push_back(thread);
      }
    } else {
      Thread* taken = queue.TakeFirst();

      if (expected.empty()) {
        Expect(taken == nullptr);
      } else {
        auto highest = std::prev(expected.end());

        Assert(taken == highest->second.front());

        highest->second.pop_front();

        if (highest->second.empty()) {
          expected.erase(highest);
        }

        outside.push_back(taken);
      }
    }

    Expect(queue.IsEmpty() == expected.empty());
  }
}
