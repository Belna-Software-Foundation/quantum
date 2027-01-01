/**
 * @file Libraries/Runtime/Program.hpp
 * @brief Declares what a program starts with, and the function it has to have.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <ObjectHandle.hpp>
#include <Types.hpp>

namespace Runtime {
  /**
   * @brief The kernel objects a program can use from the start. All others are
   *        opened through these.
   */
  struct StartingObjects {
      /**
       * @brief Where the program writes its messages. May have no handle.
       */
      ObjectHandle Console;

      /**
       * @brief The folder with the files the program can use. May have no
       *        handle.
       */
      ObjectHandle Files;
  };
}

/**
 * @brief Does the program's work. Each program implements this.
 * @details The program ends when it returns.
 * @param objects What the program starts with.
 * @return How it went, 0 if all is well; see @ref Runtime::Exit.
 */
UInt32 Main(Runtime::StartingObjects& objects);
