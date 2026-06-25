//===--- StringRef.h - Lightweight Non-Owning String View -----------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public lightweight non-owning string view support for the Veyra compiler
// toolchain. This type provides stable, allocation-free access to contiguous
// character sequences used throughout source management, lexing, parsing, AST
// construction, semantic analysis, diagnostics, and VIR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_BASIC_STRINGREF_H
#define VEYRA_BASIC_STRINGREF_H

#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>

namespace veyra {
namespace basic {

class StringRef final {
public:
  using size_type = std::size_t;
  static constexpr size_type npos = static_cast<size_type>(-1);

  constexpr StringRef() noexcept = default;

  constexpr StringRef(const char *data, size_type size) noexcept
      : Data_(data), Size_(size) {}

  StringRef(const char *cstr) noexcept
      : Data_(cstr), Size_(cstr ? std::strlen(cstr) : 0) {}

  StringRef(const std::string &str) noexcept
      : Data_(str.data()), Size_(str.size()) {}

  StringRef(std::string_view view) noexcept
      : Data_(view.data()), Size_(view.size()) {}

  [[nodiscard]] constexpr const char *data() const noexcept {
    return Data_;
  }

  [[nodiscard]] constexpr size_type size() const noexcept {
    return Size_;
  }

  [[nodiscard]] constexpr size_type length() const noexcept {
    return Size_;
  }

  [[nodiscard]] constexpr bool empty() const noexcept {
    return Size_ == 0;
  }

  [[nodiscard]] constexpr const char *begin() const noexcept {
    return Data_;
  }

  [[nodiscard]] constexpr const char *end() const noexcept {
    return Data_ ? (Data_ + Size_) : nullptr;
  }

  [[nodiscard]] constexpr char operator[](size_type index) const noexcept {
    return Data_[index];
  }

  [[nodiscard]] constexpr char front() const noexcept {
    return Data_[0];
  }

  [[nodiscard]] constexpr char back() const noexcept {
    return Data_[Size_ - 1];
  }

  [[nodiscard]] constexpr void clear() noexcept {
    Data_ = nullptr;
    Size_ = 0;
  }

  [[nodiscard]] constexpr bool equals(StringRef other) const noexcept {
    if (Size_ != other.Size_)
      return false;
    if (Data_ == other.Data_)
      return true;
    if (Size_ == 0)
      return true;
    return std::memcmp(Data_, other.Data_, Size_) == 0;
  }

  [[nodiscard]] bool equalsInsensitive(StringRef other) const noexcept {
    if (Size_ != other.Size_)
      return false;

    for (size_type i = 0; i < Size_; ++i) {
      if (toLowerASCII(Data_[i]) != toLowerASCII(other.Data_[i]))
        return false;
    }
    return true;
  }

  [[nodiscard]] constexpr bool startsWith(StringRef prefix) const noexcept {
    if (prefix.Size_ > Size_)
      return false;
    if (prefix.Size_ == 0)
      return true;
    return std::memcmp(Data_, prefix.Data_, prefix.Size_) == 0;
  }

  [[nodiscard]] constexpr bool endsWith(StringRef suffix) const noexcept {
    if (suffix.Size_ > Size_)
      return false;
    if (suffix.Size_ == 0)
      return true;
    return std::memcmp(Data_ + (Size_ - suffix.Size_), suffix.Data_, suffix.Size_) == 0;
  }

  [[nodiscard]] size_type find(char ch, size_type from = 0) const noexcept {
    if (!Data_ || from >= Size_)
      return npos;

    for (size_type i = from; i < Size_; ++i) {
      if (Data_[i] == ch)
        return i;
    }
    return npos;
  }

  [[nodiscard]] size_type find(StringRef needle, size_type from = 0) const noexcept {
    if (needle.Size_ == 0)
      return from <= Size_ ? from : npos;

    if (!Data_ || needle.Size_ > Size_ || from >= Size_)
      return npos;

    for (size_type i = from; i + needle.Size_ <= Size_; ++i) {
      if (std::memcmp(Data_ + i, needle.Data_, needle.Size_) == 0)
        return i;
    }

    return npos;
  }

  [[nodiscard]] size_type rfind(char ch) const noexcept {
    if (!Data_ || Size_ == 0)
      return npos;

    for (size_type i = Size_; i > 0; --i) {
      if (Data_[i - 1] == ch)
        return i - 1;
    }
    return npos;
  }

