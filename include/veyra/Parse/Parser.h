//===--- Parser.h - Veyra Recursive-Descent Parser ------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public parser declarations for the Veyra compiler toolchain. This subsystem
// defines the main recursive-descent parser for the Veyra language grammar,
// coordinating lexical token consumption, parser scope tracking, parse-context
// state, AST construction, diagnostics emission, and grammar-specific parsing
// entry points for declarations, statements, expressions, and types.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_PARSE_PARSER_H
#define VEYRA_PARSE_PARSER_H

#include "veyra/AST/ASTContext.h"
#include "veyra/AST/Decl.h"
#include "veyra/AST/Expr.h"
#include "veyra/AST/Module.h"
#include "veyra/AST/Stmt.h"
#include "veyra/AST/Type.h"
#include "veyra/Lex/Lexer.h"
#include "veyra/Lex/Token.h"
#include "veyra/Parse/ParseContext.h"
#include "veyra/Parse/ParserResult.h"
#include "veyra/Parse/Scope.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace veyra {
namespace parse {

class Parser final {
public:
  Parser(ast::ASTContext &astContext,
         ParseContext &parseContext,
         basic::FileID fileID);

  Parser(const Parser &) = delete;
  Parser &operator=(const Parser &) = delete;

  Parser(Parser &&) = delete;
  Parser &operator=(Parser &&) = delete;

  ~Parser() = default;

  //===--------------------------------------------------------------------===//
  // Core state access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ast::ASTContext &getASTContext() noexcept {
    return ASTContext_;
  }

  [[nodiscard]] const ast::ASTContext &getASTContext() const noexcept {
    return ASTContext_;
  }

  [[nodiscard]] ParseContext &getParseContext() noexcept {
    return ParseContext_;
  }

  [[nodiscard]] const ParseContext &getParseContext() const noexcept {
    return ParseContext_;
  }

  [[nodiscard]] basic::SourceManager &getSourceManager() noexcept {
    return ParseContext_.getSourceManager();
  }

  [[nodiscard]] const basic::SourceManager &getSourceManager() const noexcept {
    return ParseContext_.getSourceManager();
  }

  [[nodiscard]] basic::DiagnosticEngine &getDiagnostics() noexcept {
    return ParseContext_.getDiagnostics();
  }

  [[nodiscard]] const basic::DiagnosticEngine &getDiagnostics() const noexcept {
    return ParseContext_.getDiagnostics();
  }

  [[nodiscard]] basic::FileID getFileID() const noexcept {
    return FileID_;
  }

  [[nodiscard]] lex::Lexer &getLexer() noexcept {
    return Lexer_;
  }

  [[nodiscard]] const lex::Lexer &getLexer() const noexcept {
    return Lexer_;
  }

  [[nodiscard]] const ScopeStack &getScopeStack() const noexcept {
    return ScopeStack_;
  }

  [[nodiscard]] ScopeStack &getScopeStack() noexcept {
    return ScopeStack_;
  }

  //===--------------------------------------------------------------------===//
  // Token stream access
  //===--------------------------------------------------------------------===//

  [[nodiscard]] const lex::Token &currentToken() const noexcept {
    return CurrentToken_;
  }

  [[nodiscard]] const lex::Token &previousToken() const noexcept {
    return PreviousToken_;
  }

  [[nodiscard]] bool isEOF() const noexcept {
    return CurrentToken_.isEOF();
  }

  [[nodiscard]] bool is(lex::TokenKind kind) const noexcept {
    return CurrentToken_.is(kind);
  }

  [[nodiscard]] bool isNot(lex::TokenKind kind) const noexcept {
    return CurrentToken_.isNot(kind);
  }

  [[nodiscard]] bool peekIs(lex::TokenKind kind);

  void consumeToken();
  bool consumeIf(lex::TokenKind kind);
  bool expect(lex::TokenKind kind);
  bool expectAndConsume(lex::TokenKind kind);

  //===--------------------------------------------------------------------===//
  // Top-level parse entry points
  //===--------------------------------------------------------------------===//

  [[nodiscard]] std::unique_ptr<ast::Module> parseModule();
  [[nodiscard]] ParserResult<ast::Decl> parseTopLevelDecl();

