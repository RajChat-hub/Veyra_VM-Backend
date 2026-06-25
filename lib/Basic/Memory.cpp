//===--- Memory.cpp - Compiler Memory Utilities and Arena Support ---------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of explicit memory helpers and arena allocation support for
// the Veyra compiler toolchain. This file provides byte buffer operations,
// aligned allocation, and bump-style arena allocation suitable for compiler
// front-end workloads such as lexing, parsing, AST creation, semantic state,
// and VIR construction.
//
//===----------------------------------------------------------------------===//

#include "veyra/Basic/Memory.h"

#include <algorithm>
#include <cstring>
#include <new>

namespace veyra {
namespace basic {

ByteBuffer::ByteBuffer(std::size_t size) : Data_(size) {}

ByteBuffer::ByteBuffer(const void *data, std::size_t size)
    : Data_(size) {
  if (data != nullptr && size != 0) {
    std::memcpy(Data_.data(), data, size);
  }
}

bool ByteBuffer::empty() const noexcept {
  return Data_.empty();
}

std::size_t ByteBuffer::size() const noexcept {
  return Data_.size();
}

const std::uint8_t *ByteBuffer::data() const noexcept {
  return Data_.empty() ? nullptr : Data_.data();
}

std::uint8_t *ByteBuffer::data() noexcept {
  return Data_.empty() ? nullptr : Data_.data();
}

void ByteBuffer::clear() noexcept {
  Data_.clear();
}

void ByteBuffer::resize(std::size_t size) {
  Data_.resize(size);
}

void ByteBuffer::append(const void *dataPtr, std::size_t sizeValue) {
  if (dataPtr == nullptr || sizeValue == 0)
    return;

  const auto *bytes = static_cast<const std::uint8_t *>(dataPtr);
  Data_.insert(Data_.end(), bytes, bytes + sizeValue);
}

void ByteBuffer::appendByte(std::uint8_t byte) {
  Data_.push_back(byte);
}

Arena::Block::Block(std::size_t size)
    : Memory(std::make_unique<std::uint8_t[]>(size)),
      Capacity(size),
      Used(0) {}

Arena::Arena(std::size_t blockSize)
    : DefaultBlockSize_(blockSize == 0 ? 4096 : blockSize) {}

Arena::~Arena() = default;

Arena::Block &Arena::currentBlock() {
  if (Blocks_.empty()) {
    addBlock(DefaultBlockSize_);
  }
  return Blocks_.back();
}

void Arena::addBlock(std::size_t minimumSize) {
  const std::size_t size = std::max(DefaultBlockSize_, minimumSize);
  Blocks_.emplace_back(size);
  BytesAllocated_ += size;
}

void *Arena::allocate(std::size_t size, std::size_t alignment) {
  if (size == 0)
    size = 1;

  if (alignment == 0)
    alignment = alignof(std::max_align_t);

  Block *block = &currentBlock();

  std::size_t offset = alignTo(block->Used, alignment);
  if (offset + size > block->Capacity) {
    addBlock(std::max(DefaultBlockSize_, size + alignment));
    block = &Blocks_.back();
    offset = alignTo(block->Used, alignment);
  }

  void *result = block->Memory.get() + offset;
  block->Used = offset + size;
  return result;
}

void Arena::reset() noexcept {
  for (auto &block : Blocks_) {
    block.Used = 0;
  }
}

std::size_t Arena::getBlockSize() const noexcept {
  return DefaultBlockSize_;
}

std::size_t Arena::getBlockCount() const noexcept {
  return Blocks_.size();
}

std::size_t Arena::getBytesAllocated() const noexcept {
  return BytesAllocated_;
}

Allocation::Allocation(void *ptr, std::size_t size, std::size_t alignment) noexcept
    : Ptr_(ptr), Size_(size), Alignment_(alignment) {}

void *Allocation::get() const noexcept {
  return Ptr_;
}

std::size_t Allocation::size() const noexcept {
  return Size_;
}

std::size_t Allocation::alignment() const noexcept {
  return Alignment_;
}

bool Allocation::valid() const noexcept {
  return Ptr_ != nullptr;
}

ErrorOr<Allocation> allocateAligned(std::size_t size, std::size_t alignment) {
  if (size == 0) {
    return Error::failure(
        ErrorCode::InvalidArgument,
        ErrorCategory::General,
        "allocateAligned requires a non-zero allocation size");
  }

  if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
    return Error::failure(
        ErrorCode::InvalidArgument,
        ErrorCategory::General,
        "allocateAligned requires power-of-two alignment");
  }

#if defined(__cpp_aligned_new)
  void *ptr = ::operator new(size, std::align_val_t(alignment), std::nothrow);
  if (ptr == nullptr) {
    return Error::failure(
        ErrorCode::RuntimeFailure,
        ErrorCategory::Runtime,
        "aligned allocation failed");
  }
  return Allocation(ptr, size, alignment);
#else
  if (alignment <= alignof(std::max_align_t)) {
    void *ptr = ::operator new(size, std::nothrow);
    if (ptr == nullptr) {
      return Error::failure(
          ErrorCode::RuntimeFailure,
          ErrorCategory::Runtime,
          "allocation failed");
    }
    return Allocation(ptr, size, alignment);
  }

  return Error::failure(
      ErrorCode::NotImplemented,
      ErrorCategory::Runtime,
      "over-aligned allocation is not supported by this build");
#endif
}

void deallocateAligned(Allocation allocation) noexcept {
  if (!allocation.valid())
    return;

#if defined(__cpp_aligned_new)
  ::operator delete(allocation.get(), std::align_val_t(allocation.alignment()));
#else
  ::operator delete(allocation.get());
#endif
}

} // namespace basic
} // namespace veyra