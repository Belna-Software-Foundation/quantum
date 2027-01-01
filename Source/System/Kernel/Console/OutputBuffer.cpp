/**
 * @file System/Kernel/Console/OutputBuffer.cpp
 * @brief Implements the buffer that keeps the console's messages whole on
 *        their way to the sinks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/OutputBuffer.hpp>
#include <Panic.hpp>
#include <Sync/Atomic.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Threads/Thread.hpp>

namespace Kernel {
  Size OutputBuffer::AddSink(IOutputSink& sink) {
    {
      SpinlockGuard guard(Lock);

      if (SinkCount == MaximumSinks) {
        Panic("OutputBuffer::AddSink: too many sinks");
      } else {
        Sinks[SinkCount] = &sink;
        AtomicStore(SinkCount, SinkCount + 1, MemoryOrder::Release);
      }
    }

    return Drain();
  }

  void OutputBuffer::BeginMessage() {
    if (!IsEmergency()) {
      bool canWait = Thread::CanWait();

      Lock.Lock();

      while (canWait && IsBehind()) {
        Room.Wait();
      }

      MessageEnd = Tail;
      MessageFits = true;
    }
  }

  void OutputBuffer::Append(char character) {
    if (IsEmergency()) {
      SendCharacter(character);
    } else if (
      MessageEnd - AtomicLoad(Head, MemoryOrder::Acquire) == Capacity
    ) {
      MessageFits = false;
    } else if (MessageFits) {
      Characters[MessageEnd % Capacity] = character;
      ++MessageEnd;
    }
  }

  Size OutputBuffer::EndMessage() {
    if (IsEmergency()) {
      return 0;
    } else {
      if (MessageFits) {
        AtomicStore(Tail, MessageEnd, MemoryOrder::Release);
      } else {
        ++LostMessages;
      }

      Lock.Unlock();

      return Drain();
    }
  }

  Size OutputBuffer::BeginEmergency() {
    if (IsEmergency()) {
      return 0;
    } else {
      // Set first: if a sink faults below, the report of that fault must not
      // try to send the same messages again.
      AtomicStore(Emergency, true, MemoryOrder::Release);
      SendStored();

      return LostMessages;
    }
  }

  bool OutputBuffer::IsEmergency() const {
    return AtomicLoad(Emergency, MemoryOrder::Acquire);
  }

  bool OutputBuffer::IsBehind() const {
    return
      Draining &&
      Tail - AtomicLoad(Head, MemoryOrder::Relaxed) >= WaitThreshold;
  }

  void OutputBuffer::SendCharacter(char character) {
    Size count = AtomicLoad(SinkCount, MemoryOrder::Acquire);

    for (Size index = 0; index < count; ++index) {
      Sinks[index]->Put(character);
    }
  }

  void OutputBuffer::SendStored() {
    Size end = AtomicLoad(Tail, MemoryOrder::Acquire);
    Size position = AtomicLoad(Head, MemoryOrder::Relaxed);

    while (position != end) {
      SendCharacter(Characters[position % Capacity]);
      ++position;

      // Only now: almost all the time goes to waiting for the device, so an
      // emergency that cuts in there must send this character again.
      AtomicStore(Head, position, MemoryOrder::Release);
    }
  }

  Size OutputBuffer::Drain() {
    Size lost = 0;

    if (StartDraining()) {
      do {
        SendStored();
      } while (!FinishDraining(lost));
    }

    return lost;
  }

  bool OutputBuffer::StartDraining() {
    SpinlockGuard guard(Lock);

    if (Draining || SinkCount == 0) {
      return false;
    } else {
      Draining = true;

      return true;
    }
  }

  bool OutputBuffer::FinishDraining(Size& lost) {
    SpinlockGuard guard(Lock);

    Room.WakeAll();

    if (Head != Tail) {
      return false;
    } else {
      Draining = false;
      lost = LostMessages;
      LostMessages = 0;

      return true;
    }
  }
}
