#include "veyra/VVM/VVMBlock.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace vvm {

VVMBlock::VVMBlock()
    : name_(),
      flags_(static_cast<std::uint32_t>(VVMBlockFlag::None)),
      instructions_(),
      successors_(),
      predecessors_() {}

VVMBlock::VVMBlock(std::string block_name)
    : name_(std::move(block_name)),
      flags_(static_cast<std::uint32_t>(VVMBlockFlag::None)),
      instructions_(),
      successors_(),
      predecessors_() {}

const std::string& VVMBlock::getName() const noexcept {
    return name_;
}

void VVMBlock::setName(const std::string& name) {
    name_ = name;
}

void VVMBlock::setName(std::string&& name) {
    name_ = std::move(name);
}

std::uint32_t VVMBlock::getFlagsRaw() const noexcept {
    return flags_;
}

bool VVMBlock::hasFlag(VVMBlockFlag flag) const noexcept {
    const std::uint32_t mask = static_cast<std::uint32_t>(flag);
    return (flags_ & mask) == mask;
}

void VVMBlock::addFlag(VVMBlockFlag flag) noexcept {
    flags_ |= static_cast<std::uint32_t>(flag);
}

void VVMBlock::clearFlag(VVMBlockFlag flag) noexcept {
    flags_ &= ~static_cast<std::uint32_t>(flag);
}

void VVMBlock::setFlags(std::uint32_t flags) noexcept {
    flags_ = flags;
}

std::vector<VVMInstruction>& VVMBlock::instructions() noexcept {
    return instructions_;
}

const std::vector<VVMInstruction>& VVMBlock::instructions() const noexcept {
    return instructions_;
}

std::vector<std::uint16_t>& VVMBlock::successors() noexcept {
    return successors_;
}

const std::vector<std::uint16_t>& VVMBlock::successors() const noexcept {
    return successors_;
}

std::vector<std::uint16_t>& VVMBlock::predecessors() noexcept {
    return predecessors_;
}

const std::vector<std::uint16_t>& VVMBlock::predecessors() const noexcept {
    return predecessors_;
}

std::size_t VVMBlock::addInstruction(const VVMInstruction& inst) {
    instructions_.push_back(inst);
    return instructions_.size() - 1u;
}

std::size_t VVMBlock::addInstruction(VVMInstruction&& inst) {
    instructions_.push_back(std::move(inst));
    return instructions_.size() - 1u;
}

std::size_t VVMBlock::addSuccessor(std::uint16_t block_index) {
    successors_.push_back(block_index);
    return successors_.size() - 1u;
}

std::size_t VVMBlock::addPredecessor(std::uint16_t block_index) {
    predecessors_.push_back(block_index);
    return predecessors_.size() - 1u;
}

std::size_t VVMBlock::getInstructionCount() const noexcept {
    return instructions_.size();
}

const VVMInstruction* VVMBlock::getTerminator() const noexcept {
    if (instructions_.empty()) {
        return nullptr;
    }

    const VVMInstruction& inst = instructions_.back();
    if (isTerminatorOpcode(inst.opcode)) {
        return &inst;
    }

    return nullptr;
}

VVMInstruction* VVMBlock::getTerminator() noexcept {
    if (instructions_.empty()) {
        return nullptr;
    }

    VVMInstruction& inst = instructions_.back();
    if (isTerminatorOpcode(inst.opcode)) {
        return &inst;
    }

    return nullptr;
}

bool VVMBlock::hasTerminator() const noexcept {
    return getTerminator() != nullptr;
}

void VVMBlock::clearInstructions() noexcept {
    instructions_.clear();
}

void VVMBlock::clearEdges() noexcept {
    successors_.clear();
    predecessors_.clear();
}

void VVMBlock::clear() {
    name_.clear();
    flags_ = static_cast<std::uint32_t>(VVMBlockFlag::None);
    instructions_.clear();
    successors_.clear();
    predecessors_.clear();
}

bool VVMBlock::isWellFormed() const noexcept {
    if (name_.empty()) {
        return false;
    }

    if (instructions_.empty()) {
        return false;
    }

    if (!hasTerminator()) {
        return false;
    }

    /* Basic CFG sanity: no self-duplicate edges */
    for (std::size_t i = 0; i < successors_.size(); ++i) {
        for (std::size_t j = i + 1; j < successors_.size(); ++j) {
            if (successors_[i] == successors_[j]) {
                return false;
            }
        }
    }

    for (std::size_t i = 0; i < predecessors_.size(); ++i) {
        for (std::size_t j = i + 1; j < predecessors_.size(); ++j) {
            if (predecessors_[i] == predecessors_[j]) {
                return false;
            }
        }
    }

    return true;
}

} /* namespace vvm */
} /* namespace veyra */