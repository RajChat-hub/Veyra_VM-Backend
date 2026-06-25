#include "veyra/VVM/VVMEmitter.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace vvm {

VVMEmitter::VVMEmitter() noexcept
    : module_(),
      current_function_index_(VVMModule::kInvalidIndex),
      current_block_index_(VVMBlock::kInvalidIndex),
      module_open_(false),
      function_open_(false),
      block_open_(false) {}

void VVMEmitter::reset() noexcept {
    module_.clear();
    current_function_index_ = VVMModule::kInvalidIndex;
    current_block_index_ = VVMBlock::kInvalidIndex;
    module_open_ = false;
    function_open_ = false;
    block_open_ = false;
}

VVMEmitterResult VVMEmitter::beginModule(const std::string& module_name) {
    if (module_name.empty()) {
        return makeError(VVMEmitterStatus::InvalidArgument, "Module name cannot be empty");
    }

    if (module_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "A module is already open");
    }

    reset();
    module_.setName(module_name);
    module_.setKind(VVMModuleKind::Library);
    module_open_ = true;
    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::beginFunction(
    const std::string& function_name,
    std::uint32_t return_type_index) {
    if (!module_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open module");
    }

    if (function_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "A function is already open");
    }

    if (function_name.empty()) {
        return makeError(VVMEmitterStatus::InvalidArgument, "Function name cannot be empty");
    }

    VVMFunction function(function_name);
    function.setKind(VVMFunctionKind::User);
    function.setReturnTypeIndex(return_type_index);
    function.setMaxStack(0);
    function.setMaxLocals(0);

    current_function_index_ = module_.addFunction(std::move(function));
    current_block_index_ = VVMBlock::kInvalidIndex;
    function_open_ = true;
    block_open_ = false;

    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::beginBlock(const std::string& block_name) {
    if (!module_open_ || !function_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open function");
    }

    if (block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "A block is already open");
    }

    if (block_name.empty()) {
        return makeError(VVMEmitterStatus::InvalidArgument, "Block name cannot be empty");
    }

    VVMFunction* fn = currentFunctionMutable();
    if (fn == nullptr) {
        return makeError(VVMEmitterStatus::InvalidFunction, "Current function is invalid");
    }

    VVMBlock block(block_name);
    current_block_index_ = fn->addBlock(std::move(block));
    block_open_ = true;

    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::emit(const VVMInstruction& instruction) {
    if (!module_open_ || !function_open_ || !block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open block");
    }

    if (!instruction.isValid()) {
        return makeError(VVMEmitterStatus::InvalidInstruction, "Instruction is invalid");
    }

    if (!validateInstructionEncoding(instruction)) {
        return makeError(VVMEmitterStatus::InvalidInstruction, "Instruction encoding is invalid");
    }

    VVMBlock* block = currentBlockMutable();
    if (block == nullptr) {
        return makeError(VVMEmitterStatus::InvalidBlock, "Current block is invalid");
    }

    block->addInstruction(instruction);

    VVMFunction* fn = currentFunctionMutable();
    if (fn != nullptr) {
        const std::size_t locals_total = fn->getParameterCount() + fn->getLocalCount();
        if (locals_total > fn->getMaxLocals()) {
            fn->setMaxLocals(static_cast<std::uint16_t>(locals_total));
        }

        const VVMStackEffect effect = getOpcodeStackEffect(instruction.opcode);
        if (effect.kind == VVMStackEffectKind::Fixed && effect.pushes >= 0) {
            const std::uint16_t candidate =
                static_cast<std::uint16_t>(fn->getMaxStack() + static_cast<std::uint16_t>(effect.pushes));
            if (candidate > fn->getMaxStack()) {
                fn->setMaxStack(candidate);
            }
        }
    }

    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::emit(VVMInstruction&& instruction) {
    return emit(instruction);
}

VVMEmitterResult VVMEmitter::emitOpcode(VVMOpcode opcode) {
    return emit(makeBareInstruction(opcode));
}

VVMEmitterResult VVMEmitter::emitU8(VVMOpcode opcode, std::uint8_t value) {
    return emit(makeU8Instruction(opcode, value));
}

VVMEmitterResult VVMEmitter::emitU16(VVMOpcode opcode, std::uint16_t value) {
    return emit(makeU16Instruction(opcode, value));
}

VVMEmitterResult VVMEmitter::emitU32(VVMOpcode opcode, std::uint32_t value) {
    return emit(makeU32Instruction(opcode, value));
}

VVMEmitterResult VVMEmitter::emitI32(VVMOpcode opcode, std::int32_t value) {
    return emit(makeI32Instruction(opcode, value));
}

VVMEmitterResult VVMEmitter::emitU64(VVMOpcode opcode, std::uint64_t value) {
    return emit(makeU64Instruction(opcode, value));
}

VVMEmitterResult VVMEmitter::emitIndex(VVMOpcode opcode, std::uint16_t index) {
    return emit(makeIndexInstruction(opcode, index));
}

VVMEmitterResult VVMEmitter::emitPairU16(
    VVMOpcode opcode,
    std::uint16_t first,
    std::uint16_t second) {
    return emit(makePairU16Instruction(opcode, first, second));
}

VVMEmitterResult VVMEmitter::emitTripleU16(
    VVMOpcode opcode,
    std::uint16_t first,
    std::uint16_t second,
    std::uint16_t third) {
    return emit(makeTripleU16Instruction(opcode, first, second, third));
}

VVMEmitterResult VVMEmitter::emitLocalAndU8(
    VVMOpcode opcode,
    std::uint16_t local_index,
    std::uint8_t extra) {
    return emit(makeLocalAndU8Instruction(opcode, local_index, extra));
}

VVMEmitterResult VVMEmitter::addParameter(
    const std::string& name,
    std::uint32_t type_index) {
    if (!module_open_ || !function_open_ || block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "Parameters can only be added before blocks");
    }

    if (name.empty()) {
        return makeError(VVMEmitterStatus::InvalidArgument, "Parameter name cannot be empty");
    }

    VVMFunction* fn = currentFunctionMutable();
    if (fn == nullptr) {
        return makeError(VVMEmitterStatus::InvalidFunction, "Current function is invalid");
    }

    if (fn->findParameterIndexByName(name) != VVMFunction::kInvalidIndex) {
        return makeError(VVMEmitterStatus::InvalidFunction, "Duplicate parameter name");
    }

    fn->addParameter(VVMFunctionParameter(name, type_index));
    fn->setMaxLocals(static_cast<std::uint16_t>(fn->getParameterCount() + fn->getLocalCount()));
    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::addLocal(
    const std::string& name,
    std::uint32_t type_index,
    bool mutable_slot) {
    if (!module_open_ || !function_open_ || block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "Locals can only be added before blocks");
    }

    if (name.empty()) {
        return makeError(VVMEmitterStatus::InvalidArgument, "Local name cannot be empty");
    }

    VVMFunction* fn = currentFunctionMutable();
    if (fn == nullptr) {
        return makeError(VVMEmitterStatus::InvalidFunction, "Current function is invalid");
    }

    if (fn->findLocalIndexByName(name) != VVMFunction::kInvalidIndex ||
        fn->findParameterIndexByName(name) != VVMFunction::kInvalidIndex) {
        return makeError(VVMEmitterStatus::InvalidFunction, "Duplicate local name");
    }

    fn->addLocal(VVMLocalSlot(name, type_index, mutable_slot));
    fn->setMaxLocals(static_cast<std::uint16_t>(fn->getParameterCount() + fn->getLocalCount()));
    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::addBlockSuccessor(std::uint16_t block_index) {
    if (!block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open block");
    }

    VVMBlock* block = currentBlockMutable();
    if (block == nullptr) {
        return makeError(VVMEmitterStatus::InvalidBlock, "Current block is invalid");
    }

    block->addSuccessor(block_index);
    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::addBlockPredecessor(std::uint16_t block_index) {
    if (!block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open block");
    }

    VVMBlock* block = currentBlockMutable();
    if (block == nullptr) {
        return makeError(VVMEmitterStatus::InvalidBlock, "Current block is invalid");
    }

    block->addPredecessor(block_index);
    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::endBlock() {
    if (!block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open block");
    }

    VVMBlock* block = currentBlockMutable();
    if (block == nullptr) {
        return makeError(VVMEmitterStatus::InvalidBlock, "Current block is invalid");
    }

    if (!block->isWellFormed()) {
        return makeError(VVMEmitterStatus::InvalidBlock, "Block is not well formed");
    }

    current_block_index_ = VVMBlock::kInvalidIndex;
    block_open_ = false;
    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::endFunction() {
    if (!function_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open function");
    }

    if (block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "Cannot end function while block is open");
    }

    VVMFunction* fn = currentFunctionMutable();
    if (fn == nullptr) {
        return makeError(VVMEmitterStatus::InvalidFunction, "Current function is invalid");
    }

    if (!fn->isWellFormed()) {
        return makeError(VVMEmitterStatus::InvalidFunction, "Function is not well formed");
    }

    current_function_index_ = VVMModule::kInvalidIndex;
    function_open_ = false;
    return VVMEmitterResult{};
}

VVMEmitterResult VVMEmitter::endModule() {
    if (!module_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "No open module");
    }

    if (function_open_ || block_open_) {
        return makeError(VVMEmitterStatus::InvalidState, "Cannot end module while function or block is open");
    }

    if (!module_.isWellFormed()) {
        return makeError(VVMEmitterStatus::InvalidModule, "Module is not well formed");
    }

    module_open_ = false;
    return VVMEmitterResult{};
}

bool VVMEmitter::hasOpenModule() const noexcept {
    return module_open_;
}

bool VVMEmitter::hasOpenFunction() const noexcept {
    return function_open_;
}

bool VVMEmitter::hasOpenBlock() const noexcept {
    return block_open_;
}

VVMModule& VVMEmitter::module() noexcept {
    return module_;
}

const VVMModule& VVMEmitter::module() const noexcept {
    return module_;
}

const VVMFunction* VVMEmitter::currentFunction() const noexcept {
    if (!function_open_ || current_function_index_ == VVMModule::kInvalidIndex) {
        return nullptr;
    }

    const std::vector<VVMFunction>& functions = module_.functions();
    if (current_function_index_ >= functions.size()) {
        return nullptr;
    }

    return &functions[current_function_index_];
}

const VVMBlock* VVMEmitter::currentBlock() const noexcept {
    if (!block_open_) {
        return nullptr;
    }

    const VVMFunction* fn = currentFunction();
    if (fn == nullptr || current_block_index_ == VVMBlock::kInvalidIndex) {
        return nullptr;
    }

    const std::vector<VVMBlock>& blocks = fn->blocks();
    if (current_block_index_ >= blocks.size()) {
        return nullptr;
    }

    return &blocks[current_block_index_];
}

VVMEmitterResult VVMEmitter::makeError(
    VVMEmitterStatus status,
    const std::string& message) noexcept {
    VVMEmitterResult result;
    result.status = status;
    result.message = message;
    return result;
}

VVMFunction* VVMEmitter::currentFunctionMutable() noexcept {
    if (!function_open_ || current_function_index_ == VVMModule::kInvalidIndex) {
        return nullptr;
    }

    std::vector<VVMFunction>& functions = module_.functions();
    if (current_function_index_ >= functions.size()) {
        return nullptr;
    }

    return &functions[current_function_index_];
}

VVMBlock* VVMEmitter::currentBlockMutable() noexcept {
    VVMFunction* fn = currentFunctionMutable();
    if (fn == nullptr || !block_open_ || current_block_index_ == VVMBlock::kInvalidIndex) {
        return nullptr;
    }

    std::vector<VVMBlock>& blocks = fn->blocks();
    if (current_block_index_ >= blocks.size()) {
        return nullptr;
    }

    return &blocks[current_block_index_];
}

} /* namespace vvm */
} /* namespace veyra */