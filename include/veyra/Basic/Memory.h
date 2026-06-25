//===--- Memory.h - Compiler Memory Utilities and Arena Support -----------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public memory utility and arena allocation declarations for the Veyra
// compiler toolchain. This subsystem provides explicit, lightweight memory
// helpers for low-level compiler infrastructure, including byte buffers,
// aligned allocation, and bump-style arenas suitable for lexing, parsing,
// AST construction, semantic analysis, and VIR building.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_MEMORY_H
#define VEYRA_BASIC_MEMORY_H

#include "veyra/Basic/Error.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace veyra {
namespace basic {

[[nodiscard]] constexpr std::size_t alignTo(std::size_t value,
                                            std::size_t alignment) noexcept {
  return alignment == 0 ? value : ((value + alignment - 1) / alignment) * alignment;
}

class ByteBuffer final {
public:
  ByteBuffer() = default;
  explicit ByteBuffer(std::size_t size);
  ByteBuffer(const void *data, std::size_t size);

  [[nodiscard]] bool empty() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;

  [[nodiscard]] const std::uint8_t *data() const noexcept;
  [[nodiscard]] std::uint8_t *data() noexcept;

  void clear() noexcept;
  void resize(std::size_t size);
  void append(const void *data, std::size_t size);
  void appendByte(std::uint8_t byte);

private:
  std::vector<std::uint8_t> Data_;
};

class Arena final {
public:
  explicit Arena(std::size_t blockSize = 4096);
  ~Arena();

  Arena(const Arena &) = delete;
  Arena &operator=(const Arena &) = delete;

  Arena(Arena &&) = delete;
  Arena &operator=(Arena &&) = delete;

  [[nodiscard]] void *allocate(std::size_t size,
                               std::size_t alignment = alignof(std::max_align_t));

  template <typename T>
  [[nodiscard]] T *allocateObject() {
    return static_cast<T *>(allocate(sizeof(T), alignof(T)));
  }

  template <typename T, typename... Args>
  [[nodiscard]] T *create(Args &&...args) {
    void *mem = allocate(sizeof(T), alignof(T));
    return new (mem) T(static_cast<Args &&>(args)...);
  }

  void reset() noexcept;

  [[nodiscard]] std::size_t getBlockSize() const noexcept;
  [[nodiscard]] std::size_t getBlockCount() const noexcept;
  [[nodiscard]] std::size_t getBytesAllocated() const noexcept;

private:
  struct Block final {
    explicit Block(std::size_t size);

    std::unique_ptr<std::uint8_t[]> Memory;
    std::size_t Capacity = 0;
    std::size_t Used = 0;
  };

  [[nodiscard]] Block &currentBlock();
  void addBlock(std::size_t minimumSize);

private:
  std::size_t DefaultBlockSize_ = 4096;
  std::vector<Block> Blocks_;
  std::size_t BytesAllocated_ = 0;
};

class Allocation final {
public:
  Allocation() = default;
  Allocation(void *ptr, std::size_t size, std::size_t alignment) noexcept;

  [[nodiscard]] void *get() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;
  [[nodiscard]] std::size_t alignment() const noexcept;
  [[nodiscard]] bool valid() const noexcept;

private:
  void *Ptr_ = nullptr;
  std::size_t Size_ = 0;
  std::size_t Alignment_ = 0;
};

[[nodiscard]] ErrorOr<Allocation> allocateAligned(std::size_t size,
                                                  std::size_t alignment);

void deallocateAligned(Allocation allocation) noexcept;

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_MEMORY_H