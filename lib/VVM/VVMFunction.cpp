#include "veyra/VVM/VVMFunction.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace vvm {

VVMFunction::VVMFunction()
    : name_(),
      kind_(VVMFunctionKind::Invalid),
      flags_(static_cast<std::uint32_t>(VVMFunctionFlag::None)),
      return_type_index_(0),
      max_stack_(0),
      max_locals_(0),
      parameters_(),
      locals_(),
      blocks_() {}

VVMFunction::VVMFunction(std::string function_name)
    : name_(std::move(function_name)),
      kind_(VVMFunctionKind::User),
      flags_(static_cast<std::uint32_t>(VVMFunctionFlag::None)),
      return_type_index_(0),
      max_stack_(0),
      max_locals_(0),
      parameters_(),
      locals_(),
      blocks_() {}

const std::string& VVMFunction::getName() const noexcept {
    return name_;
}

void VVMFunction::setName(const std::string& function_name) {
    name_ = function_name;
}

void VVMFunction::setName(std::string&& function_name) {
    name_ = std::move(function_name);
}

VVMFunctionKind VVMFunction::getKind() const noexcept {
    return kind_;
}

void VVMFunction::setKind(VVMFunctionKind kind) noexcept {
    kind_ = kind;

    if (kind_ == VVMFunctionKind::Extern) {
        addFlag(VVMFunctionFlag::External);
    } else {
        clearFlag(VVMFunctionFlag::External);
    }

    if (kind_ == VVMFunctionKind::Intrinsic) {
        addFlag(VVMFunctionFlag::Intrinsic);
    } else {
        clearFlag(VVMFunctionFlag::Intrinsic);
    }
}

std::uint32_t VVMFunction::getFlagsRaw() const noexcept {
    return flags_;
}

bool VVMFunction::hasFlag(VVMFunctionFlag flag) const noexcept {
    const std::uint32_t mask = static_cast<std::uint32_t>(flag);
    return (flags_ & mask) == mask;
}

void VVMFunction::addFlag(VVMFunctionFlag flag) noexcept {
    flags_ |= static_cast<std::uint32_t>(flag);
}

void VVMFunction::clearFlag(VVMFunctionFlag flag) noexcept {
    flags_ &= ~static_cast<std::uint32_t>(flag);
}

void VVMFunction::setFlags(std::uint32_t flags) noexcept {
    flags_ = flags;
}

std::uint32_t VVMFunction::getReturnTypeIndex() const noexcept {
    return return_type_index_;
}

void VVMFunction::setReturnTypeIndex(std::uint32_t type_index) noexcept {
    return_type_index_ = type_index;
}

std::uint16_t VVMFunction::getMaxStack() const noexcept {
    return max_stack_;
}

void VVMFunction::setMaxStack(std::uint16_t max_stack) noexcept {
    max_stack_ = max_stack;
}

std::uint16_t VVMFunction::getMaxLocals() const noexcept {
    return max_locals_;
}

void VVMFunction::setMaxLocals(std::uint16_t max_locals) noexcept {
    max_locals_ = max_locals;
}

bool VVMFunction::hasBody() const noexcept {
    return !blocks_.empty();
}

bool VVMFunction::isExternal() const noexcept {
    return kind_ == VVMFunctionKind::Extern || hasFlag(VVMFunctionFlag::External);
}

bool VVMFunction::isIntrinsic() const noexcept {
    return kind_ == VVMFunctionKind::Intrinsic || hasFlag(VVMFunctionFlag::Intrinsic);
}

std::vector<VVMFunctionParameter>& VVMFunction::parameters() noexcept {
    return parameters_;
}

const std::vector<VVMFunctionParameter>& VVMFunction::parameters() const noexcept {
    return parameters_;
}

std::vector<VVMLocalSlot>& VVMFunction::locals() noexcept {
    return locals_;
}

const std::vector<VVMLocalSlot>& VVMFunction::locals() const noexcept {
    return locals_;
}

std::vector<VVMBlock>& VVMFunction::blocks() noexcept {
    return blocks_;
}

const std::vector<VVMBlock>& VVMFunction::blocks() const noexcept {
    return blocks_;
}

std::size_t VVMFunction::addParameter(const VVMFunctionParameter& parameter) {
    parameters_.push_back(parameter);
    return parameters_.size() - 1u;
}

