//===--- ParseType.cpp - Veyra Type Parsing -------------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Type parsing implementation for the Veyra compiler toolchain. This file
// provides recursive-descent parsing for the Veyra type grammar, including
// builtin primitive types, named types, pointer types, fixed-size array types,
// and function types.
//
//===----------------------------------------------------------------------===//

#include "veyra/Parse/Parser.h"
#include "veyra/Lex/LiteralParser.h"

#include <utility>

namespace veyra {
namespace parse {

//===----------------------------------------------------------------------===//
// Type entry
//===----------------------------------------------------------------------===//

ParserResult<ast::TypeNode> Parser::parseType() {
  if (is(lex::TokenKind::KwFunc)) {
    return parseFunctionType();
  }

  if (is(lex::TokenKind::Star)) {
    return parsePointerType();
  }

  if (is(lex::TokenKind::LBracket)) {
    return parseArrayType();
  }

  if (isTypeStarter()) {
    if (is(lex::TokenKind::Identifier)) {
      return parseNamedType();
    }
    return parsePrimitiveType();
  }

  diagnoseError("expected type");
  return ParserResult<ast::TypeNode>::failure();
}

//===----------------------------------------------------------------------===//
// Function type
// Grammar:
//   function_type ::= "func" "(" [ function_type_params ] ")" "->" type
//===----------------------------------------------------------------------===//

ParserResult<ast::TypeNode> Parser::parseFunctionType() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwFunc)) {
    return ParserResult<ast::TypeNode>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::LParen)) {
    return ParserResult<ast::TypeNode>::failure();
  }

  auto functionType = std::make_unique<ast::FunctionTypeNode>(
      makeRangeFromTokens(beginToken, beginToken));

  if (!is(lex::TokenKind::RParen)) {
    if (!parseFunctionTypeParamList(*functionType)) {
      return ParserResult<ast::TypeNode>::failure();
    }
  }

  if (!expectAndConsume(lex::TokenKind::RParen)) {
    return ParserResult<ast::TypeNode>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Arrow)) {
    return ParserResult<ast::TypeNode>::failure();
  }

  auto returnType = parseType();
  if (!returnType.hasValue()) {
    return ParserResult<ast::TypeNode>::failure();
  }

  functionType->setReturnType(returnType.takeValue());
  functionType->setSourceRange(makeRangeFromTokens(beginToken, PreviousToken_));

  return ParserResult<ast::TypeNode>(
      std::unique_ptr<ast::TypeNode>(functionType.release()));
}

bool Parser::parseFunctionTypeParamList(ast::FunctionTypeNode &typeNode) {
  while (true) {
    auto paramType = parseType();
    if (!paramType.hasValue()) {
      return false;
    }

    typeNode.addParamType(paramType.takeValue());

    if (!consumeIf(lex::TokenKind::Comma)) {
      break;
    }

    if (is(lex::TokenKind::RParen)) {
      break;
    }
  }

  return true;
}

//===----------------------------------------------------------------------===//
// Pointer type
// Grammar:
//   pointer_type ::= "*" type
//===----------------------------------------------------------------------===//

ParserResult<ast::TypeNode> Parser::parsePointerType() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::Star)) {
    return ParserResult<ast::TypeNode>::failure();
  }

  auto pointeeType = parseType();
  if (!pointeeType.hasValue()) {
    return ParserResult<ast::TypeNode>::failure();
  }

  auto pointerType = std::make_unique<ast::PointerTypeNode>(
      makeRangeFromLocations(beginToken.getLocation(),
                             pointeeType.getValue()->getEndLoc()),
      pointeeType.takeValue());

  return ParserResult<ast::TypeNode>(
      std::unique_ptr<ast::TypeNode>(pointerType.release()));
}

//===----------------------------------------------------------------------===//
// Array type
// Grammar:
//   array_type ::= "[" integer_literal "]" type
//===----------------------------------------------------------------------===//

ParserResult<ast::TypeNode> Parser::parseArrayType() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::LBracket)) {
    return ParserResult<ast::TypeNode>::failure();
  }

  if (!is(lex::TokenKind::IntegerLiteral)) {
    diagnoseError("expected integer literal as array size");
    return ParserResult<ast::TypeNode>::failure();
  }

  const lex::Token countToken = CurrentToken_;

  auto parsedCountOrError = lex::LiteralParser::parseIntegerLiteral(countToken);
  if (!parsedCountOrError.hasValue()) {
    diagnoseError("invalid array size literal");
    return ParserResult<ast::TypeNode>::failure();
  }

  const auto parsedCount = parsedCountOrError.getValue();
  if (!parsedCount.Valid || parsedCount.Overflowed) {
    diagnoseError("array size literal is invalid or overflowed");
    return ParserResult<ast::TypeNode>::failure();
  }

  consumeToken();

  if (!expectAndConsume(lex::TokenKind::RBracket)) {
    return ParserResult<ast::TypeNode>::failure();
  }

  auto elementType = parseType();
  if (!elementType.hasValue()) {
    return ParserResult<ast::TypeNode>::failure();
  }

  auto arrayType = std::make_unique<ast::ArrayTypeNode>(
      makeRangeFromLocations(beginToken.getLocation(),
                             elementType.getValue()->getEndLoc()),
      parsedCount.Value,
      elementType.takeValue());

  return ParserResult<ast::TypeNode>(
      std::unique_ptr<ast::TypeNode>(arrayType.release()));
}

//===----------------------------------------------------------------------===//
// Named type
// Grammar:
//   named_type ::= identifier
//===----------------------------------------------------------------------===//

ParserResult<ast::TypeNode> Parser::parseNamedType() {
  const lex::Token token = CurrentToken_;

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected type name");
    return ParserResult<ast::TypeNode>::failure();
  }

  const std::string name = token.getText().str();
  consumeToken();

  auto namedType = std::make_unique<ast::NamedTypeNode>(
      makeRangeFromTokens(token, token),
      basic::StringRef(name));

  return ParserResult<ast::TypeNode>(
      std::unique_ptr<ast::TypeNode>(namedType.release()));
}

//===----------------------------------------------------------------------===//
// Primitive type
// Grammar:
//   primitive_type ::= "void" | "bool" | "i8" | ...
//===----------------------------------------------------------------------===//

ParserResult<ast::TypeNode> Parser::parsePrimitiveType() {
  const lex::Token token = CurrentToken_;

  if (!lex::isBuiltinTypeKeyword(token.getKind())) {
    diagnoseError("expected builtin primitive type");
    return ParserResult<ast::TypeNode>::failure();
  }

  const ast::BuiltinTypeKind builtinKind =
      ast::builtinTypeFromKeyword(token.getText());

  if (builtinKind == ast::BuiltinTypeKind::Invalid) {
    diagnoseError("invalid builtin type keyword");
    return ParserResult<ast::TypeNode>::failure();
  }

  consumeToken();

  auto builtinType = std::make_unique<ast::BuiltinTypeNode>(
      makeRangeFromTokens(token, token),
      builtinKind);

  return ParserResult<ast::TypeNode>(
      std::unique_ptr<ast::TypeNode>(builtinType.release()));
}

} // namespace parse
} // namespace veyra