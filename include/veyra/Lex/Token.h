//===--- Token.h - Lexical Token Model ------------------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public lexical token declarations for the Veyra compiler toolchain. This
// subsystem defines the stable token kind universe, token category queries,
// token spelling interfaces, and source-attached token objects used by the
// lexer, parser, diagnostics, semantic analysis, and later IR lowering.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_LEX_TOKEN_H
#define VEYRA_LEX_TOKEN_H

#include "veyra/Basic/SourceLocation.h"
#include "veyra/Basic/StringRef.h"

#include <cstdint>
#include <string>

namespace veyra {
namespace lex {

enum class TokenKind : std::uint16_t {
#define VEYRA_TOKEN(KIND, SPELLING) KIND,
#include "veyra/Lex/TokenKinds.def"
};

class Token final {
public:
  Token() = default;

  Token(TokenKind kind,
        basic::SourceLocation location,
        basic::SourceRange range,
        basic::StringRef text) noexcept
      : Kind_(kind),
        Location_(location),
        Range_(range),
        Text_(text) {}

  [[nodiscard]] TokenKind getKind() const noexcept {
    return Kind_;
  }

  void setKind(TokenKind kind) noexcept {
    Kind_ = kind;
  }

  [[nodiscard]] const basic::SourceLocation &getLocation() const noexcept {
    return Location_;
  }

  void setLocation(basic::SourceLocation location) noexcept {
    Location_ = location;
  }

  [[nodiscard]] const basic::SourceRange &getRange() const noexcept {
    return Range_;
  }

  void setRange(basic::SourceRange range) noexcept {
    Range_ = range;
  }

  [[nodiscard]] basic::StringRef getText() const noexcept {
    return Text_;
  }

  void setText(basic::StringRef text) noexcept {
    Text_ = text;
  }

  [[nodiscard]] bool is(TokenKind kind) const noexcept {
    return Kind_ == kind;
  }

  [[nodiscard]] bool isNot(TokenKind kind) const noexcept {
    return Kind_ != kind;
  }

  [[nodiscard]] bool isValid() const noexcept {
    return Kind_ != TokenKind::Unknown && Kind_ != TokenKind::Error;
  }

  [[nodiscard]] bool isError() const noexcept {
    return Kind_ == TokenKind::Error;
  }

  [[nodiscard]] bool isEOF() const noexcept {
    return Kind_ == TokenKind::EndOfFile;
  }

  [[nodiscard]] bool hasText() const noexcept {
    return !Text_.empty();
  }

  [[nodiscard]] std::string textStr() const {
    return Text_.str();
  }

private:
  TokenKind Kind_ = TokenKind::Unknown;
  basic::SourceLocation Location_;
  basic::SourceRange Range_;
  basic::StringRef Text_;
};

[[nodiscard]] const char *getTokenKindName(TokenKind kind) noexcept;
[[nodiscard]] const char *getTokenKindSpelling(TokenKind kind) noexcept;

[[nodiscard]] bool isKeyword(TokenKind kind) noexcept;
[[nodiscard]] bool isReservedKeyword(TokenKind kind) noexcept;
[[nodiscard]] bool isPunctuator(TokenKind kind) noexcept;
[[nodiscard]] bool isOperator(TokenKind kind) noexcept;
[[nodiscard]] bool isLiteral(TokenKind kind) noexcept;
[[nodiscard]] bool isBuiltinTypeKeyword(TokenKind kind) noexcept;

[[nodiscard]] bool isIdentifierLike(TokenKind kind) noexcept;
[[nodiscard]] bool isDeclStarter(TokenKind kind) noexcept;
[[nodiscard]] bool isStmtStarter(TokenKind kind) noexcept;
[[nodiscard]] bool isExprStarter(TokenKind kind) noexcept;
[[nodiscard]] bool isTypeStarter(TokenKind kind) noexcept;

[[nodiscard]] TokenKind classifyKeyword(basic::StringRef text) noexcept;

[[nodiscard]] std::string formatToken(const Token &token);

} // namespace lex
} // namespace veyra

#endif // VEYRA_LEX_TOKEN_H