  [[nodiscard]] ParserResult<ast::Decl> parseDecl();
  [[nodiscard]] ParserResult<ast::Stmt> parseStmt();
  [[nodiscard]] ParserResult<ast::Expr> parseExpr();
  [[nodiscard]] ParserResult<ast::TypeNode> parseType();

  //===--------------------------------------------------------------------===//
  // Declaration parsing
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ParserResult<ast::ModuleDecl> parseModuleDecl();
  [[nodiscard]] ParserResult<ast::ImportDecl> parseImportDecl();
  [[nodiscard]] ParserResult<ast::Decl> parseExternDecl();
  [[nodiscard]] ParserResult<ast::TypeAliasDecl> parseTypeAliasDecl();
  [[nodiscard]] ParserResult<ast::ConstDecl> parseConstDecl();
  [[nodiscard]] ParserResult<ast::FuncDecl> parseFuncDecl(bool isExtern = false);
  [[nodiscard]] ParserResult<ast::StructDecl> parseStructDecl();
  [[nodiscard]] ParserResult<ast::EnumDecl> parseEnumDecl();
  [[nodiscard]] ParserResult<ast::FieldDecl> parseFieldDecl();
  [[nodiscard]] ParserResult<ast::ParamDecl> parseParamDecl();

  //===--------------------------------------------------------------------===//
  // Statement parsing
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ParserResult<ast::BlockStmt> parseBlockStmt();
  [[nodiscard]] ParserResult<ast::IfStmt> parseIfStmt();
  [[nodiscard]] ParserResult<ast::WhileStmt> parseWhileStmt();
  [[nodiscard]] ParserResult<ast::ForStmt> parseForStmt();
  [[nodiscard]] ParserResult<ast::ReturnStmt> parseReturnStmt();
  [[nodiscard]] ParserResult<ast::BreakStmt> parseBreakStmt();
  [[nodiscard]] ParserResult<ast::ContinueStmt> parseContinueStmt();
  [[nodiscard]] ParserResult<ast::ExprStmt> parseExprStmt();
  [[nodiscard]] ParserResult<ast::LetStmt> parseLetStmt();
  [[nodiscard]] ParserResult<ast::VarStmt> parseVarStmt();

  //===--------------------------------------------------------------------===//
  // Expression parsing
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ParserResult<ast::Expr> parseAssignmentExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseLogicalOrExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseLogicalAndExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseEqualityExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseRelationalExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseAdditiveExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseMultiplicativeExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseUnaryExpr();
  [[nodiscard]] ParserResult<ast::Expr> parsePostfixExpr();
  [[nodiscard]] ParserResult<ast::Expr> parsePrimaryExpr();

  [[nodiscard]] ParserResult<ast::NameExpr> parseNameExpr();
  [[nodiscard]] ParserResult<ast::LiteralExpr> parseLiteralExpr();
  [[nodiscard]] ParserResult<ast::Expr> parseParenExpr();
  [[nodiscard]] ParserResult<ast::StructInitExpr> parseStructLiteral();
  [[nodiscard]] ParserResult<ast::ArrayExpr> parseArrayLiteral();
  [[nodiscard]] ParserResult<ast::SizeofExpr> parseSizeofExpr();

  [[nodiscard]] ParserResult<ast::Expr> parsePostfixSuffixes(
      std::unique_ptr<ast::Expr> baseExpr);

  [[nodiscard]] ParserResult<ast::CallExpr> parseCallSuffix(
      std::unique_ptr<ast::Expr> callee);

  [[nodiscard]] ParserResult<ast::MemberExpr> parseMemberSuffix(
      std::unique_ptr<ast::Expr> baseExpr);

  [[nodiscard]] ParserResult<ast::IndexExpr> parseIndexSuffix(
      std::unique_ptr<ast::Expr> baseExpr);

  [[nodiscard]] ParserResult<ast::CastExpr> parseCastSuffix(
      std::unique_ptr<ast::Expr> valueExpr);

  //===--------------------------------------------------------------------===//
  // Type parsing
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ParserResult<ast::TypeNode> parseFunctionType();
  [[nodiscard]] ParserResult<ast::TypeNode> parsePointerType();
  [[nodiscard]] ParserResult<ast::TypeNode> parseArrayType();
  [[nodiscard]] ParserResult<ast::TypeNode> parseNamedType();
  [[nodiscard]] ParserResult<ast::TypeNode> parsePrimitiveType();

