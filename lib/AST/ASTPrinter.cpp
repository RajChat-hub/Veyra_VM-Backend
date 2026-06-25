//===--- ASTPrinter.cpp - Veyra AST Pretty Printer -------------------------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public AST printer implementation for the Veyra compiler toolchain.
// This subsystem defines the stable AST printing interface used to render
// declarations, statements, expressions, types, attributes, and modules into
// deterministic, diagnostics-friendly textual form.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/ASTPrinter.h"

#include <utility>

namespace veyra {
namespace ast {

//===----------------------------------------------------------------------===//
// Enum string helpers
//===----------------------------------------------------------------------===//

const char *toString(ASTPrintStyle style) noexcept {
  switch (style) {
  case ASTPrintStyle::Invalid:
    return "Invalid";
  case ASTPrintStyle::Pretty:
    return "Pretty";
  case ASTPrintStyle::Compact:
    return "Compact";
  case ASTPrintStyle::Tree:
    return "Tree";
  case ASTPrintStyle::Debug:
    return "Debug";
  default:
    return "Invalid";
  }
}

//===----------------------------------------------------------------------===//
// Local helpers
//===----------------------------------------------------------------------===//

namespace {

inline bool shouldEmitTrailingNewline(const ASTPrintOptions &options) noexcept {
  return options.hasFlag(ASTPrintFlags::EmitTrailingNewline);
}

inline bool shouldUseMultiline(const ASTPrintOptions &options) noexcept {
  return options.multiline();
}

} // namespace

//===----------------------------------------------------------------------===//
// ASTPrinter core text helpers
//===----------------------------------------------------------------------===//

void ASTPrinter::append(basic::StringRef text) {
  Buffer_ += text.str();
}

void ASTPrinter::append(char ch) {
  Buffer_.push_back(ch);
}

void ASTPrinter::appendSpace() {
  append(' ');
}

void ASTPrinter::appendNewline() {
  if (shouldUseMultiline(Options_)) {
    append('\n');
  } else {
    appendSpace();
  }
}

void ASTPrinter::appendIndent() {
  if (!shouldUseMultiline(Options_)) {
    return;
  }

  const std::uint32_t width = Options_.getIndentWidth();
  const std::uint32_t total = IndentLevel_ * width;
  Buffer_.append(static_cast<std::size_t>(total), ' ');
}

void ASTPrinter::appendLine(basic::StringRef text) {
  appendIndent();
  append(text);
  appendNewline();
}

//===----------------------------------------------------------------------===//
// ASTPrinter append entry points
//===----------------------------------------------------------------------===//

void ASTPrinter::appendModule(const ModuleDecl *module) {
  if (module == nullptr) {
    if (Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
      append("<null-module>");
    }
    return;
  }

  append("<module>");
}

void ASTPrinter::appendDecl(const Decl *decl) {
  if (decl == nullptr) {
    if (Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
      append("<null-decl>");
    }
    return;
  }

  append("<decl>");
}

void ASTPrinter::appendStmt(const Stmt *stmt) {
  if (stmt == nullptr) {
    if (Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
      append("<null-stmt>");
    }
    return;
  }

  append("<stmt>");
}

void ASTPrinter::appendExpr(const Expr *expr) {
  if (expr == nullptr) {
    if (Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
      append("<null-expr>");
    }
    return;
  }

  append("<expr>");
}

void ASTPrinter::appendType(const TypeNode *type) {
  if (type == nullptr) {
    if (Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
      append("<null-type>");
    }
    return;
  }

  append("<type>");
}

void ASTPrinter::appendAttribute(const Attribute *attribute) {
  if (attribute == nullptr) {
    if (Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
      append("<null-attribute>");
    }
    return;
  }

  append("<attribute>");
}

//===----------------------------------------------------------------------===//
// ASTPrinter result helpers
//===----------------------------------------------------------------------===//

ASTPrintResult ASTPrinter::makeSuccessResult() {
  ASTPrintResult result(true);
  result.setText(Buffer_);
  LastResult_ = result;
  HadError_ = false;
  return LastResult_;
}

ASTPrintResult ASTPrinter::makeFailureResult(basic::StringRef message) {
  ASTPrintResult result(false);
  result.setText(Buffer_);
  result.setMessage(message);
  LastResult_ = result;
  HadError_ = true;
  return LastResult_;
}

//===----------------------------------------------------------------------===//
// ASTPrinter print entry points
//===----------------------------------------------------------------------===//

ASTPrintResult ASTPrinter::printModule(const ModuleDecl *module) {
  clearBuffer();
  IndentLevel_ = Options_.getInitialIndentLevel();

  if (module == nullptr && !Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
    return makeFailureResult("cannot print null module");
  }

  appendModule(module);

  if (shouldEmitTrailingNewline(Options_) && !Buffer_.empty() &&
      Buffer_.back() != '\n') {
    appendNewline();
  }

  return makeSuccessResult();
}

ASTPrintResult ASTPrinter::printDecl(const Decl *decl) {
  clearBuffer();
  IndentLevel_ = Options_.getInitialIndentLevel();

  if (decl == nullptr && !Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
    return makeFailureResult("cannot print null declaration");
  }

  appendDecl(decl);

  if (shouldEmitTrailingNewline(Options_) && !Buffer_.empty() &&
      Buffer_.back() != '\n') {
    appendNewline();
  }

  return makeSuccessResult();
}

ASTPrintResult ASTPrinter::printStmt(const Stmt *stmt) {
  clearBuffer();
  IndentLevel_ = Options_.getInitialIndentLevel();

  if (stmt == nullptr && !Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
    return makeFailureResult("cannot print null statement");
  }

  appendStmt(stmt);

  if (shouldEmitTrailingNewline(Options_) && !Buffer_.empty() &&
      Buffer_.back() != '\n') {
    appendNewline();
  }

  return makeSuccessResult();
}

ASTPrintResult ASTPrinter::printExpr(const Expr *expr) {
  clearBuffer();
  IndentLevel_ = Options_.getInitialIndentLevel();

  if (expr == nullptr && !Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
    return makeFailureResult("cannot print null expression");
  }

  appendExpr(expr);

  if (shouldEmitTrailingNewline(Options_) && !Buffer_.empty() &&
      Buffer_.back() != '\n') {
    appendNewline();
  }

  return makeSuccessResult();
}

ASTPrintResult ASTPrinter::printType(const TypeNode *type) {
  clearBuffer();
  IndentLevel_ = Options_.getInitialIndentLevel();

  if (type == nullptr && !Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
    return makeFailureResult("cannot print null type");
  }

  appendType(type);

  if (shouldEmitTrailingNewline(Options_) && !Buffer_.empty() &&
      Buffer_.back() != '\n') {
    appendNewline();
  }

  return makeSuccessResult();
}

ASTPrintResult ASTPrinter::printAttribute(const Attribute *attribute) {
  clearBuffer();
  IndentLevel_ = Options_.getInitialIndentLevel();

  if (attribute == nullptr && !Options_.hasFlag(ASTPrintFlags::ShowNullNodes)) {
    return makeFailureResult("cannot print null attribute");
  }

  appendAttribute(attribute);

  if (shouldEmitTrailingNewline(Options_) && !Buffer_.empty() &&
      Buffer_.back() != '\n') {
    appendNewline();
  }

  return makeSuccessResult();
}

//===----------------------------------------------------------------------===//
// Static convenience helpers
//===----------------------------------------------------------------------===//

std::string ASTPrinter::toString(const ModuleDecl *module,
                                 const ASTPrintOptions &options) {
  ASTPrinter printer(options);
  return printer.printModule(module).getText().str();
}

std::string ASTPrinter::toString(const Decl *decl,
                                 const ASTPrintOptions &options) {
  ASTPrinter printer(options);
  return printer.printDecl(decl).getText().str();
}

std::string ASTPrinter::toString(const Stmt *stmt,
                                 const ASTPrintOptions &options) {
  ASTPrinter printer(options);
  return printer.printStmt(stmt).getText().str();
}

std::string ASTPrinter::toString(const Expr *expr,
                                 const ASTPrintOptions &options) {
  ASTPrinter printer(options);
  return printer.printExpr(expr).getText().str();
}

std::string ASTPrinter::toString(const TypeNode *type,
                                 const ASTPrintOptions &options) {
  ASTPrinter printer(options);
  return printer.printType(type).getText().str();
}

} // namespace ast
} // namespace veyra