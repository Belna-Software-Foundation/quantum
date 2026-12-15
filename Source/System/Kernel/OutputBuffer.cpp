/**
 * @file System/Kernel/OutputBuffer.cpp
 * @brief Implements the buffer that keeps the console's messages whole on
 *        their way to the sinks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <OutputBuffer.hpp>
#include <Panic.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  Size OutputBuffer::AddSink(IOutputSink& sink) {
    {
      SpinlockGuard guard(Lock);

      if (SinkCount == MaximumSinks) {
        Panic("OutputBuffer::AddSink: too many sinks");
      } else {
        Sinks[SinkCount] = &sink;
        __atomic_store_n(&SinkCount, SinkCount + 1, __ATOMIC_RELEASE);
      }
    }

    return Drain();
  }

  void OutputBuffer::BeginMessage() {
    if (!IsEmergency()) {
      Lock.Lock();

      MessageEnd = Tail;
      MessageFits = true;
    }
  }

  void OutputBuffer::Append(char character) {
    if (IsEmergency()) {
      SendCharacter(character);
    } else if (
      MessageEnd - __atomic_load_n(&Head, __ATOMIC_ACQUIRE) == Capacity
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
        __atomic_store_n(&Tail, MessageEnd, __ATOMIC_RELEASE);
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
      __atomic_store_n(&Emergency, true, __ATOMIC_RELEASE);
      SendStored();

      return LostMessages;
    }
  }

  bool OutputBuffer::IsEmergency() const {
    return __atomic_load_n(&Emergency, __ATOMIC_ACQUIRE);
  }

  void OutputBuffer::SendCharacter(char character) {
    Size count = __atomic_load_n(&SinkCount, __ATOMIC_ACQUIRE);

    for (Size index = 0; index < count; ++index) {
      Sinks[index]->Put(character);
    }
  }

  void OutputBuffer::SendStored() {
    Size end = __atomic_load_n(&Tail, __ATOMIC_ACQUIRE);
    Size position = __atomic_load_n(&Head, __ATOMIC_RELAXED);

    while (position != end) {
      SendCharacter(Characters[position % Capacity]);
      ++position;

      // Only now: almost all the time goes to waiting for the device, so an
      // emergency that cuts in there must send this character again.
      __atomic_store_n(&Head, position, __ATOMIC_RELEASE);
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
