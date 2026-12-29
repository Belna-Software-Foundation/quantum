/**
 * @file System/Kernel/Base/Result.hpp
 * @brief Implements @ref Kernel::Result, a value or an error, for fallible
 *        kernel operations.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Error.hpp>
#include <Base/Macros.hpp>
#include <Base/New.hpp>
#include <Base/TypeTraits.hpp>
#include <Base/Utility.hpp>

namespace Kernel {
  /**
   * @brief Holds either a value of `ValueType` or an error of `ErrorType`.
   * @details Created with @ref Success or @ref Failure. Reading the value of a
   *          failed result, or the error of a successful one, traps.
   * @tparam ValueType The type of the value on success.
   * @tparam ErrorType The type of the error on failure.
   */
  template<typename ValueType, typename ErrorType = Error>
  class [[nodiscard]] Result {
    public:
      /**
       * @brief Creates a successful result holding a value.
       * @param value The value to hold.
       * @return A result holding `value`.
       */
      [[nodiscard]] static constexpr Result Success(ValueType value) {
        return Result(SuccessTag {}, Move(value));
      }

      /**
       * @brief Creates a failed result holding an error.
       * @param error The error to hold.
       * @return A result holding `error`.
       */
      [[nodiscard]] static constexpr Result Failure(ErrorType error) {
        return Result(FailureTag {}, Move(error));
      }

      /**
       * @brief Copies the value or error of another result.
       * @param other The result to copy.
       */
      Result(const Result& other) : HoldsValue(other.HoldsValue) {
        ConstructFrom(other);
      }

      /**
       * @brief Moves the value or error out of another result.
       * @param other The result to move from.
       */
      Result(Result&& other) : HoldsValue(other.HoldsValue) {
        ConstructFrom(Move(other));
      }

      /**
       * @brief Destroys the held value or error, then copies `other`'s.
       * @param other The result to copy.
       * @return This result.
       */
      Result& operator=(const Result& other) {
        if (this != AddressOf(other)) {
          Destroy();

          HoldsValue = other.HoldsValue;

          ConstructFrom(other);
        }

        return *this;
      }

      /**
       * @brief Destroys the held value or error, then moves in `other`'s.
       * @param other The result to move from.
       * @return This result.
       */
      Result& operator=(Result&& other) {
        if (this != AddressOf(other)) {
          Destroy();

          HoldsValue = other.HoldsValue;

          ConstructFrom(Move(other));
        }

        return *this;
      }

      ~Result()
        requires(IsTriviallyDestructible<ValueType> &&
                 IsTriviallyDestructible<ErrorType>)
      = default;

      /**
       * @brief Destroys the held value or error.
       * @details Used only when `ValueType` or `ErrorType` is not trivially
       *          destructible; otherwise the destructor is defaulted.
       */
      ~Result() {
        Destroy();
      }

      /**
       * @brief Tells whether the result holds a value.
       * @return `true` on success.
       */
      [[nodiscard]] constexpr bool HasValue() const {
        return HoldsValue;
      }

      /**
       * @brief Tells whether the result holds an error.
       * @return `true` on failure.
       */
      [[nodiscard]] constexpr bool HasError() const {
        return !HoldsValue;
      }

      /**
       * @brief Tells whether the result holds a value.
       * @return `true` on success.
       */
      [[nodiscard]] constexpr explicit operator bool() const {
        return HoldsValue;
      }

      /**
       * @brief Returns the held value. Traps if the result holds an error.
       * @return The value.
       */
      [[nodiscard]] constexpr ValueType& GetValue() & {
        RequireValue();

        return Value;
      }

      /**
       * @brief Returns the held value. Traps if the result holds an error.
       * @return The value.
       */
      [[nodiscard]] constexpr const ValueType& GetValue() const& {
        RequireValue();

        return Value;
      }

      /**
       * @brief Moves the held value out of an rvalue result. Traps if the
       *        result holds an error.
       * @return The value, as an rvalue reference.
       */
      [[nodiscard]] constexpr ValueType&& GetValue() && {
        RequireValue();

        return Move(Value);
      }

      /**
       * @brief Returns the held error. Traps if the result holds a value.
       * @return The error.
       */
      [[nodiscard]] constexpr const ErrorType& GetError() const {
        RequireError();

        return ErrorCode;
      }

    private:
      /**
       * @brief Selects the private constructor that holds a value.
       */
      struct SuccessTag {};

      /**
       * @brief Selects the private constructor that holds an error.
       */
      struct FailureTag {};

      /**
       * @brief Creates a result holding a value; used by @ref Success.
       * @param value The value to move in.
       */
      constexpr Result(SuccessTag, ValueType&& value)
        : Value(Move(value)), HoldsValue(true) {}

      /**
       * @brief Creates a result holding an error; used by @ref Failure.
       * @param error The error to move in.
       */
      constexpr Result(FailureTag, ErrorType&& error)
        : ErrorCode(Move(error)), HoldsValue(false) {}

      /**
       * @brief Constructs this result's value or error from other's.
       * @details @ref HoldsValue must already be set to `other`'s. Nothing may
       *          be alive in the union.
       * @tparam OtherType A @ref Result reference: copies from an lvalue, moves
       *                   from an rvalue.
       * @param other The result to copy or move from.
       */
      template<typename OtherType>
      void ConstructFrom(OtherType&& other) {
        if (HoldsValue) {
          new (AddressOf(Value)) ValueType(Forward<OtherType>(other).Value);
        } else {
          new (AddressOf(ErrorCode))
            ErrorType(Forward<OtherType>(other).ErrorCode);
        }
      }

      /**
       * @brief Destroys whichever of @ref Value or @ref ErrorCode is alive.
       */
      void Destroy() {
        if (HoldsValue) {
          Value.~ValueType();
        } else {
          ErrorCode.~ErrorType();
        }
      }

      /**
       * @brief Traps unless the result holds a value.
       */
      constexpr void RequireValue() const {
        if (!HoldsValue) {
          Q_TRAP();
        }
      }

      /**
       * @brief Traps unless the result holds an error.
       */
      constexpr void RequireError() const {
        if (HoldsValue) {
          Q_TRAP();
        }
      }

      union {
          /**
           * @brief The value; alive when @ref HoldsValue is `true`.
           */
          ValueType Value;
          /**
           * @brief The error; alive when @ref HoldsValue is `false`.
           */
          ErrorType ErrorCode;
      };
      /**
       * @brief Whether the union holds @ref Value (`true`) or @ref ErrorCode
       *        (`false`).
       */
      bool HoldsValue;
  };

  /**
   * @brief A @ref Result for operations that produce no value: success, or an
   *        error of `ErrorType`.
   * @tparam ErrorType The type of the error on failure.
   */
  template<typename ErrorType>
  class [[nodiscard]] Result<void, ErrorType> {
    public:
      /**
       * @brief Creates a successful result.
       * @return A result holding no error.
       */
      [[nodiscard]] static constexpr Result Success() {
        return Result();
      }

      /**
       * @brief Creates a failed result holding an error.
       * @param error The error to hold.
       * @return A result holding `error`.
       */
      [[nodiscard]] static constexpr Result Failure(ErrorType error) {
        return Result(Move(error));
      }

      /**
       * @brief Tells whether the operation succeeded.
       * @return `true` on success.
       */
      [[nodiscard]] constexpr bool HasValue() const {
        return !HoldsError;
      }

      /**
       * @brief Tells whether the result holds an error.
       * @return `true` on failure.
       */
      [[nodiscard]] constexpr bool HasError() const {
        return HoldsError;
      }

      /**
       * @brief Tells whether the operation succeeded.
       * @return `true` on success.
       */
      [[nodiscard]] constexpr explicit operator bool() const {
        return !HoldsError;
      }

      /**
       * @brief Returns the held error. Traps if the result is a success.
       * @return The error.
       */
      [[nodiscard]] constexpr const ErrorType& GetError() const {
        if (!HoldsError) {
          Q_TRAP();
        } else {
          return ErrorCode;
        }
      }

    private:
      /**
       * @brief The error; value-initialized and unused on success.
       */
      ErrorType ErrorCode;
      /**
       * @brief Whether the result holds an error.
       */
      bool HoldsError;

      /**
       * @brief Creates a successful result; used by @ref Success.
       */
      constexpr Result() : ErrorCode(), HoldsError(false) {}

      /**
       * @brief Creates a result holding an error; used by @ref Failure.
       * @param error The error to move in.
       */
      constexpr explicit Result(ErrorType&& error)
        : ErrorCode(Move(error)), HoldsError(true) {}
  };
}
