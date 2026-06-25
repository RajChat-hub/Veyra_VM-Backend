//===--- ParseStmt.cpp - Veyra Statement Parsing --------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Statement parsing implementation for the Veyra compiler toolchain. This file
// provides recursive-descent parsing for Veyra statement grammar constructs
// including blocks, conditionals, loops, returns, loop control, local
// declarations, and expression statements.
//
//===----------------------------------------------------------------------===//

#include "veyra/Parse/Parser.h"

#include <utility>

namespace veyra {
namespace parse {

//===----------------------------------------------------------------------===//
// Statement parsing
//===----------------------------------------------------------------------===//

ParserResult<ast::BlockStmt> Parser::parseBlockStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::LBrace)) {
    return ParserResult<ast::BlockStmt>::failure();
  }

  auto block = std::make_unique<ast::BlockStmt>(
      makeRangeFromTokens(beginToken, beginToken));

  pushScope(ScopeKind::Block);

  while (!isEOF() && !is(lex::TokenKind::RBrace)) {
    auto stmt = parseStmt();
    if (!stmt.hasValue()) {
      synchronizeAfterStmt();

      if (isEOF() || is(lex::TokenKind::RBrace)) {
        break;
      }
      continue;
    }

    block->addStatement(stmt.takeValue());
  }

  if (!expectAndConsume(lex::TokenKind::RBrace)) {
    popScope();
    return ParserResult<ast::BlockStmt>::failure();
  }

  popScope();

  const lex::Token endToken = PreviousToken_;
  block->setSourceRange(makeRangeFromTokens(beginToken, endToken));
  return ParserResult<ast::BlockStmt>(std::move(block));
}

ParserResult<ast::IfStmt> Parser::parseIfStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwIf)) {
    return ParserResult<ast::IfStmt>::failure();
  }

  auto condition = parseExpr();
  if (!condition.hasValue()) {
    return ParserResult<ast::IfStmt>::failure();
  }

  auto thenBranch = parseBlockStmt();
  if (!thenBranch.hasValue()) {
    return ParserResult<ast::IfStmt>::failure();
  }

  std::unique_ptr<ast::Stmt> elseBranch;

  if (consumeIf(lex::TokenKind::KwElse)) {
    if (is(lex::TokenKind::KwIf)) {
      auto nestedIf = parseIfStmt();
      if (!nestedIf.hasValue()) {
        return ParserResult<ast::IfStmt>::failure();
      }
      elseBranch = std::unique_ptr<ast::Stmt>(nestedIf.takeValue().release());
    } else if (is(lex::TokenKind::LBrace)) {
      auto elseBlock = parseBlockStmt();
      if (!elseBlock.hasValue()) {
        return ParserResult<ast::IfStmt>::failure();
      }
      elseBranch = std::unique_ptr<ast::Stmt>(elseBlock.takeValue().release());
    } else {
      diagnoseError("expected 'if' or block after 'else'");
      return ParserResult<ast::IfStmt>::failure();
    }
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::IfStmt>(
      makeRangeFromTokens(beginToken, endToken),
      condition.takeValue(),
      std::unique_ptr<ast::Stmt>(thenBranch.takeValue().release()),
      std::move(elseBranch));
  return ParserResult<ast::IfStmt>(std::move(stmt));
}

ParserResult<ast::WhileStmt> Parser::parseWhileStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwWhile)) {
    return ParserResult<ast::WhileStmt>::failure();
  }

  auto condition = parseExpr();
  if (!condition.hasValue()) {
    return ParserResult<ast::WhileStmt>::failure();
  }

  ParseContext_.enterLoop();
  pushScope(ScopeKind::Loop);

  auto body = parseBlockStmt();

  popScope();
  ParseContext_.leaveLoop();

  if (!body.hasValue()) {
    return ParserResult<ast::WhileStmt>::failure();
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::WhileStmt>(
      makeRangeFromTokens(beginToken, endToken),
      condition.takeValue(),
      std::unique_ptr<ast::Stmt>(body.takeValue().release()));
  return ParserResult<ast::WhileStmt>(std::move(stmt));
}

ParserResult<ast::ForStmt> Parser::parseForStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwFor)) {
    return ParserResult<ast::ForStmt>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected iteration variable name after 'for'");
    return ParserResult<ast::ForStmt>::failure();
  }

  const std::string iterationName = CurrentToken_.getText().str();
  consumeToken();

  if (!expectAndConsume(lex::TokenKind::KwIn)) {
    return ParserResult<ast::ForStmt>::failure();
  }

  auto iterableExpr = parseExpr();
  if (!iterableExpr.hasValue()) {
    return ParserResult<ast::ForStmt>::failure();
  }

  ParseContext_.enterLoop();
  pushScope(ScopeKind::Loop);

  declareInCurrentScope(basic::StringRef(iterationName),
                        ScopeSymbolKind::LocalVariable);

  auto body = parseBlockStmt();

  popScope();
  ParseContext_.leaveLoop();

  if (!body.hasValue()) {
    return ParserResult<ast::ForStmt>::failure();
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::ForStmt>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(iterationName),
      iterableExpr.takeValue(),
      std::unique_ptr<ast::Stmt>(body.takeValue().release()));
  return ParserResult<ast::ForStmt>(std::move(stmt));
}

