//===--- Parser.cpp - Veyra Recursive-Descent Parser ----------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Core parser implementation unit for the Veyra compiler toolchain. This file
// provides parser construction, token-stream control, common parse dispatch,
// recovery helpers, diagnostics helpers, scope helpers, and classification
// logic shared by the grammar-specific parser split units.
//
//===----------------------------------------------------------------------===//

#include "veyra/Parse/Parser.h"

#include <utility>

namespace veyra {
namespace parse {

Parser::Parser(ast::ASTContext &astContext,
               ParseContext &parseContext,
               basic::FileID fileID)
    : ASTContext_(astContext),
      ParseContext_(parseContext),
      FileID_(fileID),
      Lexer_(parseContext.getSourceManager(),
             parseContext.getDiagnostics(),
             fileID) {
  primeTokenStream();
}

bool Parser::peekIs(lex::TokenKind kind) {
  return Lexer_.peekToken().is(kind);
}

void Parser::primeTokenStream() {
  PreviousToken_ = lex::Token();
  CurrentToken_ = Lexer_.nextToken();
}

void Parser::consumeToken() {
  PreviousToken_ = CurrentToken_;
  CurrentToken_ = Lexer_.nextToken();
}

bool Parser::consumeIf(lex::TokenKind kind) {
  if (!is(kind)) {
    return false;
  }
  consumeToken();
  return true;
}

bool Parser::expect(lex::TokenKind kind) {
  if (is(kind)) {
    return true;
  }

  diagnoseExpectedToken(kind);
  return false;
}

bool Parser::expectAndConsume(lex::TokenKind kind) {
  if (!expect(kind)) {
    return false;
  }

  consumeToken();
  return true;
}

//===----------------------------------------------------------------------===//
// Top-level parse entry points
//===----------------------------------------------------------------------===//

std::unique_ptr<ast::Module> Parser::parseModule() {
  auto module = std::make_unique<ast::Module>(FileID_);

  pushScope(ScopeKind::File);

  const lex::Token beginToken = CurrentToken_;

  if (is(lex::TokenKind::KwModule)) {
    auto moduleDecl = parseModuleDecl();
    if (moduleDecl.hasValue()) {
      module->setModuleDecl(moduleDecl.takeValue());
    } else {
      synchronizeAfterDecl();
    }
  }

  while (is(lex::TokenKind::KwImport)) {
    auto importDecl = parseImportDecl();
    if (importDecl.hasValue()) {
      module->addImport(importDecl.takeValue());
    } else {
      synchronizeAfterDecl();
      if (isEOF()) {
        break;
      }
    }
  }

  while (!isEOF()) {
    auto decl = parseTopLevelDecl();
    if (decl.hasValue()) {
      module->addTopLevelDecl(decl.takeValue());
    } else {
      synchronizeAfterDecl();
      if (isEOF()) {
        break;
      }
    }
  }

  const lex::Token endToken = isEOF() ? CurrentToken_ : PreviousToken_;
  module->setSourceRange(makeRangeFromTokens(beginToken, endToken));

  popScope();
  return module;
}

ParserResult<ast::Decl> Parser::parseTopLevelDecl() {
  return parseDecl();
}

ParserResult<ast::Decl> Parser::parseDecl() {
  if (is(lex::TokenKind::KwExtern)) {
    return parseExternDecl();
  }

  if (is(lex::TokenKind::KwType)) {
    auto result = parseTypeAliasDecl();
    if (!result.hasValue()) {
      return ParserResult<ast::Decl>::failure();
    }
    return ParserResult<ast::Decl>(std::unique_ptr<ast::Decl>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwConst)) {
    auto result = parseConstDecl();
    if (!result.hasValue()) {
      return ParserResult<ast::Decl>::failure();
    }
    return ParserResult<ast::Decl>(std::unique_ptr<ast::Decl>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwFunc)) {
    auto result = parseFuncDecl(false);
    if (!result.hasValue()) {
      return ParserResult<ast::Decl>::failure();
    }
    return ParserResult<ast::Decl>(std::unique_ptr<ast::Decl>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwStruct)) {
    auto result = parseStructDecl();
    if (!result.hasValue()) {
      return ParserResult<ast::Decl>::failure();
    }
    return ParserResult<ast::Decl>(std::unique_ptr<ast::Decl>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwEnum)) {
    auto result = parseEnumDecl();
    if (!result.hasValue()) {
      return ParserResult<ast::Decl>::failure();
    }
    return ParserResult<ast::Decl>(std::unique_ptr<ast::Decl>(result.takeValue().release()));
  }

  diagnoseUnexpectedToken();
  return ParserResult<ast::Decl>::failure();
}

ParserResult<ast::Stmt> Parser::parseStmt() {
  if (is(lex::TokenKind::LBrace)) {
    auto result = parseBlockStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwLet)) {
    auto result = parseLetStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwVar)) {
    auto result = parseVarStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwIf)) {
    auto result = parseIfStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwWhile)) {
    auto result = parseWhileStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwFor)) {
    auto result = parseForStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwReturn)) {
    auto result = parseReturnStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwBreak)) {
    auto result = parseBreakStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  if (is(lex::TokenKind::KwContinue)) {
    auto result = parseContinueStmt();
    if (!result.hasValue()) {
      return ParserResult<ast::Stmt>::failure();
    }
    return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(result.takeValue().release()));
  }

  return ParserResult<ast::Stmt>(std::unique_ptr<ast::Stmt>(parseExprStmt().takeValue().release()));
}

