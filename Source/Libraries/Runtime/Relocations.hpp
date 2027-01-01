/**
 * @file Libraries/Runtime/Relocations.hpp
 * @brief Declares the step that makes a program work at the address it was
 *        loaded at.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Runtime {
  /**
   * @brief Corrects every address in the program's data.
   * @details
   *   The linker writes addresses as if the program were loaded at 0, and a
   *   list of where they are. This adds the real address to each. It must run
   *   once, before anything else that uses such an address, so only the code
   *   that starts the program calls it.
   */
  void ApplyRelocations();
}
