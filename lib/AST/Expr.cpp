//===--- Expr.cpp - Veyra Expression AST Nodes ----------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for expression AST node support in the Veyra compiler
// toolchain. This file provides expression helper enums, operator naming,
// token-to-operator classification, and the stable implementation anchor for
// future out-of-line expression behavior used by parsing, semantic analysis,
// diagnostics, constant evaluation, and later VIR lowering.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/Expr.h"

namespace veyra {
namespace ast {

const char *toString(LiteralKind kind) noexcept {
  switch (kind) {
    case LiteralKind::Invalid:
      return "Invalid";
    case LiteralKind::Integer:
      return "Integer";
    case LiteralKind::Float:
      return "Float";
    case LiteralKind::Boolean:
      return "Boolean";
    case LiteralKind::String:
      return "String";
  }

  return "Invalid";
}

const char *toString(UnaryOperatorKind kind) noexcept {
  switch (kind) {
    case UnaryOperatorKind::Invalid:
      return "Invalid";
    case UnaryOperatorKind::Plus:
      return "Plus";
    case UnaryOperatorKind::Minus:
      return "Minus";
    case UnaryOperatorKind::LogicalNot:
      return "LogicalNot";
    case UnaryOperatorKind::AddressOf:
      return "AddressOf";
    case UnaryOperatorKind::Dereference:
      return "Dereference";
  }

  return "Invalid";
}

const char *toString(BinaryOperatorKind kind) noexcept {
  switch (kind) {
    case BinaryOperatorKind::Invalid:
      return "Invalid";

    case BinaryOperatorKind::Add:
      return "Add";
    case BinaryOperatorKind::Sub:
      return "Sub";
    case BinaryOperatorKind::Mul:
      return "Mul";
    case BinaryOperatorKind::Div:
      return "Div";
    case BinaryOperatorKind::Mod:
      return "Mod";

    case BinaryOperatorKind::Equal:
      return "Equal";
    case BinaryOperatorKind::NotEqual:
      return "NotEqual";
    case BinaryOperatorKind::Less:
      return "Less";
    case BinaryOperatorKind::LessEqual:
      return "LessEqual";
    case BinaryOperatorKind::Greater:
      return "Greater";
    case BinaryOperatorKind::GreaterEqual:
      return "GreaterEqual";

    case BinaryOperatorKind::LogicalAnd:
      return "LogicalAnd";
    case BinaryOperatorKind::LogicalOr:
      return "LogicalOr";
  }

  return "Invalid";
}

UnaryOperatorKind unaryOperatorFromToken(lex::TokenKind kind) noexcept {
  switch (kind) {
    case lex::TokenKind::Plus:
      return UnaryOperatorKind::Plus;
    case lex::TokenKind::Minus:
      return UnaryOperatorKind::Minus;
    case lex::TokenKind::Exclaim:
      return UnaryOperatorKind::LogicalNot;
    case lex::TokenKind::Amp:
      return UnaryOperatorKind::AddressOf;
    case lex::TokenKind::Star:
      return UnaryOperatorKind::Dereference;
    default:
      return UnaryOperatorKind::Invalid;
  }
}

BinaryOperatorKind binaryOperatorFromToken(lex::TokenKind kind) noexcept {
  switch (kind) {
    case lex::TokenKind::Plus:
      return BinaryOperatorKind::Add;
    case lex::TokenKind::Minus:
      return BinaryOperatorKind::Sub;
    case lex::TokenKind::Star:
      return BinaryOperatorKind::Mul;
    case lex::TokenKind::Slash:
      return BinaryOperatorKind::Div;
    case lex::TokenKind::Percent:
      return BinaryOperatorKind::Mod;

    case lex::TokenKind::EqualEqual:
      return BinaryOperatorKind::Equal;
    case lex::TokenKind::ExclaimEqual:
      return BinaryOperatorKind::NotEqual;
    case lex::TokenKind::Less:
      return BinaryOperatorKind::Less;
    case lex::TokenKind::LessEqual:
      return BinaryOperatorKind::LessEqual;
    case lex::TokenKind::Greater:
      return BinaryOperatorKind::Greater;
    case lex::TokenKind::GreaterEqual:
      return BinaryOperatorKind::GreaterEqual;

    case lex::TokenKind::AmpAmp:
      return BinaryOperatorKind::LogicalAnd;
    case lex::TokenKind::PipePipe:
      return BinaryOperatorKind::LogicalOr;

    default:
      return BinaryOperatorKind::Invalid;
  }
}

// Intentionally minimal for v0.1.
//
// Most expression node operations are currently implemented inline in
// Expr.h to keep the first commercial-grade AST layer simple, explicit,
// and easy to audit while the parser/sema/expression typing surface is
// still stabilizing.
//
// Future out-of-line logic that naturally belongs here includes:
//
//   - expression pretty-print helpers
//   - literal formatting helpers
//   - operator spelling helpers
//   - constant-expression convenience predicates
//   - call/member/index shape queries
//   - struct/array initializer validation helpers
//   - AST dumping support hooks
//   - VIR lowering preclassification helpers

} // namespace ast
} // namespace veyra