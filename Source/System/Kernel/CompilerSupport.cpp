#include <Types.hpp>

extern "C" {
  void* memcpy(void* destination, const void* source, Size count) {
    auto* destinationBytes = static_cast<UInt8*>(destination);
    const auto* sourceBytes = static_cast<const UInt8*>(source);

    for (Size index = 0; index < count; ++index) {
      destinationBytes[index] = sourceBytes[index];
    }

    return destination;
  }

  void* memmove(void* destination, const void* source, Size count) {
    auto* destinationBytes = static_cast<UInt8*>(destination);
    const auto* sourceBytes = static_cast<const UInt8*>(source);

    if (destinationBytes < sourceBytes) {
      for (Size index = 0; index < count; ++index) {
        destinationBytes[index] = sourceBytes[index];
      }
    } else {
      for (Size index = count; index > 0; --index) {
        destinationBytes[index - 1] = sourceBytes[index - 1];
      }
    }

    return destination;
  }

  void* memset(void* destination, int value, Size count) {
    auto* destinationBytes = static_cast<UInt8*>(destination);

    for (Size index = 0; index < count; ++index) {
      destinationBytes[index] = static_cast<UInt8>(value);
    }

    return destination;
  }

  int memcmp(const void* left, const void* right, Size count) {
    const auto* leftBytes = static_cast<const UInt8*>(left);
    const auto* rightBytes = static_cast<const UInt8*>(right);

    for (Size index = 0; index < count; ++index) {
      if (leftBytes[index] != rightBytes[index]) {
        return leftBytes[index] < rightBytes[index] ? -1 : 1;
      }
    }

    return 0;
  }
}

extern "C++" {
  [[nodiscard]] inline void* operator new(Size, void* storage) noexcept {
    return storage;
  }

  inline void operator delete(void*, void*) noexcept {}
}
