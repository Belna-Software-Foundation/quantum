/**
 * @file Libraries/KernelInterface/Handle.hpp
 * @brief Defines the numbers programs use for kernel objects, and what a
 *        program may do with one.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The number a program uses for an object in the kernel.
   * @details It means something only to the program it was given to. Another
   *          program can have the same number for another object.
   */
  enum class Handle : UInt32 {
    /**
     * @brief Never a valid handle.
     */
    None = 0
  };

  /**
   * @brief What a program may do with an object through one of its handles.
   * @details Two handles to the same object can have different rights.
   */
  struct HandleRights {
      /**
       * @brief Whether it may read from the object, or open what it leads to.
       */
      bool Read = false;

      /**
       * @brief Whether it may write to the object.
       */
      bool Write = false;

      /**
       * @brief Tells whether these rights are enough for something.
       * @param needed The rights it takes.
       * @return `true` if all of them are here.
       */
      [[nodiscard]] constexpr bool Include(HandleRights needed) const {
        return (Read || !needed.Read) && (Write || !needed.Write);
      }
  };
}