  [[nodiscard]] constexpr StringRef substr(size_type pos, size_type count = npos) const noexcept {
    if (pos >= Size_)
      return StringRef();

    const size_type remaining = Size_ - pos;
    const size_type resultSize = (count == npos || count > remaining) ? remaining : count;
    return StringRef(Data_ + pos, resultSize);
  }

  [[nodiscard]] constexpr StringRef slice(size_type start, size_type end) const noexcept {
    if (start >= Size_ || end <= start)
      return StringRef();
    if (end > Size_)
      end = Size_;
    return StringRef(Data_ + start, end - start);
  }

  [[nodiscard]] constexpr StringRef dropFront(size_type count = 1) const noexcept {
    return (count >= Size_) ? StringRef() : StringRef(Data_ + count, Size_ - count);
  }

  [[nodiscard]] constexpr StringRef dropBack(size_type count = 1) const noexcept {
    return (count >= Size_) ? StringRef() : StringRef(Data_, Size_ - count);
  }

  [[nodiscard]] constexpr StringRef takeFront(size_type count) const noexcept {
    return (count >= Size_) ? *this : StringRef(Data_, count);
  }

  [[nodiscard]] constexpr StringRef takeBack(size_type count) const noexcept {
    return (count >= Size_) ? *this : StringRef(Data_ + (Size_ - count), count);
  }

  [[nodiscard]] StringRef trimLeft() const noexcept {
    size_type i = 0;
    while (i < Size_ && isSpaceASCII(Data_[i]))
      ++i;
    return substr(i);
  }

  [[nodiscard]] StringRef trimRight() const noexcept {
    size_type i = Size_;
    while (i > 0 && isSpaceASCII(Data_[i - 1]))
      --i;
    return StringRef(Data_, i);
  }

  [[nodiscard]] StringRef trim() const noexcept {
    return trimLeft().trimRight();
  }

  [[nodiscard]] std::string str() const {
    return Data_ ? std::string(Data_, Size_) : std::string();
  }

  [[nodiscard]] std::string_view view() const noexcept {
    return Data_ ? std::string_view(Data_, Size_) : std::string_view();
  }

  [[nodiscard]] constexpr explicit operator bool() const noexcept {
    return Data_ != nullptr && Size_ != 0;
  }

  [[nodiscard]] friend constexpr bool operator==(StringRef lhs, StringRef rhs) noexcept {
    return lhs.equals(rhs);
  }

  [[nodiscard]] friend constexpr bool operator!=(StringRef lhs, StringRef rhs) noexcept {
    return !lhs.equals(rhs);
  }

  [[nodiscard]] friend bool operator<(StringRef lhs, StringRef rhs) noexcept {
    const size_type common = lhs.Size_ < rhs.Size_ ? lhs.Size_ : rhs.Size_;
    const int cmp = common == 0 ? 0 : std::memcmp(lhs.Data_, rhs.Data_, common);
    if (cmp < 0)
      return true;
    if (cmp > 0)
      return false;
    return lhs.Size_ < rhs.Size_;
  }

  [[nodiscard]] static constexpr bool isDigitASCII(char ch) noexcept {
    return ch >= '0' && ch <= '9';
  }

  [[nodiscard]] static constexpr bool isAlphaASCII(char ch) noexcept {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
  }

  [[nodiscard]] static constexpr bool isAlnumASCII(char ch) noexcept {
    return isAlphaASCII(ch) || isDigitASCII(ch);
  }

  [[nodiscard]] static constexpr bool isIdentStartASCII(char ch) noexcept {
    return isAlphaASCII(ch) || ch == '_';
  }

  [[nodiscard]] static constexpr bool isIdentContinueASCII(char ch) noexcept {
    return isAlnumASCII(ch) || ch == '_';
  }

  [[nodiscard]] static constexpr bool isSpaceASCII(char ch) noexcept {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v';
  }

  [[nodiscard]] static constexpr char toLowerASCII(char ch) noexcept {
    return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
  }

  [[nodiscard]] static constexpr char toUpperASCII(char ch) noexcept {
    return (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 'a' + 'A') : ch;
  }

private:
  const char *Data_ = nullptr;
  size_type Size_ = 0;
};

} // namespace basic
} // namespace veyra

#endif // VEYRA_BASIC_STRINGREF_H