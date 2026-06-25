//===--- DiagnosticsSema.cpp - Veyra Semantic Diagnostic Definitions -------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Semantic diagnostic identifier utilities for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/Sema/DiagnosticsSema.h"

namespace veyra {
namespace sema {

basic::DiagnosticID
toDiagnosticID(SemaDiagnosticID id) noexcept {
  return static_cast<basic::DiagnosticID>(id);
}

const char *
toString(SemaDiagnosticID id) noexcept {
  switch (id) {
  case SemaDiagnosticID::None:
    return "None";

  case SemaDiagnosticID::UnknownName:
    return "UnknownName";
  case SemaDiagnosticID::UnknownTypeName:
    return "UnknownTypeName";
  case SemaDiagnosticID::RedeclarationOfSymbol:
    return "RedeclarationOfSymbol";
  case SemaDiagnosticID::DuplicateParameterName:
    return "DuplicateParameterName";
  case SemaDiagnosticID::DuplicateFieldName:
    return "DuplicateFieldName";
  case SemaDiagnosticID::DuplicateEnumVariant:
    return "DuplicateEnumVariant";
  case SemaDiagnosticID::DuplicateImport:
    return "DuplicateImport";
  case SemaDiagnosticID::DuplicateTopLevelName:
    return "DuplicateTopLevelName";
  case SemaDiagnosticID::SymbolKindMismatch:
    return "SymbolKindMismatch";
  case SemaDiagnosticID::UseOfUndeclaredIdentifier:
    return "UseOfUndeclaredIdentifier";

  case SemaDiagnosticID::TypeMismatch:
    return "TypeMismatch";
  case SemaDiagnosticID::IncompatibleTypes:
    return "IncompatibleTypes";
  case SemaDiagnosticID::IncompleteType:
    return "IncompleteType";
  case SemaDiagnosticID::InvalidType:
    return "InvalidType";
  case SemaDiagnosticID::InvalidBuiltinTypeUse:
    return "InvalidBuiltinTypeUse";
  case SemaDiagnosticID::InvalidVoidTypeUse:
    return "InvalidVoidTypeUse";
  case SemaDiagnosticID::InvalidConditionType:
    return "InvalidConditionType";
  case SemaDiagnosticID::InvalidAssignmentTarget:
    return "InvalidAssignmentTarget";
  case SemaDiagnosticID::InvalidAssignmentType:
    return "InvalidAssignmentType";
  case SemaDiagnosticID::InvalidReturnType:
    return "InvalidReturnType";
  case SemaDiagnosticID::MissingReturnValue:
    return "MissingReturnValue";
  case SemaDiagnosticID::UnexpectedReturnValue:
    return "UnexpectedReturnValue";
  case SemaDiagnosticID::InvalidCast:
    return "InvalidCast";
  case SemaDiagnosticID::InvalidImplicitConversion:
    return "InvalidImplicitConversion";
  case SemaDiagnosticID::InvalidExplicitConversion:
    return "InvalidExplicitConversion";

  case SemaDiagnosticID::InvalidUnaryOperandType:
    return "InvalidUnaryOperandType";
  case SemaDiagnosticID::InvalidBinaryOperandTypes:
    return "InvalidBinaryOperandTypes";
  case SemaDiagnosticID::InvalidComparisonOperands:
    return "InvalidComparisonOperands";
  case SemaDiagnosticID::InvalidLogicalOperands:
    return "InvalidLogicalOperands";
  case SemaDiagnosticID::InvalidArithmeticOperands:
    return "InvalidArithmeticOperands";
  case SemaDiagnosticID::InvalidEqualityOperands:
    return "InvalidEqualityOperands";
  case SemaDiagnosticID::InvalidAddressOfOperand:
    return "InvalidAddressOfOperand";
  case SemaDiagnosticID::InvalidDereferenceOperand:
    return "InvalidDereferenceOperand";
  case SemaDiagnosticID::InvalidIndexBaseType:
    return "InvalidIndexBaseType";
  case SemaDiagnosticID::InvalidIndexType:
    return "InvalidIndexType";
  case SemaDiagnosticID::InvalidMemberAccessBaseType:
    return "InvalidMemberAccessBaseType";
  case SemaDiagnosticID::UnknownMember:
    return "UnknownMember";
  case SemaDiagnosticID::InvalidCallTarget:
    return "InvalidCallTarget";
  case SemaDiagnosticID::InvalidCallArgumentCount:
    return "InvalidCallArgumentCount";
  case SemaDiagnosticID::InvalidCallArgumentType:
    return "InvalidCallArgumentType";
  case SemaDiagnosticID::InvalidStructFieldInitializer:
    return "InvalidStructFieldInitializer";
  case SemaDiagnosticID::DuplicateStructFieldInitializer:
    return "DuplicateStructFieldInitializer";
  case SemaDiagnosticID::MissingStructFieldInitializer:
    return "MissingStructFieldInitializer";
  case SemaDiagnosticID::UnknownStructFieldInitializer:
    return "UnknownStructFieldInitializer";
  case SemaDiagnosticID::InvalidArrayElementType:
    return "InvalidArrayElementType";

  case SemaDiagnosticID::BreakOutsideLoop:
    return "BreakOutsideLoop";
  case SemaDiagnosticID::ContinueOutsideLoop:
    return "ContinueOutsideLoop";
  case SemaDiagnosticID::ReturnOutsideFunction:
    return "ReturnOutsideFunction";
  case SemaDiagnosticID::NonVoidFunctionMissingReturn:
    return "NonVoidFunctionMissingReturn";
  case SemaDiagnosticID::UnreachableStatement:
    return "UnreachableStatement";

  case SemaDiagnosticID::ConstInitializerNotConstant:
    return "ConstInitializerNotConstant";
  case SemaDiagnosticID::LetBindingRequiresInitializer:
    return "LetBindingRequiresInitializer";
  case SemaDiagnosticID::VarBindingRequiresTypeOrInitializer:
    return "VarBindingRequiresTypeOrInitializer";
  case SemaDiagnosticID::ExternFunctionCannotHaveBody:
    return "ExternFunctionCannotHaveBody";
  case SemaDiagnosticID::NonExternFunctionRequiresBody:
    return "NonExternFunctionRequiresBody";
  case SemaDiagnosticID::InvalidExternDeclaration:
    return "InvalidExternDeclaration";
  case SemaDiagnosticID::InvalidMainSignature:
    return "InvalidMainSignature";

  case SemaDiagnosticID::UnknownStructType:
    return "UnknownStructType";
  case SemaDiagnosticID::UnknownEnumType:
    return "UnknownEnumType";
  case SemaDiagnosticID::InvalidStructInitializerTarget:
    return "InvalidStructInitializerTarget";
  case SemaDiagnosticID::InvalidEnumUsage:
    return "InvalidEnumUsage";
  case SemaDiagnosticID::InvalidFunctionType:
    return "InvalidFunctionType";
  case SemaDiagnosticID::InvalidPointerOperation:
    return "InvalidPointerOperation";
  case SemaDiagnosticID::InvalidArrayType:
    return "InvalidArrayType";
  case SemaDiagnosticID::InvalidFunctionReturnType:
    return "InvalidFunctionReturnType";
  case SemaDiagnosticID::InvalidParameterType:
    return "InvalidParameterType";

  case SemaDiagnosticID::ConstraintUnsatisfied:
    return "ConstraintUnsatisfied";
  case SemaDiagnosticID::ConstraintTypeEqualityFailed:
    return "ConstraintTypeEqualityFailed";
  case SemaDiagnosticID::ConstraintCompatibilityFailed:
    return "ConstraintCompatibilityFailed";
  case SemaDiagnosticID::ConstraintAssignabilityFailed:
    return "ConstraintAssignabilityFailed";
  case SemaDiagnosticID::ConstraintCastabilityFailed:
    return "ConstraintCastabilityFailed";
  case SemaDiagnosticID::ConstraintCallabilityFailed:
    return "ConstraintCallabilityFailed";
  case SemaDiagnosticID::ConstraintConditionFailed:
    return "ConstraintConditionFailed";
  case SemaDiagnosticID::ConstraintReturnFailed:
    return "ConstraintReturnFailed";
  case SemaDiagnosticID::ConstraintMemberAccessFailed:
    return "ConstraintMemberAccessFailed";
  case SemaDiagnosticID::ConstraintIndexingFailed:
    return "ConstraintIndexingFailed";
  }

  return "UnknownSemaDiagnosticID";
}

basic::DiagnosticSeverity
getDefaultSeverity(SemaDiagnosticID id) noexcept {
  switch (id) {
  case SemaDiagnosticID::None:
    return basic::DiagnosticSeverity::Note;

  case SemaDiagnosticID::UnreachableStatement:
    return basic::DiagnosticSeverity::Warning;

  case SemaDiagnosticID::DuplicateImport:
  case SemaDiagnosticID::InvalidMainSignature:
    return basic::DiagnosticSeverity::Warning;

  default:
    return basic::DiagnosticSeverity::Error;
  }
}

bool isNameLookupDiagnostic(SemaDiagnosticID id) noexcept {
  switch (id) {
  case SemaDiagnosticID::UnknownName:
  case SemaDiagnosticID::UnknownTypeName:
  case SemaDiagnosticID::RedeclarationOfSymbol:
  case SemaDiagnosticID::DuplicateParameterName:
  case SemaDiagnosticID::DuplicateFieldName:
  case SemaDiagnosticID::DuplicateEnumVariant:
  case SemaDiagnosticID::DuplicateImport:
  case SemaDiagnosticID::DuplicateTopLevelName:
  case SemaDiagnosticID::SymbolKindMismatch:
  case SemaDiagnosticID::UseOfUndeclaredIdentifier:
  case SemaDiagnosticID::UnknownMember:
  case SemaDiagnosticID::UnknownStructType:
  case SemaDiagnosticID::UnknownEnumType:
    return true;

  default:
    return false;
  }
}

bool isTypeDiagnostic(SemaDiagnosticID id) noexcept {
  switch (id) {
  case SemaDiagnosticID::TypeMismatch:
  case SemaDiagnosticID::IncompatibleTypes:
  case SemaDiagnosticID::IncompleteType:
  case SemaDiagnosticID::InvalidType:
  case SemaDiagnosticID::InvalidBuiltinTypeUse:
  case SemaDiagnosticID::InvalidVoidTypeUse:
  case SemaDiagnosticID::InvalidConditionType:
  case SemaDiagnosticID::InvalidAssignmentTarget:
  case SemaDiagnosticID::InvalidAssignmentType:
  case SemaDiagnosticID::InvalidReturnType:
  case SemaDiagnosticID::MissingReturnValue:
  case SemaDiagnosticID::UnexpectedReturnValue:
  case SemaDiagnosticID::InvalidCast:
  case SemaDiagnosticID::InvalidImplicitConversion:
  case SemaDiagnosticID::InvalidExplicitConversion:
  case SemaDiagnosticID::InvalidStructInitializerTarget:
  case SemaDiagnosticID::InvalidEnumUsage:
  case SemaDiagnosticID::InvalidFunctionType:
  case SemaDiagnosticID::InvalidPointerOperation:
  case SemaDiagnosticID::InvalidArrayType:
  case SemaDiagnosticID::InvalidFunctionReturnType:
  case SemaDiagnosticID::InvalidParameterType:
    return true;

  default:
    return false;
  }
}

bool isOperatorDiagnostic(SemaDiagnosticID id) noexcept {
  switch (id) {
  case SemaDiagnosticID::InvalidUnaryOperandType:
  case SemaDiagnosticID::InvalidBinaryOperandTypes:
  case SemaDiagnosticID::InvalidComparisonOperands:
  case SemaDiagnosticID::InvalidLogicalOperands:
  case SemaDiagnosticID::InvalidArithmeticOperands:
  case SemaDiagnosticID::InvalidEqualityOperands:
  case SemaDiagnosticID::InvalidAddressOfOperand:
  case SemaDiagnosticID::InvalidDereferenceOperand:
  case SemaDiagnosticID::InvalidIndexBaseType:
  case SemaDiagnosticID::InvalidIndexType:
  case SemaDiagnosticID::InvalidMemberAccessBaseType:
  case SemaDiagnosticID::InvalidCallTarget:
  case SemaDiagnosticID::InvalidCallArgumentCount:
  case SemaDiagnosticID::InvalidCallArgumentType:
  case SemaDiagnosticID::InvalidStructFieldInitializer:
  case SemaDiagnosticID::DuplicateStructFieldInitializer:
  case SemaDiagnosticID::MissingStructFieldInitializer:
  case SemaDiagnosticID::UnknownStructFieldInitializer:
  case SemaDiagnosticID::InvalidArrayElementType:
    return true;

  default:
    return false;
  }
}

bool isControlFlowDiagnostic(SemaDiagnosticID id) noexcept {
  switch (id) {
  case SemaDiagnosticID::BreakOutsideLoop:
  case SemaDiagnosticID::ContinueOutsideLoop:
  case SemaDiagnosticID::ReturnOutsideFunction:
  case SemaDiagnosticID::NonVoidFunctionMissingReturn:
  case SemaDiagnosticID::UnreachableStatement:
  case SemaDiagnosticID::ExternFunctionCannotHaveBody:
  case SemaDiagnosticID::NonExternFunctionRequiresBody:
  case SemaDiagnosticID::InvalidExternDeclaration:
    return true;

  default:
    return false;
  }
}

bool isConstraintDiagnostic(SemaDiagnosticID id) noexcept {
  switch (id) {
  case SemaDiagnosticID::ConstraintUnsatisfied:
  case SemaDiagnosticID::ConstraintTypeEqualityFailed:
  case SemaDiagnosticID::ConstraintCompatibilityFailed:
  case SemaDiagnosticID::ConstraintAssignabilityFailed:
  case SemaDiagnosticID::ConstraintCastabilityFailed:
  case SemaDiagnosticID::ConstraintCallabilityFailed:
  case SemaDiagnosticID::ConstraintConditionFailed:
  case SemaDiagnosticID::ConstraintReturnFailed:
  case SemaDiagnosticID::ConstraintMemberAccessFailed:
  case SemaDiagnosticID::ConstraintIndexingFailed:
    return true;

  default:
    return false;
  }
}

} // namespace sema
} // namespace veyra