  //===--------------------------------------------------------------------===//
  // List helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool parseParamList(ast::FuncDecl &funcDecl);
  [[nodiscard]] bool parseStructFieldList(ast::StructDecl &structDecl);
  [[nodiscard]] bool parseEnumVariantList(ast::EnumDecl &enumDecl);
  [[nodiscard]] bool parseFunctionTypeParamList(ast::FunctionTypeNode &typeNode);
  [[nodiscard]] bool parseCallArgumentList(ast::CallExpr &callExpr);
  [[nodiscard]] bool parseArrayElementList(ast::ArrayExpr &arrayExpr);
  [[nodiscard]] bool parseStructFieldInitList(ast::StructInitExpr &expr);

  //===--------------------------------------------------------------------===//
  // Error recovery / synchronization
  //===--------------------------------------------------------------------===//

  void synchronizeAfterDecl();
  void synchronizeAfterStmt();
  void synchronizeAfterExpr();
  void synchronizeTo(lex::TokenKind kind);
  void synchronizeToAny(const lex::TokenKind *kinds, std::size_t count);

  //===--------------------------------------------------------------------===//
  // Diagnostics helpers
  //===--------------------------------------------------------------------===//

  void diagnoseExpectedToken(lex::TokenKind expectedKind);
  void diagnoseUnexpectedToken();
  void diagnoseError(const char *message);
  void diagnoseErrorAt(const lex::Token &token, const char *message);

  //===--------------------------------------------------------------------===//
  // Parser-scope helpers
  //===--------------------------------------------------------------------===//

  Scope &pushScope(ScopeKind kind);
  void popScope() noexcept;

  [[nodiscard]] Scope *currentScope() noexcept {
    return ScopeStack_.current();
  }

  [[nodiscard]] const Scope *currentScope() const noexcept {
    return ScopeStack_.current();
  }

  [[nodiscard]] bool isInsideLoop() const noexcept {
    return ParseContext_.isInsideLoop();
  }

  [[nodiscard]] bool isInsideFunction() const noexcept {
    return ParseContext_.isInsideFunction();
  }

  [[nodiscard]] bool declareInCurrentScope(basic::StringRef name,
                                           ScopeSymbolKind kind);

private:
  //===--------------------------------------------------------------------===//
  // Internal token helpers
  //===--------------------------------------------------------------------===//

  void primeTokenStream();

  [[nodiscard]] basic::SourceLocation currentLocation() const noexcept {
    return CurrentToken_.getLocation();
  }

  [[nodiscard]] basic::SourceRange currentRange() const noexcept {
    return CurrentToken_.getRange();
  }

  [[nodiscard]] basic::SourceRange makeRangeFromTokens(
      const lex::Token &beginToken,
      const lex::Token &endToken) const noexcept;

  [[nodiscard]] basic::SourceRange makeRangeFromLocations(
      basic::SourceLocation begin,
      basic::SourceLocation end) const noexcept;

  [[nodiscard]] bool isDeclStarter() const noexcept;
  [[nodiscard]] bool isStmtStarter() const noexcept;
  [[nodiscard]] bool isExprStarter() const noexcept;
  [[nodiscard]] bool isTypeStarter() const noexcept;

  //===--------------------------------------------------------------------===//
  // Small AST construction helpers
  //===--------------------------------------------------------------------===//

  [[nodiscard]] ast::LiteralKind classifyLiteralKind(
      lex::TokenKind tokenKind) const noexcept;

  [[nodiscard]] ast::UnaryOperatorKind classifyUnaryOperator(
      lex::TokenKind tokenKind) const noexcept;

  [[nodiscard]] ast::BinaryOperatorKind classifyBinaryOperator(
      lex::TokenKind tokenKind) const noexcept;

private:
  ast::ASTContext &ASTContext_;
  ParseContext &ParseContext_;
  basic::FileID FileID_ = 0;
  lex::Lexer Lexer_;
  ScopeStack ScopeStack_;
  lex::Token CurrentToken_;
  lex::Token PreviousToken_;
};

} // namespace parse
} // namespace veyra

#endif // VEYRA_PARSE_PARSER_H