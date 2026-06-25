#ifndef VEYRA_VVM_VVMEMITTER_H
#define VEYRA_VVM_VVMEMITTER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMEmitterStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    InvalidInstruction,
    InvalidBlock,
    InvalidFunction,
    InvalidModule
};

struct VVMEmitterResult {
    VVMEmitterStatus status;
    std::string message;

    VVMEmitterResult() noexcept
        : status(VVMEmitterStatus::Ok),
          message() {}

    bool ok() const noexcept {
        return status == VVMEmitterStatus::Ok;
    }
};

class VVMEmitter {
public:
    VVMEmitter() noexcept;

    void reset() noexcept;

    VVMEmitterResult beginModule(const std::string& module_name);
    VVMEmitterResult beginFunction(
        const std::string& function_name,
        std::uint32_t return_type_index = 0);
    VVMEmitterResult beginBlock(const std::string& block_name);

    VVMEmitterResult emit(const VVMInstruction& instruction);
    VVMEmitterResult emit(VVMInstruction&& instruction);

    VVMEmitterResult emitOpcode(VVMOpcode opcode);
    VVMEmitterResult emitU8(VVMOpcode opcode, std::uint8_t value);
    VVMEmitterResult emitU16(VVMOpcode opcode, std::uint16_t value);
    VVMEmitterResult emitU32(VVMOpcode opcode, std::uint32_t value);
    VVMEmitterResult emitI32(VVMOpcode opcode, std::int32_t value);
    VVMEmitterResult emitU64(VVMOpcode opcode, std::uint64_t value);
    VVMEmitterResult emitIndex(VVMOpcode opcode, std::uint16_t index);
    VVMEmitterResult emitPairU16(
        VVMOpcode opcode,
        std::uint16_t first,
        std::uint16_t second);
    VVMEmitterResult emitTripleU16(
        VVMOpcode opcode,
        std::uint16_t first,
        std::uint16_t second,
        std::uint16_t third);
    VVMEmitterResult emitLocalAndU8(
        VVMOpcode opcode,
        std::uint16_t local_index,
        std::uint8_t extra);

    VVMEmitterResult addParameter(
        const std::string& name,
        std::uint32_t type_index);
    VVMEmitterResult addLocal(
        const std::string& name,
        std::uint32_t type_index,
        bool mutable_slot);

    VVMEmitterResult addBlockSuccessor(std::uint16_t block_index);
    VVMEmitterResult addBlockPredecessor(std::uint16_t block_index);

    VVMEmitterResult endBlock();
    VVMEmitterResult endFunction();
    VVMEmitterResult endModule();

    bool hasOpenModule() const noexcept;
    bool hasOpenFunction() const noexcept;
    bool hasOpenBlock() const noexcept;

    VVMModule& module() noexcept;
    const VVMModule& module() const noexcept;

    const VVMFunction* currentFunction() const noexcept;
    const VVMBlock* currentBlock() const noexcept;

private:
    VVMModule module_;
    std::size_t current_function_index_;
    std::size_t current_block_index_;
    bool module_open_;
    bool function_open_;
    bool block_open_;

    static VVMEmitterResult makeError(
        VVMEmitterStatus status,
        const std::string& message) noexcept;

    VVMFunction* currentFunctionMutable() noexcept;
    VVMBlock* currentBlockMutable() noexcept;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMEMITTER_H */