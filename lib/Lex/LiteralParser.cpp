//===--- LiteralParser.cpp - Literal Decoding and Validation --------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of literal decoding and validation for the Veyra compiler
// toolchain. This file parses already-lexed literal token text into
// semantic-ready values such as integers, floating-point values, and decoded
// strings. It remains intentionally separate from raw tokenization so that
// literal semantics are reusable by parsing, semantic analysis, constant
// evaluation, and later VIR / LLVM lowering stages.
//
//===----------------------------------------------------------------------===//

#include "veyra/Lex/LiteralParser.h"

#include <cerrno>
#include <cstdlib>
#include <limits>

namespace veyra {
namespace lex {

namespace {

[[nodiscard]] basic::Error makeLiteralError(basic::ErrorCode code,
                                            const char *message) {
  return basic::Error::failure(code,
                               basic::getCategoryForErrorCode(code),
                               message ? std::string(message)
                                       : std::string("literal parsing failed"));
}

} // namespace

basic::ErrorOr<ParsedIntegerLiteral>
LiteralParser::parseIntegerLiteral(basic::StringRef text) {
  if (text.empty()) {
    return makeLiteralError(basic::ErrorCode::InvalidArgument,
                            "integer literal text cannot be empty");
  }

  ParsedIntegerLiteral result;
  std::uint64_t value = 0;

  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    if (!basic::StringRef::isDigitASCII(ch)) {
      return makeLiteralError(basic::ErrorCode::InvalidNumberLiteral,
                              "integer literal contains a non-digit character");
    }

    const std::uint64_t digit = static_cast<std::uint64_t>(ch - '0');
    if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / 10u) {
      result.Overflowed = true;
      result.Valid = false;
      return makeLiteralError(basic::ErrorCode::InvalidNumberLiteral,
                              "integer literal overflows 64-bit unsigned range");
    }

    value = (value * 10u) + digit;
  }

  result.Value = value;
  result.Overflowed = false;
  result.Valid = true;
  return result;
}

basic::ErrorOr<ParsedIntegerLiteral>
LiteralParser::parseIntegerLiteral(const Token &token) {
  if (!isIntegerLiteralToken(token.getKind())) {
    return makeLiteralError(basic::ErrorCode::InvalidArgument,
                            "token is not an integer literal token");
  }

  return parseIntegerLiteral(token.getText());
}

basic::ErrorOr<ParsedFloatLiteral>
LiteralParser::parseFloatLiteral(basic::StringRef text) {
  if (text.empty()) {
    return makeLiteralError(basic::ErrorCode::InvalidArgument,
                            "float literal text cannot be empty");
  }

  bool sawDot = false;
  bool sawDigit = false;

  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    if (basic::StringRef::isDigitASCII(ch)) {
      sawDigit = true;
      continue;
    }

    if (ch == '.') {
      if (sawDot) {
        return makeLiteralError(basic::ErrorCode::InvalidNumberLiteral,
                                "float literal contains more than one decimal point");
      }
      sawDot = true;
      continue;
    }

    return makeLiteralError(basic::ErrorCode::InvalidNumberLiteral,
                            "float literal contains an invalid character");
  }

  if (!sawDigit || !sawDot) {
    return makeLiteralError(basic::ErrorCode::InvalidNumberLiteral,
                            "float literal is not in valid decimal form");
  }

  const std::string temp = text.str();
  char *endPtr = nullptr;
  errno = 0;
  const double value = std::strtod(temp.c_str(), &endPtr);

  if (endPtr == temp.c_str() || *endPtr != '\0') {
    return makeLiteralError(basic::ErrorCode::InvalidNumberLiteral,
                            "float literal could not be parsed completely");
  }

  ParsedFloatLiteral result;
  result.Value = value;
  result.Overflowed = (errno == ERANGE);
  result.Valid = !result.Overflowed;

  if (result.Overflowed) {
    return makeLiteralError(basic::ErrorCode::InvalidNumberLiteral,
                            "float literal is out of representable range");
  }

  return result;
}

basic::ErrorOr<ParsedFloatLiteral>
LiteralParser::parseFloatLiteral(const Token &token) {
  if (!isFloatLiteralToken(token.getKind())) {
    return makeLiteralError(basic::ErrorCode::InvalidArgument,
                            "token is not a float literal token");
  }

  return parseFloatLiteral(token.getText());
}

basic::ErrorOr<ParsedStringLiteral>
LiteralParser::parseStringLiteral(basic::StringRef text) {
  if (text.size() < 2) {
    return makeLiteralError(basic::ErrorCode::UnterminatedString,
                            "string literal is too short");
  }

  if (text.front() != '"' || text.back() != '"') {
    return makeLiteralError(basic::ErrorCode::UnterminatedString,
                            "string literal must begin and end with double quotes");
  }

  ParsedStringLiteral result;
  result.Value.reserve(text.size() >= 2 ? text.size() - 2 : 0);

  for (std::size_t i = 1; i + 1 < text.size(); ++i) {
    const char ch = text[i];

    if (ch == '\\') {
      ++i;
      if (i + 1 > text.size()) {
        return makeLiteralError(basic::ErrorCode::InvalidEscapeSequence,
                                "string literal ends with incomplete escape sequence");
      }

      const char esc = text[i];
      switch (esc) {
        case '"':
          result.Value.push_back('"');
          break;
        case '\\':
          result.Value.push_back('\\');
          break;
        case 'n':
          result.Value.push_back('\n');
          break;
        case 'r':
          result.Value.push_back('\r');
          break;
        case 't':
          result.Value.push_back('\t');
          break;
        case '0':
          result.Value.push_back('\0');
          break;
        default:
          return makeLiteralError(basic::ErrorCode::InvalidEscapeSequence,
                                  "string literal contains an invalid escape sequence");
      }

      continue;
    }

    if (ch == '\n' || ch == '\r') {
      return makeLiteralError(basic::ErrorCode::UnterminatedString,
                              "string literal cannot contain raw newline characters");
    }

    result.Value.push_back(ch);
  }

  result.Valid = true;
  return result;
}

basic::ErrorOr<ParsedStringLiteral>
LiteralParser::parseStringLiteral(const Token &token) {
  if (!isStringLiteralToken(token.getKind())) {
    return makeLiteralError(basic::ErrorCode::InvalidArgument,
                            "token is not a string literal token");
  }

  return parseStringLiteral(token.getText());
}

bool LiteralParser::isIntegerLiteralToken(TokenKind kind) noexcept {
  return kind == TokenKind::IntegerLiteral;
}

bool LiteralParser::isFloatLiteralToken(TokenKind kind) noexcept {
  return kind == TokenKind::FloatLiteral;
}

bool LiteralParser::isStringLiteralToken(TokenKind kind) noexcept {
  return kind == TokenKind::StringLiteral;
}

} // namespace lex
} // namespace veyra