ParserResult<ast::ReturnStmt> Parser::parseReturnStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwReturn)) {
    return ParserResult<ast::ReturnStmt>::failure();
  }

  if (!isInsideFunction()) {
    diagnoseError("'return' is only valid inside a function");
  }

  std::unique_ptr<ast::Expr> value;

  if (!is(lex::TokenKind::Semicolon)) {
    auto parsedValue = parseExpr();
    if (!parsedValue.hasValue()) {
      return ParserResult<ast::ReturnStmt>::failure();
    }
    value = parsedValue.takeValue();
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::ReturnStmt>::failure();
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::ReturnStmt>(
      makeRangeFromTokens(beginToken, endToken),
      std::move(value));
  return ParserResult<ast::ReturnStmt>(std::move(stmt));
}

ParserResult<ast::BreakStmt> Parser::parseBreakStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwBreak)) {
    return ParserResult<ast::BreakStmt>::failure();
  }

  if (!isInsideLoop()) {
    diagnoseError("'break' is only valid inside a loop");
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::BreakStmt>::failure();
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::BreakStmt>(
      makeRangeFromTokens(beginToken, endToken));
  return ParserResult<ast::BreakStmt>(std::move(stmt));
}

ParserResult<ast::ContinueStmt> Parser::parseContinueStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwContinue)) {
    return ParserResult<ast::ContinueStmt>::failure();
  }

  if (!isInsideLoop()) {
    diagnoseError("'continue' is only valid inside a loop");
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::ContinueStmt>::failure();
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::ContinueStmt>(
      makeRangeFromTokens(beginToken, endToken));
  return ParserResult<ast::ContinueStmt>(std::move(stmt));
}

ParserResult<ast::ExprStmt> Parser::parseExprStmt() {
  const lex::Token beginToken = CurrentToken_;

  auto expr = parseExpr();
  if (!expr.hasValue()) {
    return ParserResult<ast::ExprStmt>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::ExprStmt>::failure();
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::ExprStmt>(
      makeRangeFromTokens(beginToken, endToken),
      expr.takeValue());
  return ParserResult<ast::ExprStmt>(std::move(stmt));
}

ParserResult<ast::LetStmt> Parser::parseLetStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwLet)) {
    return ParserResult<ast::LetStmt>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected local name after 'let'");
    return ParserResult<ast::LetStmt>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  std::unique_ptr<ast::TypeNode> type;
  if (consumeIf(lex::TokenKind::Colon)) {
    auto parsedType = parseType();
    if (!parsedType.hasValue()) {
      return ParserResult<ast::LetStmt>::failure();
    }
    type = parsedType.takeValue();
  }

  if (!expectAndConsume(lex::TokenKind::Equal)) {
    return ParserResult<ast::LetStmt>::failure();
  }

  auto initializer = parseExpr();
  if (!initializer.hasValue()) {
    return ParserResult<ast::LetStmt>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::LetStmt>::failure();
  }

  if (!declareInCurrentScope(basic::StringRef(name),
                             ScopeSymbolKind::ImmutableLocal)) {
    diagnoseError("duplicate local declaration in current scope");
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::LetStmt>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(name),
      std::move(type),
      initializer.takeValue());
  return ParserResult<ast::LetStmt>(std::move(stmt));
}

ParserResult<ast::VarStmt> Parser::parseVarStmt() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwVar)) {
    return ParserResult<ast::VarStmt>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected local name after 'var'");
    return ParserResult<ast::VarStmt>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  std::unique_ptr<ast::TypeNode> type;
  std::unique_ptr<ast::Expr> initializer;

  if (consumeIf(lex::TokenKind::Colon)) {
    auto parsedType = parseType();
    if (!parsedType.hasValue()) {
      return ParserResult<ast::VarStmt>::failure();
    }
    type = parsedType.takeValue();

    if (consumeIf(lex::TokenKind::Equal)) {
      auto parsedInit = parseExpr();
      if (!parsedInit.hasValue()) {
        return ParserResult<ast::VarStmt>::failure();
      }
      initializer = parsedInit.takeValue();
    }
  } else if (consumeIf(lex::TokenKind::Equal)) {
    auto parsedInit = parseExpr();
    if (!parsedInit.hasValue()) {
      return ParserResult<ast::VarStmt>::failure();
    }
    initializer = parsedInit.takeValue();
  } else {
    diagnoseError("expected ':' or '=' after variable name");
    return ParserResult<ast::VarStmt>::failure();
  }

  if (!type && !initializer) {
    diagnoseError("variable declaration requires a type or initializer");
    return ParserResult<ast::VarStmt>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::VarStmt>::failure();
  }

  if (!declareInCurrentScope(basic::StringRef(name),
                             ScopeSymbolKind::LocalVariable)) {
    diagnoseError("duplicate local declaration in current scope");
  }

  const lex::Token endToken = PreviousToken_;
  auto stmt = std::make_unique<ast::VarStmt>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(name),
      std::move(type),
      std::move(initializer));
  return ParserResult<ast::VarStmt>(std::move(stmt));
}

} // namespace parse
} // namespace veyra