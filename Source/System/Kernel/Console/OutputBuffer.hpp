/**
 * @file System/Kernel/Console/OutputBuffer.hpp
 * @brief Declares the buffer that keeps the console's messages whole on their
 *        way to the sinks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Console/IOutputSink.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/WaitQueue.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Collects messages and sends them to sinks one after the other.
   * @details
   *   Sinks are slow: a serial port takes milliseconds per line. So a message
   *   is first stored in memory, which is quick enough to do with interrupts
   *   disabled, and then sent with interrupts as the caller had them.
   *
   *   Only one caller sends at a time. It sends everything stored, including
   *   what others store meanwhile, so an interrupt handler or another thread
   *   that writes during that time does not send anything itself. Its message
   *   follows the ones before it instead of landing in the middle of one.
   *
   *   Storing is much faster than sending, so a thread that writes while
   *   another one sends first waits until less than @ref WaitThreshold is
   *   stored. Code with interrupts disabled can't wait: it may be an interrupt
   *   handler that interrupted the code that is sending. It uses the rest of
   *   the buffer.
   *
   *   A message that does not fit in the free part of the buffer is lost as a
   *   whole, and counted.
   *
   *   @ref BeginEmergency is the way out for code that can't rely on any of
   *   this, such as a panic.
   */
  class OutputBuffer {
    public:
      /**
       * @brief The number of characters the buffer holds. A power of 2.
       */
      static constexpr Size Capacity = 16 * 1024;

      /**
       * @brief The number of stored characters at which threads start to wait
       *        before they store more.
       */
      static constexpr Size WaitThreshold = Capacity / 2;

      /**
       * @brief The most sinks @ref AddSink accepts.
       */
      static constexpr Size MaximumSinks = 4;

      /**
       * @brief Adds a sink, and sends it what is stored.
       * @details Messages are kept until there is a sink, so the first one
       *          receives everything from before it was added. Panics if there
       *          are already @ref MaximumSinks sinks.
       * @param sink The sink. It must outlive the buffer.
       * @return The number of messages lost, as for @ref EndMessage.
       */
      [[nodiscard]] Size AddSink(IOutputSink& sink);

      /**
       * @brief Starts a message.
       * @details
       *   Takes the buffer's lock, which disables interrupts, until
       *   @ref EndMessage. Every call needs a matching one. If interrupts are
       *   enabled and the caller is a thread, it may first have to wait while
       *   another thread sends.
       */
      void BeginMessage();

      /**
       * @brief Adds a character to the message being written.
       * @param character The character.
       */
      void Append(char character);

      /**
       * @brief Ends the message, then sends what is stored, unless another
       *        caller is already sending.
       * @return
       *   The number of messages lost since this was last reported, for the
       *   caller to write a note about. Always 0 if messages are still waiting
       *   to be sent, since the note might not fit either.
       */
      [[nodiscard]] Size EndMessage();

      /**
       * @brief Sends what is stored, and from now on sends every character
       *        right away, without taking the lock.
       * @details
       *   For code that stops the kernel. It may have interrupted code that
       *   holds the lock or is sending, which will never finish, so it can't
       *   wait for it. A message cut off while being sent is continued; one cut
       *   off while being stored is dropped.
       *
       *   There is no way back. Call it with interrupts disabled, and don't
       *   return to the interrupted code. Further calls do nothing.
       * @return The number of messages lost and not reported yet.
       */
      [[nodiscard]] Size BeginEmergency();

    private:
      static_assert(
        (Capacity & (Capacity - 1)) == 0,
        "positions wrap around, so Capacity must be a power of 2"
      );

      /**
       * @brief Returns whether @ref BeginEmergency was called.
       * @return `true` if it was.
       */
      [[nodiscard]] bool IsEmergency() const;

      /**
       * @brief Returns whether a thread should wait before it stores more.
       * @details @ref Lock must be held.
       * @return `true` if another caller is sending and is far behind.
       */
      [[nodiscard]] bool IsBehind() const;

      /**
       * @brief Sends a character to every sink.
       * @param character The character.
       */
      void SendCharacter(char character);

      /**
       * @brief Sends the messages that are stored at the time of the call.
       * @details Only for the one caller that is sending, or an emergency.
       */
      void SendStored();

      /**
       * @brief Sends messages until none are left, unless another caller is
       *        already doing so or there is no sink.
       * @return The number of messages lost, as for @ref EndMessage.
       */
      Size Drain();

      /**
       * @brief Makes the caller the one that sends.
       * @return `false` if there already is one, or there is no sink.
       */
      bool StartDraining();

      /**
       * @brief Stops being the one that sends, if nothing is left to send, and
       *        wakes the threads that wait for room.
       * @details Checks and stops under the lock, so that no message can be
       *          stored in between and be left behind.
       * @param lost Receives the number of messages lost, if successful.
       * @return `false` if there are messages left to send.
       */
      bool FinishDraining(Size& lost);

      /**
       * @brief Protects every member, except where it says otherwise.
       */
      Spinlock Lock;

      /**
       * @brief The threads that wait until fewer characters are stored.
       */
      WaitQueue Room {Lock};

      /**
       * @brief The position of the next character to send.
       * @details
       *   Positions count all characters ever stored, and wrap around; the
       *   remainder by @ref Capacity is the place in @ref Characters.
       *
       *   Written without the lock, by the one caller that is sending. Accessed
       *   atomically.
       */
      Size Head = 0;

      /**
       * @brief The position after the last complete message.
       * @details Read without the lock by the one caller that is sending.
       *          Accessed atomically.
       */
      Size Tail = 0;

      /**
       * @brief The position after the last character of the message being
       *        written.
       */
      Size MessageEnd = 0;

      /**
       * @brief Whether the message being written has fit so far.
       */
      bool MessageFits = false;

      /**
       * @brief Whether a caller is sending.
       */
      bool Draining = false;

      /**
       * @brief Whether @ref BeginEmergency was called. Accessed atomically,
       *        without the lock.
       */
      bool Emergency = false;

      /**
       * @brief The number of messages lost and not reported yet.
       */
      Size LostMessages = 0;

      /**
       * @brief The number of sinks. Read without the lock; accessed atomically.
       */
      Size SinkCount = 0;

      /**
       * @brief The sinks, of which the first @ref SinkCount are set and no
       *        longer change.
       */
      IOutputSink* Sinks[MaximumSinks] = {};

      /**
       * @brief The stored characters.
       * @details Those from @ref Head to @ref Tail don't change, so they are
       *          read without the lock.
       */
      char Characters[Capacity] = {};
  };
}
