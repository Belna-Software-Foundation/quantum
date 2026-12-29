/**
 * @file System/Kernel/Base/Macros.hpp
 * @brief Defines short names for compiler attributes and builtins.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

/**
 * @brief Marks a function inline and asks the compiler to always inline it.
 */
#define Q_ALWAYS_INLINE [[gnu::always_inline]] inline

/**
 * @brief Lays out a type without padding between its members.
 */
#define Q_PACKED [[gnu::packed]]

/**
 * @brief Places a function or variable in a named section.
 * @param SectionName The section's name, as a string literal.
 */
#define Q_SECTION(SectionName) [[gnu::section(SectionName)]]

/**
 * @brief Tells the compiler that control never reaches this point.
 * @details Reaching it anyway is undefined behavior.
 */
#define Q_UNREACHABLE() __builtin_unreachable()

/**
 * @brief Stops right here with an invalid instruction, and never continues.
 * @details The processor raises an exception, which the kernel reports with
 *          the address of the instruction. For checks in code too basic to
 *          use @ref Kernel::Panic, which says what went wrong.
 */
#define Q_TRAP() __builtin_trap()

/**
 * @brief Helper for @ref Q_STRINGIFY; turns its argument into a string literal
 *        without expanding it.
 * @param Text The tokens to stringify.
 */
#define Q_STRINGIFY_DETAIL(Text) #Text

/**
 * @brief Turns its argument into a string literal after macro expansion.
 * @param Text The tokens to expand and stringify.
 */
#define Q_STRINGIFY(Text) Q_STRINGIFY_DETAIL(Text)
