//===--- ParseDecl.cpp - Veyra Declaration Parsing ------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Declaration parsing implementation for the Veyra compiler toolchain. This
// file provides recursive-descent parsing for top-level and declaration grammar
// constructs including module declarations, imports, extern functions, type
// aliases, constants, functions, structs, enums, fields, and parameters.
//
//===----------------------------------------------------------------------===//

#include "veyra/Parse/Parser.h"

#include <utility>

namespace veyra {
namespace parse {

namespace {

static basic::StringRef requireIdentifierText(const lex::Token &token) noexcept {
  return token.getText();
}

} // namespace

//===----------------------------------------------------------------------===//
// Declaration parsing
//===----------------------------------------------------------------------===//

ParserResult<ast::ModuleDecl> Parser::parseModuleDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwModule)) {
    return ParserResult<ast::ModuleDecl>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected module name");
    return ParserResult<ast::ModuleDecl>::failure();
  }

  std::string qualifiedName;
  {
    qualifiedName = CurrentToken_.getText().str();
    consumeToken();

    while (is(lex::TokenKind::Dot)) {
      consumeToken();

      if (!is(lex::TokenKind::Identifier)) {
        diagnoseError("expected identifier after '.' in module name");
        return ParserResult<ast::ModuleDecl>::failure();
      }

      qualifiedName += ".";
      qualifiedName += CurrentToken_.getText().str();
      consumeToken();
    }
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::ModuleDecl>::failure();
  }

  const lex::Token endToken = PreviousToken_;
  auto decl = std::make_unique<ast::ModuleDecl>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(qualifiedName));
  return ParserResult<ast::ModuleDecl>(std::move(decl));
}

ParserResult<ast::ImportDecl> Parser::parseImportDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwImport)) {
    return ParserResult<ast::ImportDecl>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected import name");
    return ParserResult<ast::ImportDecl>::failure();
  }

  std::string qualifiedName;
  {
    qualifiedName = CurrentToken_.getText().str();
    consumeToken();

    while (is(lex::TokenKind::Dot)) {
      consumeToken();

      if (!is(lex::TokenKind::Identifier)) {
        diagnoseError("expected identifier after '.' in import name");
        return ParserResult<ast::ImportDecl>::failure();
      }

      qualifiedName += ".";
      qualifiedName += CurrentToken_.getText().str();
      consumeToken();
    }
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::ImportDecl>::failure();
  }

  declareInCurrentScope(basic::StringRef(qualifiedName), ScopeSymbolKind::Import);

  const lex::Token endToken = PreviousToken_;
  auto decl = std::make_unique<ast::ImportDecl>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(qualifiedName));
  return ParserResult<ast::ImportDecl>(std::move(decl));
}

ParserResult<ast::Decl> Parser::parseExternDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwExtern)) {
    return ParserResult<ast::Decl>::failure();
  }

  if (!is(lex::TokenKind::KwFunc)) {
    diagnoseError("expected 'func' after 'extern'");
    return ParserResult<ast::Decl>::failure();
  }

  auto funcDecl = parseFuncDecl(true);
  if (!funcDecl.hasValue()) {
    return ParserResult<ast::Decl>::failure();
  }

  auto value = funcDecl.takeValue();
  value->setSourceRange(makeRangeFromTokens(beginToken, PreviousToken_));
  return ParserResult<ast::Decl>(std::unique_ptr<ast::Decl>(value.release()));
}

ParserResult<ast::TypeAliasDecl> Parser::parseTypeAliasDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwType)) {
    return ParserResult<ast::TypeAliasDecl>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected type alias name");
    return ParserResult<ast::TypeAliasDecl>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  if (!expectAndConsume(lex::TokenKind::Equal)) {
    return ParserResult<ast::TypeAliasDecl>::failure();
  }

  auto aliasedType = parseType();
  if (!aliasedType.hasValue()) {
    return ParserResult<ast::TypeAliasDecl>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::TypeAliasDecl>::failure();
  }

  declareInCurrentScope(basic::StringRef(name), ScopeSymbolKind::TypeAlias);

  const lex::Token endToken = PreviousToken_;
  auto decl = std::make_unique<ast::TypeAliasDecl>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(name),
      aliasedType.takeValue());
  return ParserResult<ast::TypeAliasDecl>(std::move(decl));
}

