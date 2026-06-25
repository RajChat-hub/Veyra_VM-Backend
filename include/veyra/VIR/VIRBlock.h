  
//===--- VIRBasicBlock.h - Veyra Intermediate Representation Basic Block ---===//
//
// This header file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Public VIR basic-block declarations for the Veyra compiler toolchain. This
// subsystem defines the stable VIR basic-block container used after semantic
// analysis and before target lowering. It owns an ordered sequence of VIR
// instructions, models block-local control-flow structure, and provides a
// deterministic, typed, LLVM-friendly unit of function body organization.
//
//===----------------------------------------------------------------------===//

#ifndef VEYRA_VIR_VIRBASICBLOCK_H
#define VEYRA_VIR_VIRBASICBLOCK_H

#include "veyra/Basic/StringRef.h"
#include "veyra/VIR/VIRInst.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace veyra {
namespace vir {

//===----------------------------------------------------------------------===//
// VIR basic block
//===----------------------------------------------------------------------===//

class VIRBasicBlock final {
public:
using Instruction = VIRInst;
using InstructionPtr = std::unique_ptr<Instruction>;
using InstructionList = std::vector<InstructionPtr>;
using size_type = InstructionList::size_type;

VIRBasicBlock() noexcept = default;

explicit VIRBasicBlock(basic::StringRef name)
: Name_(name.str()) {}

explicit VIRBasicBlock(std::string name) noexcept
: Name_(std::move(name)) {}

VIRBasicBlock(const VIRBasicBlock &) = delete;
VIRBasicBlock &operator=(const VIRBasicBlock &) = delete;

VIRBasicBlock(VIRBasicBlock &&) noexcept = default;
VIRBasicBlock &operator=(VIRBasicBlock &&) noexcept = default;

~VIRBasicBlock() = default;

//===--------------------------------------------------------------------===//
// Identity
//===--------------------------------------------------------------------===//

[[nodiscard]] basic::StringRef getName() const noexcept {
return basic::StringRef(Name_);
}

[[nodiscard]] const std::string &getNameString() const noexcept {
return Name_;
}

void setName(basic::StringRef name) {
Name_ = name.str();
}

void setName(const std::string &name) {
Name_ = name;
}

void setName(std::string &&name) noexcept {
Name_ = std::move(name);
}

[[nodiscard]] bool hasName() const noexcept {
return !Name_.empty();
}

//===--------------------------------------------------------------------===//
// Instructions
//===--------------------------------------------------------------------===//

[[nodiscard]] const InstructionList &getInstructions() const noexcept {
return Instructions_;
}

[[nodiscard]] InstructionList &getInstructions() noexcept {
return Instructions_;
}

void addInstruction(InstructionPtr instruction) {
if (instruction) {
Instructions_.push_back(std::move(instruction));
}
}

[[nodiscard]] size_type getInstructionCount() const noexcept {
return Instructions_.size();
}

[[nodiscard]] bool hasInstructions() const noexcept {
return !Instructions_.empty();
}

[[nodiscard]] bool empty() const noexcept {
return Instructions_.empty();
}

[[nodiscard]] Instruction *getInstruction(size_type index) noexcept {
if (index >= Instructions_.size()) {
return nullptr;
}
return Instructions_[index].get();
}

[[nodiscard]] const Instruction *getInstruction(size_type index) const noexcept {
if (index >= Instructions_.size()) {
return nullptr;
}
return Instructions_[index].get();
}

[[nodiscard]] Instruction *getFirstInstruction() noexcept {
if (Instructions_.empty()) {
return nullptr;
}
return Instructions_.front().get();
}

[[nodiscard]] const Instruction *getFirstInstruction() const noexcept {
if (Instructions_.empty()) {
return nullptr;
}
return Instructions_.front().get();
}

[[nodiscard]] Instruction *getLastInstruction() noexcept {
if (Instructions_.empty()) {
return nullptr;
}
return Instructions_.back().get();
}

[[nodiscard]] const Instruction *getLastInstruction() const noexcept {
if (Instructions_.empty()) {
return nullptr;
}
return Instructions_.back().get();
}

[[nodiscard]] InstructionPtr removeLastInstruction() noexcept {
if (Instructions_.empty()) {
return nullptr;
}

InstructionPtr result = std::move(Instructions_.back());
Instructions_.pop_back();
return result;
}

void clearInstructions() noexcept {
Instructions_.clear();
HasTerminator_ = false;
}

//===--------------------------------------------------------------------===//
// Structural properties
//===--------------------------------------------------------------------===//

[[nodiscard]] bool isValid() const noexcept {
return hasName();
}

[[nodiscard]] bool hasTerminator() const noexcept {
return HasTerminator_;
}

void setHasTerminator(bool value) noexcept {
HasTerminator_ = value;
}

[[nodiscard]] std::string getDisplayName() const {
if (!Name_.empty()) {
return Name_;
}
return "<anonymous-vir-block>";
}

private:
std::string Name_;
InstructionList Instructions_;
bool HasTerminator_ = false;
};

} // namespace vir
} // namespace veyra

#endif // VEYRA_VIR_VIRBASICBLOCK_H