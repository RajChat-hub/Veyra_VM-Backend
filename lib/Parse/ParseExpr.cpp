//===--- ParseExpr.cpp - Veyra Expression Parsing -------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Expression parsing implementation for the Veyra compiler toolchain. This
// file provides recursive-descent parsing for the Veyra expression grammar,
// including precedence-based binary parsing, unary parsing, postfix suffixes,
// literals, calls, member access, indexing, casts, struct literals, array
// literals, and sizeof expressions.
//
//===----------------------------------------------------------------------===//

#include "veyra/Parse/Parser.h"

#include <utility>

namespace veyra {
namespace parse {

//===----------------------------------------------------------------------===//
// Expression entry
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseExpr() {
  return parseAssignmentExpr();
}

//===----------------------------------------------------------------------===//
// Assignment
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseAssignmentExpr() {
  auto lhs = parseLogicalOrExpr();
  if (!lhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  if (!consumeIf(lex::TokenKind::Equal)) {
    return lhs;
  }

  const lex::Token assignToken = PreviousToken_;

  auto rhs = parseAssignmentExpr();
  if (!rhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  auto expr = std::make_unique<ast::AssignExpr>(
      makeRangeFromLocations(lhs.getValue()->getBeginLoc(), rhs.getValue()->getEndLoc()),
      lhs.takeValue(),
      rhs.takeValue());

  (void)assignToken;
  return ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
}

//===----------------------------------------------------------------------===//
// Logical OR
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseLogicalOrExpr() {
  auto lhs = parseLogicalAndExpr();
  if (!lhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  while (is(lex::TokenKind::PipePipe)) {
    const lex::Token opToken = CurrentToken_;
    consumeToken();

    auto rhs = parseLogicalAndExpr();
    if (!rhs.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }

    auto expr = std::make_unique<ast::BinaryExpr>(
        makeRangeFromLocations(lhs.getValue()->getBeginLoc(), rhs.getValue()->getEndLoc()),
        classifyBinaryOperator(opToken.getKind()),
        lhs.takeValue(),
        rhs.takeValue());
    lhs = ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
  }

  return lhs;
}

//===----------------------------------------------------------------------===//
// Logical AND
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseLogicalAndExpr() {
  auto lhs = parseEqualityExpr();
  if (!lhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  while (is(lex::TokenKind::AmpAmp)) {
    const lex::Token opToken = CurrentToken_;
    consumeToken();

    auto rhs = parseEqualityExpr();
    if (!rhs.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }

    auto expr = std::make_unique<ast::BinaryExpr>(
        makeRangeFromLocations(lhs.getValue()->getBeginLoc(), rhs.getValue()->getEndLoc()),
        classifyBinaryOperator(opToken.getKind()),
        lhs.takeValue(),
        rhs.takeValue());
    lhs = ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
  }

  return lhs;
}

//===----------------------------------------------------------------------===//
// Equality
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseEqualityExpr() {
  auto lhs = parseRelationalExpr();
  if (!lhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  while (is(lex::TokenKind::EqualEqual) || is(lex::TokenKind::ExclaimEqual)) {
    const lex::Token opToken = CurrentToken_;
    consumeToken();

    auto rhs = parseRelationalExpr();
    if (!rhs.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }

    auto expr = std::make_unique<ast::BinaryExpr>(
        makeRangeFromLocations(lhs.getValue()->getBeginLoc(), rhs.getValue()->getEndLoc()),
        classifyBinaryOperator(opToken.getKind()),
        lhs.takeValue(),
        rhs.takeValue());
    lhs = ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
  }

  return lhs;
}

//===----------------------------------------------------------------------===//
// Relational
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseRelationalExpr() {
  auto lhs = parseAdditiveExpr();
  if (!lhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  while (is(lex::TokenKind::Less) ||
         is(lex::TokenKind::LessEqual) ||
         is(lex::TokenKind::Greater) ||
         is(lex::TokenKind::GreaterEqual)) {
    const lex::Token opToken = CurrentToken_;
    consumeToken();

    auto rhs = parseAdditiveExpr();
    if (!rhs.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }

    auto expr = std::make_unique<ast::BinaryExpr>(
        makeRangeFromLocations(lhs.getValue()->getBeginLoc(), rhs.getValue()->getEndLoc()),
        classifyBinaryOperator(opToken.getKind()),
        lhs.takeValue(),
        rhs.takeValue());
    lhs = ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
  }

  return lhs;
}

//===----------------------------------------------------------------------===//
// Additive
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseAdditiveExpr() {
  auto lhs = parseMultiplicativeExpr();
  if (!lhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  while (is(lex::TokenKind::Plus) || is(lex::TokenKind::Minus)) {
    const lex::Token opToken = CurrentToken_;
    consumeToken();

    auto rhs = parseMultiplicativeExpr();
    if (!rhs.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }

    auto expr = std::make_unique<ast::BinaryExpr>(
        makeRangeFromLocations(lhs.getValue()->getBeginLoc(), rhs.getValue()->getEndLoc()),
        classifyBinaryOperator(opToken.getKind()),
        lhs.takeValue(),
        rhs.takeValue());
    lhs = ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
  }

  return lhs;
}

//===----------------------------------------------------------------------===//
// Multiplicative
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseMultiplicativeExpr() {
  auto lhs = parseUnaryExpr();
  if (!lhs.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  while (is(lex::TokenKind::Star) ||
         is(lex::TokenKind::Slash) ||
         is(lex::TokenKind::Percent)) {
    const lex::Token opToken = CurrentToken_;
    consumeToken();

    auto rhs = parseUnaryExpr();
    if (!rhs.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }

    auto expr = std::make_unique<ast::BinaryExpr>(
        makeRangeFromLocations(lhs.getValue()->getBeginLoc(), rhs.getValue()->getEndLoc()),
        classifyBinaryOperator(opToken.getKind()),
        lhs.takeValue(),
        rhs.takeValue());
    lhs = ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
  }

  return lhs;
}

//===----------------------------------------------------------------------===//
// Unary
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parseUnaryExpr() {
  if (is(lex::TokenKind::Plus) ||
      is(lex::TokenKind::Minus) ||
      is(lex::TokenKind::Exclaim) ||
      is(lex::TokenKind::Amp) ||
      is(lex::TokenKind::Star)) {
    const lex::Token opToken = CurrentToken_;
    consumeToken();

    auto operand = parseUnaryExpr();
    if (!operand.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }

    auto expr = std::make_unique<ast::UnaryExpr>(
        makeRangeFromLocations(opToken.getLocation(), operand.getValue()->getEndLoc()),
        classifyUnaryOperator(opToken.getKind()),
        operand.takeValue());
    return ParserResult<ast::Expr>(std::unique_ptr<ast::Expr>(expr.release()));
  }

  return parsePostfixExpr();
}

//===----------------------------------------------------------------------===//
// Postfix
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parsePostfixExpr() {
  auto baseExpr = parsePrimaryExpr();
  if (!baseExpr.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  return parsePostfixSuffixes(baseExpr.takeValue());
}

ParserResult<ast::Expr> Parser::parsePostfixSuffixes(
    std::unique_ptr<ast::Expr> baseExpr) {
  ParserResult<ast::Expr> current(std::move(baseExpr));

  while (true) {
    if (is(lex::TokenKind::LParen)) {
      auto call = parseCallSuffix(current.takeValue());
      if (!call.hasValue()) {
        return ParserResult<ast::Expr>::failure();
      }
      current = ParserResult<ast::Expr>(
          std::unique_ptr<ast::Expr>(call.takeValue().release()));
      continue;
    }

    if (is(lex::TokenKind::Dot)) {
      auto member = parseMemberSuffix(current.takeValue());
      if (!member.hasValue()) {
        return ParserResult<ast::Expr>::failure();
      }
      current = ParserResult<ast::Expr>(
          std::unique_ptr<ast::Expr>(member.takeValue().release()));
      continue;
    }

    if (is(lex::TokenKind::LBracket)) {
      auto index = parseIndexSuffix(current.takeValue());
      if (!index.hasValue()) {
        return ParserResult<ast::Expr>::failure();
      }
      current = ParserResult<ast::Expr>(
          std::unique_ptr<ast::Expr>(index.takeValue().release()));
      continue;
    }

    if (is(lex::TokenKind::KwAs)) {
      auto cast = parseCastSuffix(current.takeValue());
      if (!cast.hasValue()) {
        return ParserResult<ast::Expr>::failure();
      }
      current = ParserResult<ast::Expr>(
          std::unique_ptr<ast::Expr>(cast.takeValue().release()));
      continue;
    }

    break;
  }

  return current;
}

//===----------------------------------------------------------------------===//
// Primary
//===----------------------------------------------------------------------===//

ParserResult<ast::Expr> Parser::parsePrimaryExpr() {
  if (is(lex::TokenKind::Identifier)) {
    if (peekIs(lex::TokenKind::LBrace)) {
      auto structLiteral = parseStructLiteral();
      if (!structLiteral.hasValue()) {
        return ParserResult<ast::Expr>::failure();
      }
      return ParserResult<ast::Expr>(
          std::unique_ptr<ast::Expr>(structLiteral.takeValue().release()));
    }

    auto nameExpr = parseNameExpr();
    if (!nameExpr.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }
    return ParserResult<ast::Expr>(
        std::unique_ptr<ast::Expr>(nameExpr.takeValue().release()));
  }

  if (isLiteral(CurrentToken_.getKind())) {
    auto literalExpr = parseLiteralExpr();
    if (!literalExpr.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }
    return ParserResult<ast::Expr>(
        std::unique_ptr<ast::Expr>(literalExpr.takeValue().release()));
  }

  if (is(lex::TokenKind::LParen)) {
    return parseParenExpr();
  }

  if (is(lex::TokenKind::LBracket)) {
    auto arrayExpr = parseArrayLiteral();
    if (!arrayExpr.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }
    return ParserResult<ast::Expr>(
        std::unique_ptr<ast::Expr>(arrayExpr.takeValue().release()));
  }

  if (is(lex::TokenKind::KwSizeof)) {
    auto sizeofExpr = parseSizeofExpr();
    if (!sizeofExpr.hasValue()) {
      return ParserResult<ast::Expr>::failure();
    }
    return ParserResult<ast::Expr>(
        std::unique_ptr<ast::Expr>(sizeofExpr.takeValue().release()));
  }

  diagnoseError("expected expression");
  return ParserResult<ast::Expr>::failure();
}

//===----------------------------------------------------------------------===//
// Name / literal / paren
//===----------------------------------------------------------------------===//

ParserResult<ast::NameExpr> Parser::parseNameExpr() {
  const lex::Token beginToken = CurrentToken_;

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected identifier");
    return ParserResult<ast::NameExpr>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  auto expr = std::make_unique<ast::NameExpr>(
      makeRangeFromTokens(beginToken, beginToken),
      basic::StringRef(name));
  return ParserResult<ast::NameExpr>(std::move(expr));
}

ParserResult<ast::LiteralExpr> Parser::parseLiteralExpr() {
  const lex::Token token = CurrentToken_;
  const ast::LiteralKind literalKind = classifyLiteralKind(token.getKind());

  if (literalKind == ast::LiteralKind::Invalid) {
    diagnoseError("expected literal");
    return ParserResult<ast::LiteralExpr>::failure();
  }

  consumeToken();

  auto expr = std::make_unique<ast::LiteralExpr>(
      makeRangeFromTokens(token, token),
      literalKind,
      token.getText());
  return ParserResult<ast::LiteralExpr>(std::move(expr));
}

ParserResult<ast::Expr> Parser::parseParenExpr() {
  if (!expectAndConsume(lex::TokenKind::LParen)) {
    return ParserResult<ast::Expr>::failure();
  }

  auto expr = parseExpr();
  if (!expr.hasValue()) {
    return ParserResult<ast::Expr>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::RParen)) {
    return ParserResult<ast::Expr>::failure();
  }

  return expr;
}

//===----------------------------------------------------------------------===//
// Struct literal
//===----------------------------------------------------------------------===//

ParserResult<ast::StructInitExpr> Parser::parseStructLiteral() {
  const lex::Token beginToken = CurrentToken_;

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected struct type name");
    return ParserResult<ast::StructInitExpr>::failure();
  }

  const std::string typeName = CurrentToken_.getText().str();
  consumeToken();

  if (!expectAndConsume(lex::TokenKind::LBrace)) {
    return ParserResult<ast::StructInitExpr>::failure();
  }

  auto expr = std::make_unique<ast::StructInitExpr>(
      makeRangeFromTokens(beginToken, beginToken),
      basic::StringRef(typeName));

  if (!is(lex::TokenKind::RBrace)) {
    if (!parseStructFieldInitList(*expr)) {
      return ParserResult<ast::StructInitExpr>::failure();
    }
  }

  if (!expectAndConsume(lex::TokenKind::RBrace)) {
    return ParserResult<ast::StructInitExpr>::failure();
  }

  expr->setSourceRange(makeRangeFromTokens(beginToken, PreviousToken_));
  return ParserResult<ast::StructInitExpr>(std::move(expr));
}

bool Parser::parseStructFieldInitList(ast::StructInitExpr &expr) {
  while (true) {
    if (!is(lex::TokenKind::Identifier)) {
      diagnoseError("expected field name in struct literal");
      return false;
    }

    const std::string fieldName = CurrentToken_.getText().str();
    consumeToken();

    if (!expectAndConsume(lex::TokenKind::Colon)) {
      return false;
    }

    auto valueExpr = parseExpr();
    if (!valueExpr.hasValue()) {
      return false;
    }

    expr.addFieldInit(ast::StructInitExpr::FieldInit(
        basic::StringRef(fieldName),
        valueExpr.takeValue()));

    if (!consumeIf(lex::TokenKind::Comma)) {
      break;
    }

    if (is(lex::TokenKind::RBrace)) {
      break;
    }
  }

  return true;
}

//===----------------------------------------------------------------------===//
// Array literal
//===----------------------------------------------------------------------===//

ParserResult<ast::ArrayExpr> Parser::parseArrayLiteral() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::LBracket)) {
    return ParserResult<ast::ArrayExpr>::failure();
  }

  auto expr = std::make_unique<ast::ArrayExpr>(
      makeRangeFromTokens(beginToken, beginToken));

  if (!is(lex::TokenKind::RBracket)) {
    if (!parseArrayElementList(*expr)) {
      return ParserResult<ast::ArrayExpr>::failure();
    }
  }

  if (!expectAndConsume(lex::TokenKind::RBracket)) {
    return ParserResult<ast::ArrayExpr>::failure();
  }

  expr->setSourceRange(makeRangeFromTokens(beginToken, PreviousToken_));
  return ParserResult<ast::ArrayExpr>(std::move(expr));
}

bool Parser::parseArrayElementList(ast::ArrayExpr &arrayExpr) {
  while (true) {
    auto element = parseExpr();
    if (!element.hasValue()) {
      return false;
    }

    arrayExpr.addElement(element.takeValue());

    if (!consumeIf(lex::TokenKind::Comma)) {
      break;
    }

    if (is(lex::TokenKind::RBracket)) {
      break;
    }
  }

  return true;
}

//===----------------------------------------------------------------------===//
// Sizeof
//===----------------------------------------------------------------------===//

ParserResult<ast::SizeofExpr> Parser::parseSizeofExpr() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwSizeof)) {
    return ParserResult<ast::SizeofExpr>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::LParen)) {
    return ParserResult<ast::SizeofExpr>::failure();
  }

  auto type = parseType();
  if (!type.hasValue()) {
    return ParserResult<ast::SizeofExpr>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::RParen)) {
    return ParserResult<ast::SizeofExpr>::failure();
  }