ParserResult<ast::ConstDecl> Parser::parseConstDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwConst)) {
    return ParserResult<ast::ConstDecl>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected constant name");
    return ParserResult<ast::ConstDecl>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  if (!expectAndConsume(lex::TokenKind::Colon)) {
    return ParserResult<ast::ConstDecl>::failure();
  }

  auto type = parseType();
  if (!type.hasValue()) {
    return ParserResult<ast::ConstDecl>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Equal)) {
    return ParserResult<ast::ConstDecl>::failure();
  }

  auto initializer = parseExpr();
  if (!initializer.hasValue()) {
    return ParserResult<ast::ConstDecl>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::ConstDecl>::failure();
  }

  declareInCurrentScope(basic::StringRef(name), ScopeSymbolKind::ImmutableLocal);

  const lex::Token endToken = PreviousToken_;
  auto decl = std::make_unique<ast::ConstDecl>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(name),
      type.takeValue(),
      initializer.takeValue());
  return ParserResult<ast::ConstDecl>(std::move(decl));
}

ParserResult<ast::FuncDecl> Parser::parseFuncDecl(bool isExtern) {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwFunc)) {
    return ParserResult<ast::FuncDecl>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected function name");
    return ParserResult<ast::FuncDecl>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  auto decl = std::make_unique<ast::FuncDecl>(
      makeRangeFromTokens(beginToken, beginToken),
      basic::StringRef(name));
  decl->setExtern(isExtern);

  declareInCurrentScope(basic::StringRef(name), ScopeSymbolKind::Function);

  if (!expectAndConsume(lex::TokenKind::LParen)) {
    return ParserResult<ast::FuncDecl>::failure();
  }

  pushScope(ScopeKind::Function);
  ParseContext_.enterFunction();

  if (!is(lex::TokenKind::RParen)) {
    if (!parseParamList(*decl)) {
      ParseContext_.leaveFunction();
      popScope();
      return ParserResult<ast::FuncDecl>::failure();
    }
  }

  if (!expectAndConsume(lex::TokenKind::RParen)) {
    ParseContext_.leaveFunction();
    popScope();
    return ParserResult<ast::FuncDecl>::failure();
  }

  if (consumeIf(lex::TokenKind::Arrow)) {
    auto returnType = parseType();
    if (!returnType.hasValue()) {
      ParseContext_.leaveFunction();
      popScope();
      return ParserResult<ast::FuncDecl>::failure();
    }
    decl->setReturnType(returnType.takeValue());
  }

  if (isExtern) {
    if (!expectAndConsume(lex::TokenKind::Semicolon)) {
      ParseContext_.leaveFunction();
      popScope();
      return ParserResult<ast::FuncDecl>::failure();
    }

    ParseContext_.leaveFunction();
    popScope();

    const lex::Token endToken = PreviousToken_;
    decl->setSourceRange(makeRangeFromTokens(beginToken, endToken));
    return ParserResult<ast::FuncDecl>(std::move(decl));
  }

  auto body = parseBlockStmt();
  if (!body.hasValue()) {
    ParseContext_.leaveFunction();
    popScope();
    return ParserResult<ast::FuncDecl>::failure();
  }

  decl->setBody(std::unique_ptr<ast::Stmt>(body.takeValue().release()));

  ParseContext_.leaveFunction();
  popScope();

  const lex::Token endToken = PreviousToken_;
  decl->setSourceRange(makeRangeFromTokens(beginToken, endToken));
  return ParserResult<ast::FuncDecl>(std::move(decl));
}

ParserResult<ast::StructDecl> Parser::parseStructDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwStruct)) {
    return ParserResult<ast::StructDecl>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected struct name");
    return ParserResult<ast::StructDecl>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  auto decl = std::make_unique<ast::StructDecl>(
      makeRangeFromTokens(beginToken, beginToken),
      basic::StringRef(name));

  declareInCurrentScope(basic::StringRef(name), ScopeSymbolKind::Struct);

  if (!expectAndConsume(lex::TokenKind::LBrace)) {
    return ParserResult<ast::StructDecl>::failure();
  }

  pushScope(ScopeKind::Struct);

  if (!parseStructFieldList(*decl)) {
    popScope();
    return ParserResult<ast::StructDecl>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::RBrace)) {
    popScope();
    return ParserResult<ast::StructDecl>::failure();
  }

  popScope();

  const lex::Token endToken = PreviousToken_;
  decl->setSourceRange(makeRangeFromTokens(beginToken, endToken));
  return ParserResult<ast::StructDecl>(std::move(decl));
}

