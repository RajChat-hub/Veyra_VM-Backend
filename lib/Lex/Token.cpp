//===--- Token.cpp - Lexical Token Model ----------------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of lexical token support for the Veyra compiler toolchain.
// This file provides token kind names, canonical spellings, token category
// queries, keyword classification, parser-oriented starter predicates, and
// diagnostic-friendly token formatting used by the lexer, parser, semantic
// analysis, and later lowering stages.
//
//===----------------------------------------------------------------------===//

#include "veyra/Lex/Token.h"

#include <sstream>

namespace veyra {
namespace lex {

const char *getTokenKindName(TokenKind kind) noexcept {
  switch (kind) {
#define VEYRA_TOKEN(KIND, SPELLING) case TokenKind::KIND: return #KIND;
#include "veyra/Lex/TokenKinds.def"
  }
  return "Unknown";
}

const char *getTokenKindSpelling(TokenKind kind) noexcept {
  switch (kind) {
#define VEYRA_TOKEN(KIND, SPELLING) case TokenKind::KIND: return SPELLING;
#include "veyra/Lex/TokenKinds.def"
  }
  return "<unknown>";
}

bool isKeyword(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::KwModule:
    case TokenKind::KwImport:
    case TokenKind::KwExtern:
    case TokenKind::KwType:
    case TokenKind::KwConst:
    case TokenKind::KwLet:
    case TokenKind::KwVar:
    case TokenKind::KwFunc:
    case TokenKind::KwStruct:
    case TokenKind::KwEnum:
    case TokenKind::KwIf:
    case TokenKind::KwElse:
    case TokenKind::KwWhile:
    case TokenKind::KwFor:
    case TokenKind::KwIn:
    case TokenKind::KwReturn:
    case TokenKind::KwBreak:
    case TokenKind::KwContinue:
    case TokenKind::KwTrue:
    case TokenKind::KwFalse:
    case TokenKind::KwAs:
    case TokenKind::KwSizeof:
    case TokenKind::KwVoid:
    case TokenKind::KwBool:
    case TokenKind::KwI8:
    case TokenKind::KwI16:
    case TokenKind::KwI32:
    case TokenKind::KwI64:
    case TokenKind::KwU8:
    case TokenKind::KwU16:
    case TokenKind::KwU32:
    case TokenKind::KwU64:
    case TokenKind::KwF32:
    case TokenKind::KwF64:
    case TokenKind::KwStr:
    case TokenKind::KwMatch:
    case TokenKind::KwDefer:
    case TokenKind::KwTrait:
    case TokenKind::KwImpl:
    case TokenKind::KwUnsafe:
    case TokenKind::KwPub:
    case TokenKind::KwMut:
    case TokenKind::KwRef:
    case TokenKind::KwNull:
      return true;
    default:
      return false;
  }
}

bool isReservedKeyword(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::KwMatch:
    case TokenKind::KwDefer:
    case TokenKind::KwTrait:
    case TokenKind::KwImpl:
    case TokenKind::KwUnsafe:
    case TokenKind::KwPub:
    case TokenKind::KwMut:
    case TokenKind::KwRef:
    case TokenKind::KwNull:
      return true;
    default:
      return false;
  }
}

bool isPunctuator(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::LParen:
    case TokenKind::RParen:
    case TokenKind::LBrace:
    case TokenKind::RBrace:
    case TokenKind::LBracket:
    case TokenKind::RBracket:
    case TokenKind::Comma:
    case TokenKind::Semicolon:
    case TokenKind::Colon:
    case TokenKind::Dot:
      return true;
    default:
      return false;
  }
}

bool isOperator(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::Equal:
    case TokenKind::Plus:
    case TokenKind::Minus:
    case TokenKind::Star:
    case TokenKind::Slash:
    case TokenKind::Percent:
    case TokenKind::Exclaim:
    case TokenKind::Amp:
    case TokenKind::Arrow:
    case TokenKind::EqualEqual:
    case TokenKind::ExclaimEqual:
    case TokenKind::Less:
    case TokenKind::LessEqual:
    case TokenKind::Greater:
    case TokenKind::GreaterEqual:
    case TokenKind::AmpAmp:
    case TokenKind::PipePipe:
    case TokenKind::PlusEqual:
    case TokenKind::MinusEqual:
    case TokenKind::StarEqual:
    case TokenKind::SlashEqual:
    case TokenKind::PercentEqual:
    case TokenKind::ColonColon:
    case TokenKind::FatArrow:
      return true;
    default:
      return false;
  }
}

bool isLiteral(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::IntegerLiteral:
    case TokenKind::FloatLiteral:
    case TokenKind::StringLiteral:
    case TokenKind::CharacterLiteral:
    case TokenKind::KwTrue:
    case TokenKind::KwFalse:
      return true;
    default:
      return false;
  }
}

bool isBuiltinTypeKeyword(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::KwVoid:
    case TokenKind::KwBool:
    case TokenKind::KwI8:
    case TokenKind::KwI16:
    case TokenKind::KwI32:
    case TokenKind::KwI64:
    case TokenKind::KwU8:
    case TokenKind::KwU16:
    case TokenKind::KwU32:
    case TokenKind::KwU64:
    case TokenKind::KwF32:
    case TokenKind::KwF64:
    case TokenKind::KwStr:
      return true;
    default:
      return false;
  }
}

bool isIdentifierLike(TokenKind kind) noexcept {
  return kind == TokenKind::Identifier || isKeyword(kind);
}

