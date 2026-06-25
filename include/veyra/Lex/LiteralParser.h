//===--- LiteralParser.h - Literal Decoding and Validation ----------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public literal decoding and validation declarations for the Veyra compiler
// toolchain. This subsystem parses already-lexed literal token text into
// semantic-ready values such as integers, floating-point values, and decoded
// strings. It is intentionally separate from raw tokenization so lexing stays
// simple and semantic literal handling remains reusable by the parser, sema,
// constant evaluation, and later IR lowering stages.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_LEX_LITERALPARSER_H
#define VEYRA_LEX_LITERALPARSER_H

#include "veyra/Basic/Error.h"
#include "veyra/Basic/StringRef.h"
#include "veyra/Lex/Token.h"

#include <cstdint>
#include <string>

namespace veyra {
namespace lex {

struct ParsedIntegerLiteral final {
  std::uint64_t Value = 0;
  bool Overflowed = false;
  bool Valid = false;
};

struct ParsedFloatLiteral final {
  double Value = 0.0;
  bool Overflowed = false;
  bool Valid = false;
};

struct ParsedStringLiteral final {
  std::string Value;
  bool Valid = false;
};

class LiteralParser final {
public:
  LiteralParser() = delete;

  [[nodiscard]] static basic::ErrorOr<ParsedIntegerLiteral>
  parseIntegerLiteral(basic::StringRef text);

  [[nodiscard]] static basic::ErrorOr<ParsedIntegerLiteral>
  parseIntegerLiteral(const Token &token);

  [[nodiscard]] static basic::ErrorOr<ParsedFloatLiteral>
  parseFloatLiteral(basic::StringRef text);

  [[nodiscard]] static basic::ErrorOr<ParsedFloatLiteral>
  parseFloatLiteral(const Token &token);

  [[nodiscard]] static basic::ErrorOr<ParsedStringLiteral>
  parseStringLiteral(basic::StringRef text);

  [[nodiscard]] static basic::ErrorOr<ParsedStringLiteral>
  parseStringLiteral(const Token &token);

  [[nodiscard]] static bool isIntegerLiteralToken(TokenKind kind) noexcept;
  [[nodiscard]] static bool isFloatLiteralToken(TokenKind kind) noexcept;
  [[nodiscard]] static bool isStringLiteralToken(TokenKind kind) noexcept;
};

} // namespace lex
} // namespace veyra

#endif // VEYRA_LEX_LITERALPARSER_H