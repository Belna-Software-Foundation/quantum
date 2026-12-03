#pragma once

#include <KernelError.hpp>
#include <TypeTraits.hpp>
#include <Utility.hpp>

namespace Kernel {
  template<typename ValueType, typename ErrorType = KernelError>
  class [[nodiscard]] Result {
    public:
      [[nodiscard]] static constexpr Result Success(ValueType value) {
        return Result(SuccessTag{}, Move(value));
      }

      [[nodiscard]] static constexpr Result Failure(ErrorType error) {
        return Result(FailureTag{}, Move(error));
      }

      Result(const Result& other) : hasValue(other.hasValue) {
        ConstructFrom(other);
      }

      Result(Result&& other) : hasValue(other.hasValue) {
        ConstructFrom(Move(other));
      }

      Result& operator=(const Result& other) {
        if (this != AddressOf(other)) {
          Destroy();

          hasValue = other.hasValue;

          ConstructFrom(other);
        }

        return *this;
      }

      Result& operator=(Result&& other) {
        if (this != AddressOf(other)) {
          Destroy();

          hasValue = other.hasValue;

          ConstructFrom(Move(other));
        }

        return *this;
      }

      ~Result()
        requires(IsTriviallyDestructible<ValueType> &&
                 IsTriviallyDestructible<ErrorType>)
      = default;

      ~Result() {
        Destroy();
      }

      [[nodiscard]] constexpr bool HasValue() const {
        return hasValue;
      }

      [[nodiscard]] constexpr bool HasError() const {
        return !hasValue;
      }

      [[nodiscard]] constexpr explicit operator bool() const {
        return hasValue;
      }

      [[nodiscard]] constexpr ValueType& GetValue() & {
        RequireValue();

        return value;
      }

      [[nodiscard]] constexpr const ValueType& GetValue() const& {
        RequireValue();

        return value;
      }

      [[nodiscard]] constexpr ValueType&& GetValue() && {
        RequireValue();

        return Move(value);
      }

      [[nodiscard]] constexpr const ErrorType& GetError() const {
        RequireError();

        return error;
      }

    private:
      struct SuccessTag {};

      struct FailureTag {};

      constexpr Result(SuccessTag, ValueType&& value)
        : value(Move(value)), hasValue(true) {}

      constexpr Result(FailureTag, ErrorType&& error)
        : error(Move(error)), hasValue(false) {}

      template<typename OtherType>
      void ConstructFrom(OtherType&& other) {
        if (hasValue) {
          new (AddressOf(value)) ValueType(Forward<OtherType>(other).value);
        } else {
          new (AddressOf(error)) ErrorType(Forward<OtherType>(other).error);
        }
      }

      void Destroy() {
        if (hasValue) {
          value.~ValueType();
        } else {
          error.~ErrorType();
        }
      }

      constexpr void RequireValue() const {
        if (!hasValue) {
          __builtin_trap();
        }
      }

      constexpr void RequireError() const {
        if (hasValue) {
          __builtin_trap();
        }
      }

      union {
          ValueType value;
          ErrorType error;
      };
      bool hasValue;
  };

  template<typename ErrorType>
  class [[nodiscard]] Result<void, ErrorType> {
    public:
      [[nodiscard]] static constexpr Result Success() {
        return Result();
      }

      [[nodiscard]] static constexpr Result Failure(ErrorType error) {
        return Result(Move(error));
      }

      [[nodiscard]] constexpr bool HasValue() const {
        return !hasError;
      }

      [[nodiscard]] constexpr bool HasError() const {
        return hasError;
      }

      [[nodiscard]] constexpr explicit operator bool() const {
        return !hasError;
      }

      [[nodiscard]] constexpr const ErrorType& GetError() const {
        if (!hasError) {
          __builtin_trap();
        }

        return error;
      }

    private:
      ErrorType error;
      bool hasError;

      constexpr Result() : error(), hasError(false) {}

      constexpr explicit Result(ErrorType&& error)
        : error(Move(error)), hasError(true) {}
  };
}
