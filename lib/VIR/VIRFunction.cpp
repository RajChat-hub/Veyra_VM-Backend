//===--- VIRFunction.cpp - Veyra Intermediate Representation Function ------===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Implementation of VIR function helpers for the Veyra compiler toolchain.
//
//===----------------------------------------------------------------------===//

#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRBasicBlock.h"

namespace veyra {
namespace vir {

VIRBasicBlock *VIRFunction::findBlock(basic::StringRef name) noexcept {
  for (auto &block : Blocks_) {
    if (block && block->getName() == name) {
      return block.get();
    }
  }
  return nullptr;
}

const VIRBasicBlock *
VIRFunction::findBlock(basic::StringRef name) const noexcept {
  for (const auto &block : Blocks_) {
    if (block && block->getName() == name) {
      return block.get();
    }
  }
  return nullptr;
}

} // namespace vir
} // namespace veyra