ParserResult<ast::Expr> Parser::parseExpr() {
  return parseAssignmentExpr();
}

ParserResult<ast::TypeNode> Parser::parseType() {
  if (!isTypeStarter()) {
    diagnoseUnexpectedToken();
    return ParserResult<ast::TypeNode>::failure();
  }

  if (is(lex::TokenKind::KwFunc)) {
    return parseFunctionType();
  }

  if (is(lex::TokenKind::Star)) {
    return parsePointerType();
  }

  if (is(lex::TokenKind::LBracket)) {
    return parseArrayType();
  }

  if (lex::isBuiltinTypeKeyword(CurrentToken_.getKind())) {
    return parsePrimitiveType();
  }

  if (is(lex::TokenKind::Identifier)) {
    return parseNamedType();
  }

  diagnoseUnexpectedToken();
  return ParserResult<ast::TypeNode>::failure();
}

//===----------------------------------------------------------------------===//
// Error recovery / synchronization
//===----------------------------------------------------------------------===//

void Parser::synchronizeAfterDecl() {
  static const lex::TokenKind recoveryKinds[] = {
      lex::TokenKind::Semicolon,
      lex::TokenKind::KwExtern,
      lex::TokenKind::KwType,
      lex::TokenKind::KwConst,
      lex::TokenKind::KwFunc,
      lex::TokenKind::KwStruct,
      lex::TokenKind::KwEnum,
      lex::TokenKind::EndOfFile};
  synchronizeToAny(recoveryKinds, sizeof(recoveryKinds) / sizeof(recoveryKinds[0]));

  if (is(lex::TokenKind::Semicolon)) {
    consumeToken();
  }
}

void Parser::synchronizeAfterStmt() {
  static const lex::TokenKind recoveryKinds[] = {
      lex::TokenKind::Semicolon,
      lex::TokenKind::RBrace,
      lex::TokenKind::KwIf,
      lex::TokenKind::KwWhile,
      lex::TokenKind::KwFor,
      lex::TokenKind::KwReturn,
      lex::TokenKind::KwBreak,
      lex::TokenKind::KwContinue,
      lex::TokenKind::KwLet,
      lex::TokenKind::KwVar,
      lex::TokenKind::EndOfFile};
  synchronizeToAny(recoveryKinds, sizeof(recoveryKinds) / sizeof(recoveryKinds[0]));

  if (is(lex::TokenKind::Semicolon)) {
    consumeToken();
  }
}

void Parser::synchronizeAfterExpr() {
  static const lex::TokenKind recoveryKinds[] = {
      lex::TokenKind::Semicolon,
      lex::TokenKind::Comma,
      lex::TokenKind::RParen,
      lex::TokenKind::RBracket,
      lex::TokenKind::RBrace,
      lex::TokenKind::EndOfFile};
  synchronizeToAny(recoveryKinds, sizeof(recoveryKinds) / sizeof(recoveryKinds[0]));
}

void Parser::synchronizeTo(lex::TokenKind kind) {
  while (!isEOF() && !is(kind)) {
    consumeToken();
  }
}