ParserResult<ast::EnumDecl> Parser::parseEnumDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!expectAndConsume(lex::TokenKind::KwEnum)) {
    return ParserResult<ast::EnumDecl>::failure();
  }

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected enum name");
    return ParserResult<ast::EnumDecl>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  auto decl = std::make_unique<ast::EnumDecl>(
      makeRangeFromTokens(beginToken, beginToken),
      basic::StringRef(name));

  declareInCurrentScope(basic::StringRef(name), ScopeSymbolKind::Enum);

  if (!expectAndConsume(lex::TokenKind::LBrace)) {
    return ParserResult<ast::EnumDecl>::failure();
  }

  pushScope(ScopeKind::Enum);

  if (!parseEnumVariantList(*decl)) {
    popScope();
    return ParserResult<ast::EnumDecl>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::RBrace)) {
    popScope();
    return ParserResult<ast::EnumDecl>::failure();
  }

  popScope();

  const lex::Token endToken = PreviousToken_;
  decl->setSourceRange(makeRangeFromTokens(beginToken, endToken));
  return ParserResult<ast::EnumDecl>(std::move(decl));
}

ParserResult<ast::FieldDecl> Parser::parseFieldDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected field name");
    return ParserResult<ast::FieldDecl>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  if (!expectAndConsume(lex::TokenKind::Colon)) {
    return ParserResult<ast::FieldDecl>::failure();
  }

  auto type = parseType();
  if (!type.hasValue()) {
    return ParserResult<ast::FieldDecl>::failure();
  }

  if (!expectAndConsume(lex::TokenKind::Semicolon)) {
    return ParserResult<ast::FieldDecl>::failure();
  }

  declareInCurrentScope(basic::StringRef(name), ScopeSymbolKind::Field);

  const lex::Token endToken = PreviousToken_;
  auto decl = std::make_unique<ast::FieldDecl>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(name),
      type.takeValue());
  return ParserResult<ast::FieldDecl>(std::move(decl));
}

ParserResult<ast::ParamDecl> Parser::parseParamDecl() {
  const lex::Token beginToken = CurrentToken_;

  if (!is(lex::TokenKind::Identifier)) {
    diagnoseError("expected parameter name");
    return ParserResult<ast::ParamDecl>::failure();
  }

  const std::string name = CurrentToken_.getText().str();
  consumeToken();

  if (!expectAndConsume(lex::TokenKind::Colon)) {
    return ParserResult<ast::ParamDecl>::failure();
  }

  auto type = parseType();
  if (!type.hasValue()) {
    return ParserResult<ast::ParamDecl>::failure();
  }

  declareInCurrentScope(basic::StringRef(name), ScopeSymbolKind::Parameter);

  const lex::Token endToken = PreviousToken_;
  auto decl = std::make_unique<ast::ParamDecl>(
      makeRangeFromTokens(beginToken, endToken),
      basic::StringRef(name),
      type.takeValue());
  return ParserResult<ast::ParamDecl>(std::move(decl));
}

//===----------------------------------------------------------------------===//
// List helpers used by declarations
//===----------------------------------------------------------------------===//

bool Parser::parseParamList(ast::FuncDecl &funcDecl) {
  while (true) {
    auto param = parseParamDecl();
    if (!param.hasValue()) {
      return false;
    }

    funcDecl.addParam(param.takeValue());

    if (!consumeIf(lex::TokenKind::Comma)) {
      break;
    }

    if (is(lex::TokenKind::RParen)) {
      diagnoseError("trailing comma in parameter list is not allowed in v0.1");
      return false;
    }
  }

  return true;
}

bool Parser::parseStructFieldList(ast::StructDecl &structDecl) {
  while (!isEOF() && !is(lex::TokenKind::RBrace)) {
    auto field = parseFieldDecl();
    if (!field.hasValue()) {
      return false;
    }

    structDecl.addField(field.takeValue());
  }

  return true;
}

bool Parser::parseEnumVariantList(ast::EnumDecl &enumDecl) {
  while (!isEOF() && !is(lex::TokenKind::RBrace)) {
    if (!is(lex::TokenKind::Identifier)) {
      diagnoseError("expected enum variant name");
      return false;
    }

    ast::EnumDecl::Variant variant(CurrentToken_.getText());
    consumeToken();

    if (consumeIf(lex::TokenKind::LParen)) {
      if (!is(lex::TokenKind::RParen)) {
        while (true) {
          auto payloadType = parseType();
          if (!payloadType.hasValue()) {
            return false;
          }

          variant.PayloadTypes.push_back(payloadType.takeValue());

          if (!consumeIf(lex::TokenKind::Comma)) {
            break;
          }

          if (is(lex::TokenKind::RParen)) {
            diagnoseError("trailing comma in enum payload list is not allowed in v0.1");
            return false;
          }
        }
      }

      if (!expectAndConsume(lex::TokenKind::RParen)) {
        return false;
      }
    }

    enumDecl.addVariant(std::move(variant));

    if (is(lex::TokenKind::RBrace)) {
      break;
    }

    if (!expectAndConsume(lex::TokenKind::Comma)) {
      return false;
    }

    if (is(lex::TokenKind::RBrace)) {
      break;
    }
  }

  return true;
}

} // namespace parse
} // namespace veyra