bool isDeclStarter(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::KwModule:
    case TokenKind::KwImport:
    case TokenKind::KwExtern:
    case TokenKind::KwType:
    case TokenKind::KwConst:
    case TokenKind::KwFunc:
    case TokenKind::KwStruct:
    case TokenKind::KwEnum:
      return true;
    default:
      return false;
  }
}

bool isStmtStarter(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::LBrace:
    case TokenKind::KwLet:
    case TokenKind::KwVar:
    case TokenKind::KwIf:
    case TokenKind::KwWhile:
    case TokenKind::KwFor:
    case TokenKind::KwReturn:
    case TokenKind::KwBreak:
    case TokenKind::KwContinue:
      return true;
    default:
      return isExprStarter(kind);
  }
}

bool isExprStarter(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::Identifier:
    case TokenKind::IntegerLiteral:
    case TokenKind::FloatLiteral:
    case TokenKind::StringLiteral:
    case TokenKind::CharacterLiteral:
    case TokenKind::KwTrue:
    case TokenKind::KwFalse:
    case TokenKind::LParen:
    case TokenKind::LBracket:
    case TokenKind::KwSizeof:
    case TokenKind::Minus:
    case TokenKind::Plus:
    case TokenKind::Exclaim:
    case TokenKind::Amp:
    case TokenKind::Star:
      return true;
    default:
      return false;
  }
}

bool isTypeStarter(TokenKind kind) noexcept {
  switch (kind) {
    case TokenKind::Identifier:
    case TokenKind::KwVoid:
    case TokenKind::KwBool:
    case TokenKind::KwI8:
    case TokenKind::KwI16:
    case TokenKind::KwI32:
    case TokenKind::KwI64:
    case TokenKind::KwU8:
    case TokenKind::KwU16:
    case TokenKind::KwU32:
    case TokenKind::KwU64:
    case TokenKind::KwF32:
    case TokenKind::KwF64:
    case TokenKind::KwStr:
    case TokenKind::Star:
    case TokenKind::LBracket:
    case TokenKind::KwFunc:
      return true;
    default:
      return false;
  }
}

TokenKind classifyKeyword(basic::StringRef text) noexcept {
  if (text.empty()) {
    return TokenKind::Identifier;
  }

  switch (text.size()) {
    case 2:
      if (text == "if")   return TokenKind::KwIf;
      if (text == "in")   return TokenKind::KwIn;
      if (text == "as")   return TokenKind::KwAs;
      if (text == "i8")   return TokenKind::KwI8;
      if (text == "u8")   return TokenKind::KwU8;
      break;

    case 3:
      if (text == "let")  return TokenKind::KwLet;
      if (text == "var")  return TokenKind::KwVar;
      if (text == "for")  return TokenKind::KwFor;
      if (text == "i16")  return TokenKind::KwI16;
      if (text == "i32")  return TokenKind::KwI32;
      if (text == "i64")  return TokenKind::KwI64;
      if (text == "u16")  return TokenKind::KwU16;
      if (text == "u32")  return TokenKind::KwU32;
      if (text == "u64")  return TokenKind::KwU64;
      if (text == "f32")  return TokenKind::KwF32;
      if (text == "f64")  return TokenKind::KwF64;
      if (text == "pub")  return TokenKind::KwPub;
      if (text == "mut")  return TokenKind::KwMut;
      if (text == "ref")  return TokenKind::KwRef;
      if (text == "str")  return TokenKind::KwStr;
      break;

    case 4:
      if (text == "type") return TokenKind::KwType;
      if (text == "func") return TokenKind::KwFunc;
      if (text == "enum") return TokenKind::KwEnum;
      if (text == "else") return TokenKind::KwElse;
      if (text == "true") return TokenKind::KwTrue;
      if (text == "bool") return TokenKind::KwBool;
      if (text == "null") return TokenKind::KwNull;
      if (text == "impl") return TokenKind::KwImpl;
      break;

    case 5:
      if (text == "const") return TokenKind::KwConst;
      if (text == "while") return TokenKind::KwWhile;
      if (text == "break") return TokenKind::KwBreak;
      if (text == "false") return TokenKind::KwFalse;
      if (text == "match") return TokenKind::KwMatch;
      if (text == "defer") return TokenKind::KwDefer;
      if (text == "trait") return TokenKind::KwTrait;
      if (text == "final") return TokenKind::Identifier;
      break;

    case 6:
      if (text == "module") return TokenKind::KwModule;
      if (text == "import") return TokenKind::KwImport;
      if (text == "extern") return TokenKind::KwExtern;
      if (text == "struct") return TokenKind::KwStruct;
      if (text == "return") return TokenKind::KwReturn;
      if (text == "sizeof") return TokenKind::KwSizeof;
      if (text == "unsafe") return TokenKind::KwUnsafe;
      break;

    case 8:
      if (text == "continue") return TokenKind::KwContinue;
      break;

    default:
      break;
  }

  return TokenKind::Identifier;
}

std::string formatToken(const Token &token) {
  std::ostringstream out;

  out << getTokenKindName(token.getKind());

  if (token.getLocation().isValid()) {
    out << " @ " << basic::toString(token.getLocation());
  } else if (token.getRange().isValid()) {
    out << " @ " << basic::toString(token.getRange());
  }

  if (token.hasText()) {
    out << " text=\"" << token.getText().str() << "\"";
  } else {
    const char *spelling = getTokenKindSpelling(token.getKind());
    if (spelling != nullptr && spelling[0] != '<') {
      out << " spelling=\"" << spelling << "\"";
    }
  }

  return out.str();
}

} // namespace lex
} // namespace veyra