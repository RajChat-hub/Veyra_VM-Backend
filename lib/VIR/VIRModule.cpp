//===--- VIRModule.cpp - Veyra Intermediate Representation Module ----------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of the stable top-level VIR container used after semantic
// analysis and before target lowering.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRModule.h"

#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRGlobal.h"
#include "veyra/VIR/VIRType.h"

namespace veyra {
namespace vir {

//===----------------------------------------------------------------------===//
// VIR linkage / visibility
//===----------------------------------------------------------------------===//

const char *toString(VIRLinkageKind kind) noexcept {
  switch (kind) {
  case VIRLinkageKind::Invalid:
    return "Invalid";
  case VIRLinkageKind::Internal:
    return "Internal";
  case VIRLinkageKind::External:
    return "External";
  case VIRLinkageKind::Exported:
    return "Exported";
  }
  return "Invalid";
}

//===----------------------------------------------------------------------===//
// VIRModule lookups
//===----------------------------------------------------------------------===//

VIRFunction *VIRModule::findFunction(basic::StringRef name) noexcept {
  for (const auto &function : Functions_) {
    if (function && function->getName() == name) {
      return function.get();
    }
  }
  return nullptr;
}

const VIRFunction *VIRModule::findFunction(basic::StringRef name) const noexcept {
  for (const auto &function : Functions_) {
    if (function && function->getName() == name) {
      return function.get();
    }
  }
  return nullptr;
}

VIRGlobal *VIRModule::findGlobal(basic::StringRef name) noexcept {
  for (const auto &global : Globals_) {
    if (global && global->getName() == name) {
      return global.get();
    }
  }
  return nullptr;
}

const VIRGlobal *VIRModule::findGlobal(basic::StringRef name) const noexcept {
  for (const auto &global : Globals_) {
    if (global && global->getName() == name) {
      return global.get();
    }
  }
  return nullptr;
}

VIRStructType *VIRModule::findStructType(basic::StringRef name) noexcept {
  for (const auto &structType : StructTypes_) {
    if (structType && structType->getName() == name) {
      return structType.get();
    }
  }
  return nullptr;
}

const VIRStructType *VIRModule::findStructType(basic::StringRef name) const noexcept {
  for (const auto &structType : StructTypes_) {
    if (structType && structType->getName() == name) {
      return structType.get();
    }
  }
  return nullptr;
}

} // namespace vir
} // namespace veyra