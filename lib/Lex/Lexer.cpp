//===--- Lexer.cpp - Veyra Source Lexer -----------------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of source-buffer tokenization for the Veyra compiler
// toolchain. This file turns Veyra source text into source-attached tokens
// suitable for parsing, diagnostics, semantic analysis, and later lowering
// stages. The lexer implements the locked Veyra v0.1 grammar surface with
// keyword classification, literal scanning, comment skipping, punctuator and
// operator recognition, and diagnostic-backed error token production.
//
//===----------------------------------------------------------------------===//

#include "veyra/Lex/Lexer.h"

namespace veyra {
namespace lex {

Lexer::Lexer(basic::SourceManager &sourceManager,
             basic::DiagnosticEngine &diagnostics,
             basic::FileID fileID)
    : SourceManager_(sourceManager),
      Diagnostics_(diagnostics),
      FileID_(fileID),
      Buffer_(sourceManager.getBuffer(fileID)),
      Offset_(0) {}

basic::FileID Lexer::getFileID() const noexcept {
  return FileID_;
}

basic::StringRef Lexer::getBuffer() const noexcept {
  return Buffer_;
}

std::size_t Lexer::getBufferSize() const noexcept {
  return Buffer_.size();
}

std::uint32_t Lexer::getCurrentOffset() const noexcept {
  return Offset_;
}

bool Lexer::isAtEnd() const noexcept {
  return Offset_ >= Buffer_.size();
}

void Lexer::reset() noexcept {
  Offset_ = 0;
}

void Lexer::resetToOffset(std::uint32_t offset) noexcept {
  Offset_ = offset <= Buffer_.size()
              ? offset
              : static_cast<std::uint32_t>(Buffer_.size());
}

char Lexer::currentChar() const noexcept {
  return isAtEnd() ? '\0' : Buffer_[Offset_];
}

char Lexer::peekChar(std::uint32_t lookahead) const noexcept {
  const std::size_t index = static_cast<std::size_t>(Offset_) + lookahead;
  return index < Buffer_.size() ? Buffer_[index] : '\0';
}

bool Lexer::match(char ch) noexcept {
  if (currentChar() != ch)
    return false;
  advance();
  return true;
}

bool Lexer::startsWith(const char *text) const noexcept {
  if (text == nullptr)
    return false;

  std::size_t i = 0;
  while (text[i] != '\0') {
    const std::size_t index = static_cast<std::size_t>(Offset_) + i;
    if (index >= Buffer_.size() || Buffer_[index] != text[i])
      return false;
    ++i;
  }
  return true;
}

void Lexer::advance(std::uint32_t count) noexcept {
  const std::size_t next = static_cast<std::size_t>(Offset_) + count;
  Offset_ = next < Buffer_.size()
              ? static_cast<std::uint32_t>(next)
              : static_cast<std::uint32_t>(Buffer_.size());
}

Token Lexer::makeToken(TokenKind kind,
                       std::uint32_t beginOffset,
                       std::uint32_t endOffset) {
  auto rangeOrErr = SourceManager_.getRange(FileID_, beginOffset, endOffset);
  auto locOrErr = SourceManager_.getLocation(FileID_, beginOffset);

  basic::SourceRange range;
  basic::SourceLocation location;

  if (rangeOrErr) {
    range = rangeOrErr.getValue();
  }
  if (locOrErr) {
    location = locOrErr.getValue();
  }

  return Token(kind, location, range, Buffer_.slice(beginOffset, endOffset));
}

Token Lexer::makeErrorToken(std::uint32_t beginOffset,
                            std::uint32_t endOffset,
                            basic::DiagnosticID diagID,
                            const char *message) {
  auto rangeOrErr = SourceManager_.getRange(FileID_, beginOffset, endOffset);
  auto locOrErr = SourceManager_.getLocation(FileID_, beginOffset);

  basic::SourceRange range;
  basic::SourceLocation location;

  if (rangeOrErr) {
    range = rangeOrErr.getValue();
  }
  if (locOrErr) {
    location = locOrErr.getValue();
  }

  Diagnostics_.report(diagID,
                      basic::getDefaultSeverityForDiagnostic(diagID),
                      basic::getCategoryForDiagnostic(diagID),
                      location,
                      range,
                      message ? std::string(message)
                              : std::string("lexical error"));

  return Token(TokenKind::Error,
               location,
               range,
               Buffer_.slice(beginOffset, endOffset));
}

void Lexer::skipWhitespaceAndComments() {
  for (;;) {
    while (!isAtEnd() && basic::StringRef::isSpaceASCII(currentChar())) {
      advance();
    }

    if (startsWith("//")) {
      advance(2);
      while (!isAtEnd() && currentChar() != '\n') {
        advance();
      }
      continue;
    }

    if (startsWith("/*")) {
      advance(2);

      bool terminated = false;
      while (!isAtEnd()) {
        if (startsWith("*/")) {
          advance(2);
          terminated = true;
          break;
        }
        advance();
      }

      if (!terminated) {
        const std::uint32_t errBegin =
            Offset_ > 0 ? Offset_ - 1 : Offset_;
        (void)makeErrorToken(errBegin,
                             Offset_,
                             basic::DiagnosticID::Lex_InvalidCharacter,
                             "unterminated block comment");
      }

      continue;
    }

    break;
  }
}

Token Lexer::lexIdentifierOrKeyword() {
  const std::uint32_t begin = Offset_;
  advance();

  while (!isAtEnd() &&
         basic::StringRef::isIdentContinueASCII(currentChar())) {
    advance();
  }

  const basic::StringRef text = Buffer_.slice(begin, Offset_);
  const TokenKind kind = classifyKeyword(text);
  return makeToken(kind, begin, Offset_);
}

Token Lexer::lexNumberLiteral() {
  const std::uint32_t begin = Offset_;
  bool sawDot = false;

  while (!isAtEnd() && basic::StringRef::isDigitASCII(currentChar())) {
    advance();
  }

  if (!isAtEnd() &&
      currentChar() == '.' &&
      basic::StringRef::isDigitASCII(peekChar())) {
    sawDot = true;
    advance();

    while (!isAtEnd() && basic::StringRef::isDigitASCII(currentChar())) {
      advance();
    }
  }

  return makeToken(sawDot ? TokenKind::FloatLiteral
                          : TokenKind::IntegerLiteral,
                   begin,
                   Offset_);
}

Token Lexer::lexStringLiteral() {
  const std::uint32_t begin = Offset_;
  advance(); // opening quote

  bool terminated = false;

  while (!isAtEnd()) {
    const char ch = currentChar();

    if (ch == '"') {
      advance();
      terminated = true;
      break;
    }

    if (ch == '\n' || ch == '\r') {
      return makeErrorToken(begin,
                            Offset_,
                            basic::DiagnosticID::Lex_UnterminatedString,
                            "unterminated string literal");
    }

    if (ch == '\\') {
      advance();
      if (isAtEnd()) {
        return makeErrorToken(begin,
                              Offset_,
                              basic::DiagnosticID::Lex_UnterminatedString,
                              "unterminated string literal");
      }

      const char esc = currentChar();
      switch (esc) {
        case '"':
        case '\\':
        case 'n':
        case 'r':
        case 't':
        case '0':
          advance();
          break;
        default:
          advance();
          return makeErrorToken(begin,
                                Offset_,
                                basic::DiagnosticID::Lex_InvalidEscapeSequence,
                                "invalid escape sequence in string literal");
      }

      continue;
    }

    advance();
  }

  if (!terminated) {
    return makeErrorToken(begin,
                          Offset_,
                          basic::DiagnosticID::Lex_UnterminatedString,
                          "unterminated string literal");
  }

  return makeToken(TokenKind::StringLiteral, begin, Offset_);
}

Token Lexer::lexSlashOrLineCommentOrBlockComment() {
  return lexOperatorOrPunctuator();
}

Token Lexer::lexOperatorOrPunctuator() {
  const std::uint32_t begin = Offset_;

  if (startsWith("->")) {
    advance(2);
    return makeToken(TokenKind::Arrow, begin, Offset_);
  }
  if (startsWith("==")) {
    advance(2);
    return makeToken(TokenKind::EqualEqual, begin, Offset_);
  }
  if (startsWith("!=")) {
    advance(2);
    return makeToken(TokenKind::ExclaimEqual, begin, Offset_);
  }
  if (startsWith("<=")) {
    advance(2);
    return makeToken(TokenKind::LessEqual, begin, Offset_);
  }
  if (startsWith(">=")) {
    advance(2);
    return makeToken(TokenKind::GreaterEqual, begin, Offset_);
  }
  if (startsWith("&&")) {
    advance(2);
    return makeToken(TokenKind::AmpAmp, begin, Offset_);
  }
  if (startsWith("||")) {
    advance(2);
    return makeToken(TokenKind::PipePipe, begin, Offset_);
  }
  if (startsWith("+=")) {
    advance(2);
    return makeToken(TokenKind::PlusEqual, begin, Offset_);
  }
  if (startsWith("-=")) {
    advance(2);
    return makeToken(TokenKind::MinusEqual, begin, Offset_);
  }
  if (startsWith("*=")) {
    advance(2);
    return makeToken(TokenKind::StarEqual, begin, Offset_);
  }
  if (startsWith("/=")) {
    advance(2);
    return makeToken(TokenKind::SlashEqual, begin, Offset_);
  }
  if (startsWith("%=")) {
    advance(2);
    return makeToken(TokenKind::PercentEqual, begin, Offset_);
  }
  if (startsWith("::")) {
    advance(2);
    return makeToken(TokenKind::ColonColon, begin, Offset_);
  }
  if (startsWith("=>")) {
    advance(2);
    return makeToken(TokenKind::FatArrow, begin, Offset_);
  }

  const char ch = currentChar();
  advance();

  switch (ch) {
    case '(':
      return makeToken(TokenKind::LParen, begin, Offset_);
    case ')':
      return makeToken(TokenKind::RParen, begin, Offset_);
    case '{':
      return makeToken(TokenKind::LBrace, begin, Offset_);
    case '}':
      return makeToken(TokenKind::RBrace, begin, Offset_);
    case '[':
      return makeToken(TokenKind::LBracket, begin, Offset_);
    case ']':
      return makeToken(TokenKind::RBracket, begin, Offset_);
    case ',':
      return makeToken(TokenKind::Comma, begin, Offset_);
    case ';':
      return makeToken(TokenKind::Semicolon, begin, Offset_);
    case ':':
      return makeToken(TokenKind::Colon, begin, Offset_);
    case '.':
      return makeToken(TokenKind::Dot, begin, Offset_);

    case '=':
      return makeToken(TokenKind::Equal, begin, Offset_);
    case '+':
      return makeToken(TokenKind::Plus, begin, Offset_);
    case '-':
      return makeToken(TokenKind::Minus, begin, Offset_);
    case '*':
      return makeToken(TokenKind::Star, begin, Offset_);
    case '/':
      return makeToken(TokenKind::Slash, begin, Offset_);
    case '%':
      return makeToken(TokenKind::Percent, begin, Offset_);
    case '!':
      return makeToken(TokenKind::Exclaim, begin, Offset_);
    case '&':
      return makeToken(TokenKind::Amp, begin, Offset_);
    case '<':
      return makeToken(TokenKind::Less, begin, Offset_);
    case '>':
      return makeToken(TokenKind::Greater, begin, Offset_);

    default:
      return makeErrorToken(begin,
                            Offset_,
                            basic::DiagnosticID::Lex_InvalidCharacter,
                            "invalid character in source");
  }
}

Token Lexer::lexToken() {
  skipWhitespaceAndComments();

  if (isAtEnd()) {
    return makeToken(TokenKind::EndOfFile, Offset_, Offset_);
  }

  const char ch = currentChar();

  if (basic::StringRef::isIdentStartASCII(ch)) {
    return lexIdentifierOrKeyword();
  }

  if (basic::StringRef::isDigitASCII(ch)) {
    return lexNumberLiteral();
  }

  if (ch == '"') {
    return lexStringLiteral();
  }

  return lexOperatorOrPunctuator();
}

Token Lexer::nextToken() {
  return lexToken();
}

Token Lexer::peekToken() {
  const std::uint32_t saved = Offset_;
  Token tok = lexToken();
  Offset_ = saved;
  return tok;
}

std::vector<Token> Lexer::lexAll() {
  std::vector<Token> tokens;

  for (;;) {
    Token tok = nextToken();
    tokens.push_back(tok);

    if (tok.isEOF()) {
      break;
    }

    if (tok.isError() && isAtEnd()) {
      Token eof = makeToken(TokenKind::EndOfFile, Offset_, Offset_);
      tokens.push_back(eof);
      break;
    }
  }

  return tokens;
}

} // namespace lex
} // namespace veyra