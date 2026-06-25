/*
 * Veyra Virtual Machine
 * ControlFlowVerifier.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/Verifier.h"
#include "veyravm/ModuleImage.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMInstruction.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static void addMessage(
    VerifierResult& result,
    VerifierSeverity severity,
    VerifierCode code,
    const std::string& text,
    std::size_t module_index,
    std::size_t function_index = static_cast<std::size_t>(-1),
    std::size_t block_index = static_cast<std::size_t>(-1),
    std::size_t instruction_index = static_cast<std::size_t>(-1)) {
    VerifierMessage message;
    message.severity = severity;
    message.code = code;
    message.text = text;
    message.module_index = module_index;
    message.function_index = function_index;
    message.block_index = block_index;
    message.instruction_index = instruction_index;
    result.messages.push_back(std::move(message));

    if (severity == VerifierSeverity::Error) {
        ++result.error_count;
    } else if (severity == VerifierSeverity::Warning) {
        ++result.warning_count;
    }
}

static bool instructionHasValidBranchTarget(
    const vvm::VVMInstruction& instruction,
    std::size_t block_count) noexcept {
    return instruction.hasBlockIndex() &&
           instruction.block_index < block_count;
}

static bool isReachableBlockIndex(
    std::size_t block_index,
    std::size_t block_count) noexcept {
    return block_index < block_count;
}

static void markReachable(
    const vvm::VVMFunction& function,
    std::size_t block_index,
    std::vector<bool>& visited) {
    if (!isReachableBlockIndex(block_index, function.blocks().size())) {
        return;
    }

    if (visited[block_index]) {
        return;
    }

    visited[block_index] = true;

    const auto& block = function.blocks()[block_index];
    const auto& instructions = block.instructions();
    if (instructions.empty()) {
        return;
    }

    const auto& tail = instructions.back();

    if (tail.isBranchLike() && tail.hasBlockIndex()) {
        markReachable(function, tail.block_index, visited);
    }

    if (tail.hasFallthroughBlockIndex() &&
        tail.fallthrough_block_index < function.blocks().size()) {
        markReachable(function, tail.fallthrough_block_index, visited);
    }
}

static bool verifySingleBlock(
    const ModuleImage& module_image,
    const vvm::VVMFunction& function,
    std::size_t function_index,
    std::size_t block_index,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    const auto& block = function.blocks()[block_index];
    const auto& instructions = block.instructions();
    bool ok = true;

    if (instructions.empty()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::MissingTerminator,
            "Basic block contains no instructions.",
            module_id,
            function_index,
            block_index);
        return false;
    }

    for (std::size_t i = 0; i < instructions.size(); ++i) {
        const auto& inst = instructions[i];

        if (inst.isTerminator() && i + 1u != instructions.size()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidTerminatorPlacement,
                "Terminator instruction appears before the end of the block.",
                module_id,
                function_index,
                block_index,
                i);
            ok = false;
        }

        if (inst.isBranchLike() &&
            !instructionHasValidBranchTarget(inst, function.blocks().size())) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidBranchTarget,
                "Branch-like instruction has an invalid target block.",
                module_id,
                function_index,
                block_index,
                i);
            ok = false;
        }

        if (inst.hasFallthroughBlockIndex() &&
            inst.fallthrough_block_index >= function.blocks().size()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidControlFlowEdge,
                "Instruction has an invalid fallthrough block index.",
                module_id,
                function_index,
                block_index,
                i);
            ok = false;
        }
    }

    const auto& tail = instructions.back();
    if (!tail.isTerminator()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::MissingTerminator,
            "Basic block does not end with a terminator instruction.",
            module_id,
            function_index,
            block_index,
            instructions.size() - 1u);
        ok = false;
    }

    return ok;
}

static bool verifySingleFunctionCFG(
    const ModuleImage& module_image,
    const vvm::VVMFunction& function,
    std::size_t function_index,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    const auto& blocks = function.blocks();
    bool ok = true;

    if (blocks.empty()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidFunctionTable,
            "Function contains no blocks.",
            module_id,
            function_index);
        return false;
    }

    for (std::size_t block_index = 0; block_index < blocks.size(); ++block_index) {
        if (!verifySingleBlock(module_image, function, function_index, block_index, result)) {
            ok = false;
        }
    }

    std::vector<bool> visited(blocks.size(), false);
    markReachable(function, 0u, visited);

    for (std::size_t block_index = 0; block_index < blocks.size(); ++block_index) {
        if (!visited[block_index]) {
            addMessage(
                result,
                VerifierSeverity::Warning,
                VerifierCode::UnreachableBlock,
                "Basic block is unreachable from function entry.",
                module_id,
                function_index,
                block_index);
        }
    }

    return ok;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by verification pipeline                     */
/* ========================================================================= */

/*
 * This translation unit provides focused control-flow checks for future
 * integration into the main verifier pipeline.
 */

bool vmVerifyFunctionControlFlow(
    const ModuleImage& module_image,
    std::size_t function_index,
    VerifierResult& result) {
    if (!module_image.hasModule()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleImage,
            "Module image does not contain a decoded module.",
            module_image.getModuleId());
        return false;
    }

    const auto& functions = module_image.module().functions();
    if (function_index >= functions.size()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidFunctionIndex,
            "Requested function index is out of range.",
            module_image.getModuleId(),
            function_index);
        return false;
    }

    return verifySingleFunctionCFG(
        module_image,
        functions[function_index],
        function_index,
        result);
}

bool vmVerifyAllFunctionControlFlow(
    const ModuleImage& module_image,
    VerifierResult& result) {
    if (!module_image.hasModule()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleImage,
            "Module image does not contain a decoded module.",
            module_image.getModuleId());
        return false;
    }

    const auto& functions = module_image.module().functions();
    bool ok = true;

    for (std::size_t function_index = 0; function_index < functions.size(); ++function_index) {
        if (!verifySingleFunctionCFG(
                module_image,
                functions[function_index],
                function_index,
                result)) {
            ok = false;
        }
    }

    return ok;
}

} /* namespace vm */
} /* namespace veyra */