//===--- DiagnosticsSema.h - Veyra Semantic Diagnostic Definitions ---------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public semantic-diagnostic declarations for the Veyra compiler toolchain.
// This subsystem defines stable semantic-analysis diagnostic identifiers and
// helper classification routines used by name lookup, symbol binding, type
// checking, constraint solving, control-flow validation, and later semantic
// passes.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_SEMA_DIAGNOSTICSSEMA_H
#define VEYRA_SEMA_DIAGNOSTICSSEMA_H

#include "veyra/Basic/Diagnostics.h"

#include <cstdint>

namespace veyra {
namespace sema {

enum class SemaDiagnosticID : std::uint32_t {
  None = 0,

  //===--------------------------------------------------------------------===//
  // Name / symbol diagnostics
  //===--------------------------------------------------------------------===//

  UnknownName,
  UnknownTypeName,
  RedeclarationOfSymbol,
  DuplicateParameterName,
  DuplicateFieldName,
  DuplicateEnumVariant,
  DuplicateImport,
  DuplicateTopLevelName,
  SymbolKindMismatch,
  UseOfUndeclaredIdentifier,

  //===--------------------------------------------------------------------===//
  // Type diagnostics
  //===--------------------------------------------------------------------===//

  TypeMismatch,
  IncompatibleTypes,
  IncompleteType,
  InvalidType,
  InvalidBuiltinTypeUse,
  InvalidVoidTypeUse,
  InvalidConditionType,
  InvalidAssignmentTarget,
  InvalidAssignmentType,
  InvalidReturnType,
  MissingReturnValue,
  UnexpectedReturnValue,
  InvalidCast,
  InvalidImplicitConversion,
  InvalidExplicitConversion,

  //===--------------------------------------------------------------------===//
  // Expression / operator diagnostics
  //===--------------------------------------------------------------------===//

  InvalidUnaryOperandType,
  InvalidBinaryOperandTypes,
  InvalidComparisonOperands,
  InvalidLogicalOperands,
  InvalidArithmeticOperands,
  InvalidEqualityOperands,
  InvalidAddressOfOperand,
  InvalidDereferenceOperand,
  InvalidIndexBaseType,
  InvalidIndexType,
  InvalidMemberAccessBaseType,
  UnknownMember,
  InvalidCallTarget,
  InvalidCallArgumentCount,
  InvalidCallArgumentType,
  InvalidStructFieldInitializer,
  DuplicateStructFieldInitializer,
  MissingStructFieldInitializer,
  UnknownStructFieldInitializer,
  InvalidArrayElementType,

  //===--------------------------------------------------------------------===//
  // Control-flow diagnostics
  //===--------------------------------------------------------------------===//

  BreakOutsideLoop,
  ContinueOutsideLoop,
  ReturnOutsideFunction,
  NonVoidFunctionMissingReturn,
  UnreachableStatement,

  //===--------------------------------------------------------------------===//
  // Declaration / semantic rule diagnostics
  //===--------------------------------------------------------------------===//

  ConstInitializerNotConstant,
  LetBindingRequiresInitializer,
  VarBindingRequiresTypeOrInitializer,
  ExternFunctionCannotHaveBody,
  NonExternFunctionRequiresBody,
  InvalidExternDeclaration,
  InvalidMainSignature,

  //===--------------------------------------------------------------------===//
  // Structural type diagnostics
  //===--------------------------------------------------------------------===//

  UnknownStructType,
  UnknownEnumType,
  InvalidStructInitializerTarget,
  InvalidEnumUsage,
  InvalidFunctionType,
  InvalidPointerOperation,
  InvalidArrayType,
  InvalidFunctionReturnType,
  InvalidParameterType,

  //===--------------------------------------------------------------------===//
  // Constraint-system diagnostics
  //===--------------------------------------------------------------------===//

  ConstraintUnsatisfied,
  ConstraintTypeEqualityFailed,
  ConstraintCompatibilityFailed,
  ConstraintAssignabilityFailed,
  ConstraintCastabilityFailed,
  ConstraintCallabilityFailed,
  ConstraintConditionFailed,
  ConstraintReturnFailed,
  ConstraintMemberAccessFailed,
  ConstraintIndexingFailed
};

[[nodiscard]] basic::DiagnosticID
toDiagnosticID(SemaDiagnosticID id) noexcept;

[[nodiscard]] const char *
toString(SemaDiagnosticID id) noexcept;

[[nodiscard]] basic::DiagnosticSeverity
getDefaultSeverity(SemaDiagnosticID id) noexcept;

//===----------------------------------------------------------------------===//
// Classification helpers
//===----------------------------------------------------------------------===//

[[nodiscard]] bool isNameLookupDiagnostic(SemaDiagnosticID id) noexcept;
[[nodiscard]] bool isTypeDiagnostic(SemaDiagnosticID id) noexcept;
[[nodiscard]] bool isOperatorDiagnostic(SemaDiagnosticID id) noexcept;
[[nodiscard]] bool isControlFlowDiagnostic(SemaDiagnosticID id) noexcept;
[[nodiscard]] bool isConstraintDiagnostic(SemaDiagnosticID id) noexcept;

} // namespace sema
} // namespace veyra

#endif // VEYRA_SEMA_DIAGNOSTICSSEMA_H