std::size_t VVMFunction::addParameter(VVMFunctionParameter&& parameter) {
    parameters_.push_back(std::move(parameter));
    return parameters_.size() - 1u;
}

std::size_t VVMFunction::addLocal(const VVMLocalSlot& local) {
    locals_.push_back(local);
    return locals_.size() - 1u;
}

std::size_t VVMFunction::addLocal(VVMLocalSlot&& local) {
    locals_.push_back(std::move(local));
    return locals_.size() - 1u;
}

std::size_t VVMFunction::addBlock(const VVMBlock& block) {
    blocks_.push_back(block);
    return blocks_.size() - 1u;
}

std::size_t VVMFunction::addBlock(VVMBlock&& block) {
    blocks_.push_back(std::move(block));
    return blocks_.size() - 1u;
}

std::size_t VVMFunction::getParameterCount() const noexcept {
    return parameters_.size();
}

std::size_t VVMFunction::getLocalCount() const noexcept {
    return locals_.size();
}

std::size_t VVMFunction::getBlockCount() const noexcept {
    return blocks_.size();
}

VVMBlock* VVMFunction::findBlockByName(const std::string& name) noexcept {
    const std::size_t index = findBlockIndexByName(name);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &blocks_[index];
}

const VVMBlock* VVMFunction::findBlockByName(const std::string& name) const noexcept {
    const std::size_t index = findBlockIndexByName(name);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &blocks_[index];
}

std::size_t VVMFunction::findBlockIndexByName(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < blocks_.size(); ++i) {
        if (blocks_[i].getName() == name) {
            return i;
        }
    }
    return kInvalidIndex;
}

std::size_t VVMFunction::findLocalIndexByName(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < locals_.size(); ++i) {
        if (locals_[i].name == name) {
            return i;
        }
    }
    return kInvalidIndex;
}

std::size_t VVMFunction::findParameterIndexByName(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < parameters_.size(); ++i) {
        if (parameters_[i].name == name) {
            return i;
        }
    }
    return kInvalidIndex;
}

void VVMFunction::clearBody() noexcept {
    blocks_.clear();
    max_stack_ = 0;
}

void VVMFunction::clear() {
    name_.clear();
    kind_ = VVMFunctionKind::Invalid;
    flags_ = static_cast<std::uint32_t>(VVMFunctionFlag::None);
    return_type_index_ = 0;
    max_stack_ = 0;
    max_locals_ = 0;
    parameters_.clear();
    locals_.clear();
    blocks_.clear();
}

bool VVMFunction::isWellFormed() const noexcept {
    if (kind_ == VVMFunctionKind::Invalid) {
        return false;
    }

    if (name_.empty()) {
        return false;
    }

    if (isExternal() && hasBody()) {
        return false;
    }

    if (isIntrinsic() && hasBody()) {
        return false;
    }

    if (!isExternal() && !isIntrinsic() && !hasBody()) {
        return false;
    }

    if (max_locals_ < parameters_.size() + locals_.size()) {
        return false;
    }

    for (std::size_t i = 0; i < parameters_.size(); ++i) {
        if (parameters_[i].name.empty()) {
            return false;
        }

        for (std::size_t j = i + 1; j < parameters_.size(); ++j) {
            if (parameters_[i].name == parameters_[j].name) {
                return false;
            }
        }
    }

    for (std::size_t i = 0; i < locals_.size(); ++i) {
        if (locals_[i].name.empty()) {
            return false;
        }

        for (std::size_t j = i + 1; j < locals_.size(); ++j) {
            if (locals_[i].name == locals_[j].name) {
                return false;
            }
        }

        for (std::size_t j = 0; j < parameters_.size(); ++j) {
            if (locals_[i].name == parameters_[j].name) {
                return false;
            }
        }
    }

    for (std::size_t i = 0; i < blocks_.size(); ++i) {
        if (blocks_[i].getName().empty()) {
            return false;
        }

        for (std::size_t j = i + 1; j < blocks_.size(); ++j) {
            if (blocks_[i].getName() == blocks_[j].getName()) {
                return false;
            }
        }
    }

    return true;
}

} /* namespace vvm */
} /* namespace veyra */