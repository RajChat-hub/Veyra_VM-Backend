//===--- ASTContext.cpp - Veyra AST Ownership Context ---------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for AST ownership-context support in the Veyra compiler
// toolchain. The current v0.1 AST context is intentionally defined mostly
// inline in the public header for simplicity and compile-time clarity. This
// file exists as the stable implementation anchor for future out-of-line
// methods, context formatting helpers, module registration policies, semantic
// utilities, and lowering-oriented expansion without changing the project
// layout.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/ASTContext.h"

namespace veyra {
namespace ast {

// Intentionally minimal for v0.1.
//
// Most ASTContext operations are currently implemented inline in
// ASTContext.h to keep the first commercial-grade AST ownership layer
// simple, explicit, and easy to audit while the parser/sema/lowering
// pipeline is still stabilizing.
//
// Future out-of-line logic that naturally belongs here includes:
//
//   - module registration policy helpers
//   - duplicate module-name detection helpers
//   - context pretty-print helpers
//   - AST summary / dump support
//   - ownership statistics helpers
//   - semantic convenience predicates
//   - VIR lowering preclassification helpers

} // namespace ast
} // namespace veyra