  auto expr = std::make_unique<ast::SizeofExpr>(
      makeRangeFromTokens(beginToken, PreviousToken_),
      type.takeValue());
  return ParserResult<ast::SizeofExpr>(std::move(expr));
}

//===----------------------------------------------------------------------===//
// Postfix suffix parsing
//===----------------------------------------------------------------------===//

ParserResult<ast::CallExpr> Parser::parseCallSuffix(
    std::unique_ptr<ast::Expr> callee) {
  const basic::SourceLocation beginLoc = callee->getBeginLoc();

  if (!expectAndConsume(lex::TokenKind::LParen)) {
    return ParserResult<ast::CallExpr>::failure();
  }

  auto expr = std::make_unique<ast::CallExpr>(
      makeRangeFromLocations(beginLoc, beginLoc),
      std::move(callee));

  if (!is(lex::TokenKind::RParen)) {
    if (!parseCallArgumentList(*expr)) {
      return ParserResult<ast::CallExpr>::failure();
    }
  }

  if (!expectAndConsume(lex::TokenKind::RParen)) {
    return ParserResult<ast::CallExpr>::failure();
  }

  expr->setSourceRange(makeRangeFromLocations(beginLoc, PreviousToken_.getRange().getEnd()));
  return ParserResult<ast::CallExpr>(std::move(expr));
}

bool Parser::parseCallArgumentList(ast::CallExpr &callExpr) {
  while (true) {
    auto arg = parseExpr();
    if (!arg.hasValue()) {
      return false;
    }

    callExpr.addArgument(arg.takeValue());

    if (!consumeIf(lex::TokenKind::Comma)) {
      break;
    }

    if (is(lex::TokenKind::RParen)) {
      break;
    }
  }

  return true;
}

ParserResult<ast::MemberExpr> Parser::parseMemberSuffix(
    std::unique_ptr<ast::Expr> baseExpr) {
  const basic::SourceLocation beginLoc = baseExpr->getBeginLoc();

  if (!expectAndConsume(lex::TokenKind::Dot)) {
    return ParserResult<ast::MemberExpr>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected member name after '.'");
    return ParserResult<ast::MemberExpr>::failure();
  }

  const std::string memberName = CurrentToken_.getText().str();
  const lex::Token endToken = CurrentToken_;
  consumeToken();

  auto expr = std::make_unique<ast::MemberExpr>(
      makeRangeFromLocations(beginLoc, endToken.getRange().getEnd()),
      std::move(baseExpr),
      basic::StringRef(memberName));
  return ParserResult<ast::MemberExpr>(std::move(expr));
}

ParserResult<ast::IndexExpr> Parser::parseIndexSuffix(
    std::unique_ptr<ast::Expr> baseExpr) {
  const basic::SourceLocation beginLoc = baseExpr->getBeginLoc();

  if (!expectAndConsume(lex::TokenKind::LBracket)) {
    return ParserResult<ast::IndexExpr>::failure();
  }

  auto indexExpr = parseExpr();
  if (!indexExpr.hasValue()) {
    return ParserResult<ast::IndexExpr>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::RBracket)) {
    return ParserResult<ast::IndexExpr>::failure();
  }

  auto expr = std::make_unique<ast::IndexExpr>(
      makeRangeFromLocations(beginLoc, PreviousToken_.getRange().getEnd()),
      std::move(baseExpr),
      indexExpr.takeValue());
  return ParserResult<ast::IndexExpr>(std::move(expr));
}

ParserResult<ast::CastExpr> Parser::parseCastSuffix(
    std::unique_ptr<ast::Expr> valueExpr) {
  const basic::SourceLocation beginLoc = valueExpr->getBeginLoc();

  if (!expectAndConsume(lex::TokenKind::KwAs)) {
    return ParserResult<ast::CastExpr>::failure();
  }

  auto targetType = parseType();
  if (!targetType.hasValue()) {
    return ParserResult<ast::CastExpr>::failure();
  }

  auto expr = std::make_unique<ast::CastExpr>(
      makeRangeFromLocations(beginLoc, targetType.getValue()->getEndLoc()),
      std::move(valueExpr),
      targetType.takeValue());
  return ParserResult<ast::CastExpr>(std::move(expr));
}

} // namespace parse
} // namespace veyra