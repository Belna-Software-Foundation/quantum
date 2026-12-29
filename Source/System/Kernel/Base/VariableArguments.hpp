/**
 * @file System/Kernel/Base/VariableArguments.hpp
 * @brief Defines access to the arguments of functions that take any number
 *        of them.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

/**
 * @brief Starts reading the arguments passed for a function's `...`.
 * @details
 *   Only for use in the function that has the `...`. That function must use
 *   @ref VA_END before it returns:
 *
 *   ```cpp
 *   int Sum(int count, ...) {
 *     VariableArguments arguments;
 *     int sum = 0;
 *
 *     VA_START(arguments, count);
 *
 *     for (; count > 0; --count) {
 *       sum += VA_ARG(arguments, int);
 *     }
 *
 *     VA_END(arguments);
 *
 *     return sum;
 *   }
 *   ```
 * @param List The @ref Kernel::VariableArguments to set up.
 * @param LastParameter The name of the last parameter before the `...`.
 */
#define VA_START(List, LastParameter) \
  __builtin_va_start(List, LastParameter)

/**
 * @brief Ends what @ref VA_START started, in the same function.
 * @param List The @ref Kernel::VariableArguments. Don't use it afterwards.
 */
#define VA_END(List) __builtin_va_end(List)

/**
 * @brief Reads the next argument and moves on to the one after it.
 * @details
 *   Gives the argument's value. Nothing records how many arguments there are or
 *   what types they have. Reading one too many, or as the wrong type, is
 *   undefined behavior, so the function needs another way to know, such as a
 *   format string.
 * @param List The @ref Kernel::VariableArguments to read from.
 * @param Type
 *   The argument's type. Integers smaller than `int`, such as `char` and
 *   `bool`, are passed as `int`, and `float` is passed as `double`; read them
 *   as that.
 */
#define VA_ARG(List, Type) __builtin_va_arg(List, Type)

namespace Kernel {
  /**
   * @brief The arguments passed for a function's `...` that are still to be
   *        read.
   * @details Set up by @ref VA_START. To let another function read from it,
   *          pass it by reference, so that the caller carries on after the last
   *          argument read.
   */
  using VariableArguments = __builtin_va_list;
}
