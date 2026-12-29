/**
 * @file System/Kernel/Console/IOutputSink.hpp
 * @brief Defines the interface of a place console output is sent to.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief A place console output is sent to, such as a serial port.
   * @details
   *   A sink only has to accept characters one at a time; the console does the
   *   formatting. Pass a sink to @ref AddOutputSink to start sending it output.
   *
   *   Sinks are global objects and are never destroyed through this interface,
   *   so its destructor is protected rather than virtual.
   */
  class IOutputSink {
    public:
      /**
       * @brief Outputs one character.
       * @details
       *   A line ends with a single `\n`. A device that needs something else to
       *   start a new line, such as `\r\n`, translates it here.
       *
       *   Called from panics and exception handlers as well as ordinary code,
       *   so it must work with interrupts disabled, and must not allocate
       *   memory, take a lock or write to the console itself. The console
       *   makes one call at a time, except that a panic can interrupt a call,
       *   which then never finishes.
       * @param character The character to output.
       */
      virtual void Put(char character) = 0;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~IOutputSink() = default;
  };
}
