//===--- Stmt.cpp - Veyra Statement AST Nodes -----------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for statement AST node support in the Veyra compiler
// toolchain. The current v0.1 statement hierarchy is intentionally defined
// mostly inline in the public header for simplicity and compile-time clarity.
// This file exists as the stable implementation anchor for future out-of-line
// methods, statement formatting helpers, control-flow utilities, semantic
// convenience predicates, and lowering-oriented expansion without changing the
// project layout.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/Stmt.h"

namespace veyra {
namespace ast {

// Intentionally minimal for v0.1.
//
// Most statement node operations are currently implemented inline in
// Stmt.h to keep the first commercial-grade AST layer simple, explicit,
// and easy to audit while the parser/sema/control-flow surface is still
// stabilizing.
//
// Future out-of-line logic that naturally belongs here includes:
//
//   - statement pretty-print helpers
//   - block formatting and dumping utilities
//   - control-flow shape queries
//   - loop/jump semantic convenience predicates
//   - return/termination inspection helpers
//   - AST dumping support hooks
//   - VIR lowering preclassification helpers

} // namespace ast
} // namespace veyra