void Parser::synchronizeToAny(const lex::TokenKind *kinds, std::size_t count) {
  while (!isEOF()) {
    for (std::size_t i = 0; i < count; ++i) {
      if (is(kinds[i])) {
        return;
      }
    }
    consumeToken();
  }
}

//===----------------------------------------------------------------------===//
// Diagnostics helpers
//===----------------------------------------------------------------------===//

void Parser::diagnoseExpectedToken(lex::TokenKind expectedKind) {
  diagnoseErrorAt(CurrentToken_, lex::getTokenKindSpelling(expectedKind));
}

void Parser::diagnoseUnexpectedToken() {
  diagnoseErrorAt(CurrentToken_, "unexpected token");
}

void Parser::diagnoseError(const char *message) {
  diagnoseErrorAt(CurrentToken_, message);
}

void Parser::diagnoseErrorAt(const lex::Token & /*token*/, const char * /*message*/) {
  ParseContext_.noteError();
  // Hook point for richer diagnostics integration once DiagnosticIDs for parser
  // messages are fully locked. Kept intentionally lightweight for v0.1.
}

//===----------------------------------------------------------------------===//
// Parser-scope helpers
//===----------------------------------------------------------------------===//

Scope &Parser::pushScope(ScopeKind kind) {
  return ScopeStack_.push(kind);
}

void Parser::popScope() noexcept {
  ScopeStack_.pop();
}

bool Parser::declareInCurrentScope(basic::StringRef name,
                                   ScopeSymbolKind kind) {
  Scope *scope = currentScope();
  if (scope == nullptr) {
    return false;
  }

  if (scope->containsLocal(name)) {
    return false;
  }

  scope->addSymbol(name, kind);
  return true;
}

//===----------------------------------------------------------------------===//
// Internal token helpers
//===----------------------------------------------------------------------===//

basic::SourceRange Parser::makeRangeFromTokens(const lex::Token &beginToken,
                                               const lex::Token &endToken) const noexcept {
  return basic::SourceRange(beginToken.getRange().getBegin(),
                            endToken.getRange().getEnd());
}

basic::SourceRange Parser::makeRangeFromLocations(basic::SourceLocation begin,
                                                  basic::SourceLocation end) const noexcept {
  return basic::SourceRange(begin, end);
}

bool Parser::isDeclStarter() const noexcept {
  return lex::isDeclStarter(CurrentToken_.getKind());
}

bool Parser::isStmtStarter() const noexcept {
  return is(lex::TokenKind::LBrace) ||
         is(lex::TokenKind::KwLet) ||
         is(lex::TokenKind::KwVar) ||
         is(lex::TokenKind::KwIf) ||
         is(lex::TokenKind::KwWhile) ||
         is(lex::TokenKind::KwFor) ||
         is(lex::TokenKind::KwReturn) ||
         is(lex::TokenKind::KwBreak) ||
         is(lex::TokenKind::KwContinue) ||
         isExprStarter();
}

bool Parser::isExprStarter() const noexcept {
  return lex::isExprStarter(CurrentToken_.getKind());
}

bool Parser::isTypeStarter() const noexcept {
  return lex::isTypeStarter(CurrentToken_.getKind());
}

//===----------------------------------------------------------------------===//
// Small AST construction helpers
//===----------------------------------------------------------------------===//

ast::LiteralKind Parser::classifyLiteralKind(lex::TokenKind tokenKind) const noexcept {
  switch (tokenKind) {
    case lex::TokenKind::IntegerLiteral:
      return ast::LiteralKind::Integer;
    case lex::TokenKind::FloatLiteral:
      return ast::LiteralKind::Float;
    case lex::TokenKind::KwTrue:
    case lex::TokenKind::KwFalse:
      return ast::LiteralKind::Boolean;
    case lex::TokenKind::StringLiteral:
      return ast::LiteralKind::String;
    default:
      return ast::LiteralKind::Invalid;
  }
}

ast::UnaryOperatorKind Parser::classifyUnaryOperator(
    lex::TokenKind tokenKind) const noexcept {
  return ast::unaryOperatorFromToken(tokenKind);
}

ast::BinaryOperatorKind Parser::classifyBinaryOperator(
    lex::TokenKind tokenKind) const noexcept {
  return ast::binaryOperatorFromToken(tokenKind);
}

} // namespace parse
} // namespace veyra