//===--- Decl.cpp - Veyra Declaration AST Nodes ---------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation unit for declaration AST node support in the Veyra compiler
// toolchain. The current v0.1 declaration hierarchy is intentionally defined
// mostly inline in the public header for simplicity and compile-time clarity.
// This file exists as the stable implementation anchor for future out-of-line
// methods, declaration formatting helpers, semantic utilities, and lowering-
// oriented expansion without changing the project layout.
//
//===----------------------------------------------------------------------===//

#include "veyra/AST/Decl.h"

namespace veyra {
namespace ast {

// Intentionally minimal for v0.1.
//
// Most declaration node operations are currently implemented inline in
// Decl.h to keep the first commercial-grade AST layer simple, explicit,
// and easy to audit while the parser/sema surface is still stabilizing.
//
// Future out-of-line logic that naturally belongs here includes:
//
//   - declaration pretty-print helpers
//   - declaration identity / qualified-name formatting
//   - enum variant utilities
//   - function signature formatting
//   - semantic convenience predicates
//   - AST dumping support hooks
//   - VIR lowering preclassification helpers

} // namespace ast
} // namespace veyra