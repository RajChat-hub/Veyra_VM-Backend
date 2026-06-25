/*
 * Veyra Virtual Machine
 * TypeVerifier.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/Verifier.h"
#include "veyravm/ModuleImage.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMType.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMInstruction.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static bool isPowerOfTwo(std::uint64_t value) noexcept {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static bool isValidTypeKind(vvm::VVMTypeKind kind) noexcept {
    return kind != vvm::VVMTypeKind::Invalid;
}

static bool typeRequiresElementIndex(vvm::VVMTypeKind kind) noexcept {
    switch (kind) {
        case vvm::VVMTypeKind::Pointer:
        case vvm::VVMTypeKind::Array:
        case vvm::VVMTypeKind::Slice:
            return true;
        default:
            return false;
    }
}

static bool typeRequiresSignature(vvm::VVMTypeKind kind) noexcept {
    return kind == vvm::VVMTypeKind::Function;
}

static bool verifySingleType(
    const ModuleImage& module_image,
    const vvm::VVMType& type,
    std::size_t type_index,
    VerifierResult& result) {
    const auto& types = module_image.module().types();
    const std::size_t module_index = module_image.getModuleId();
    bool ok = true;

    if (!isValidTypeKind(type.kind)) {
        Verifier::verify(
            module_image,
            VerifierOptions()); /* no-op anchor to keep translation unit aligned */
        ok = false;
    }

    if (!isValidTypeKind(type.kind)) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidTypeLayout;
        msg.text = "Type has invalid kind.";
        msg.module_index = module_index;
        msg.function_index = type_index;
        result.messages.push_back(std::move(msg));
        ++result.error_count;
    }

    if (type.alignment == 0u) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidTypeLayout;
        msg.text = "Type alignment is zero.";
        msg.module_index = module_index;
        msg.function_index = type_index;
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        ok = false;
    } else if (!isPowerOfTwo(type.alignment)) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Warning;
        msg.code = VerifierCode::InvalidTypeLayout;
        msg.text = "Type alignment is not a power of two.";
        msg.module_index = module_index;
        msg.function_index = type_index;
        result.messages.push_back(std::move(msg));
        ++result.warning_count;
    }

    if (type.kind != vvm::VVMTypeKind::Void && type.size == 0u) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Warning;
        msg.code = VerifierCode::InvalidTypeLayout;
        msg.text = "Non-void type has zero size.";
        msg.module_index = module_index;
        msg.function_index = type_index;
        result.messages.push_back(std::move(msg));
        ++result.warning_count;
    }

    if (typeRequiresElementIndex(type.kind)) {
        if (type.element_type_index >= types.size()) {
            VerifierMessage msg;
            msg.severity = VerifierSeverity::Error;
            msg.code = VerifierCode::InvalidTypeIndex;
            msg.text = "Aggregate/reference type uses an out-of-range element type index.";
            msg.module_index = module_index;
            msg.function_index = type_index;
            result.messages.push_back(std::move(msg));
            ++result.error_count;
            ok = false;
        }

        if (type.kind == vvm::VVMTypeKind::Array && type.element_count == 0u) {
            VerifierMessage msg;
            msg.severity = VerifierSeverity::Warning;
            msg.code = VerifierCode::InvalidTypeLayout;
            msg.text = "Array type has zero element count.";
            msg.module_index = module_index;
            msg.function_index = type_index;
            result.messages.push_back(std::move(msg));
            ++result.warning_count;
        }
    }

    if (typeRequiresSignature(type.kind)) {
        if (type.return_type_index >= types.size()) {
            VerifierMessage msg;
            msg.severity = VerifierSeverity::Error;
            msg.code = VerifierCode::InvalidReturnType;
            msg.text = "Function type uses an out-of-range return type index.";
            msg.module_index = module_index;
            msg.function_index = type_index;
            result.messages.push_back(std::move(msg));
            ++result.error_count;
            ok = false;
        }

        for (std::size_t i = 0; i < type.param_type_indices.size(); ++i) {
            if (type.param_type_indices[i] >= types.size()) {
                VerifierMessage msg;
                msg.severity = VerifierSeverity::Error;
                msg.code = VerifierCode::InvalidTypeIndex;
                msg.text = "Function type uses an out-of-range parameter type index.";
                msg.module_index = module_index;
                msg.function_index = type_index;
                msg.block_index = i;
                result.messages.push_back(std::move(msg));
                ++result.error_count;
                ok = false;
            }
        }
    }

    if (!type.name.empty()) {
        for (std::size_t i = type_index + 1u; i < types.size(); ++i) {
            if (!types[i].name.empty() && types[i].name == type.name) {
                VerifierMessage msg;
                msg.severity = VerifierSeverity::Warning;
                msg.code = VerifierCode::InvalidTypeTable;
                msg.text = "Duplicate named type detected.";
                msg.module_index = module_index;
                msg.function_index = type_index;
                result.messages.push_back(std::move(msg));
                ++result.warning_count;
                break;
            }
        }
    }

    return ok;
}

static bool verifyInstructionTypeUse(
    const ModuleImage& module_image,
    const vvm::VVMInstruction& instruction,
    std::size_t function_index,
    std::size_t block_index,
    std::size_t instruction_index,
    VerifierResult& result) {
    const auto& types = module_image.module().types();
    const std::size_t module_id = module_image.getModuleId();
    bool ok = true;

    if (instruction.hasTypeIndex() && instruction.type_index >= types.size()) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidTypeIndex;
        msg.text = "Instruction references an out-of-range type index.";
        msg.module_index = module_id;
        msg.function_index = function_index;
        msg.block_index = block_index;
        msg.instruction_index = instruction_index;
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        ok = false;
    }

    if (instruction.hasResultTypeIndex() &&
        instruction.result_type_index >= types.size()) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidTypeIndex;
        msg.text = "Instruction result type index is out of range.";
        msg.module_index = module_id;
        msg.function_index = function_index;
        msg.block_index = block_index;
        msg.instruction_index = instruction_index;
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        ok = false;
    }

    return ok;
}

static bool verifyFunctionTypeUse(
    const ModuleImage& module_image,
    const vvm::VVMFunction& function,
    std::size_t function_index,
    VerifierResult& result) {
    const auto& types = module_image.module().types();
    const std::size_t module_id = module_image.getModuleId();
    bool ok = true;

    if (function.type_index >= types.size()) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidTypeIndex;
        msg.text = "Function signature type index is out of range.";
        msg.module_index = module_id;
        msg.function_index = function_index;
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        return false;
    }

    const auto& signature = types[function.type_index];
    if (signature.kind != vvm::VVMTypeKind::Function) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidABIUse;
        msg.text = "Function does not reference a function-signature type.";
        msg.module_index = module_id;
        msg.function_index = function_index;
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        ok = false;
    }

    const auto& blocks = function.blocks();
    for (std::size_t b = 0; b < blocks.size(); ++b) {
        const auto& instructions = blocks[b].instructions();
        for (std::size_t i = 0; i < instructions.size(); ++i) {
            if (!verifyInstructionTypeUse(
                    module_image,
                    instructions[i],
                    function_index,
                    b,
                    i,
                    result)) {
                ok = false;
            }
        }
    }

    return ok;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by verification pipeline                     */
/* ========================================================================= */

/*
 * This source file currently lives beside the coarse Verifier.cpp layer.
 * There is no dedicated public TypeVerifier.h in the tree yet, so these
 * functions provide focused type verification helpers for future integration.
 */

bool vmVerifyTypeTable(
    const ModuleImage& module_image,
    VerifierResult& result) {
    if (!module_image.hasModule()) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidModuleImage;
        msg.text = "Module image does not contain a decoded module.";
        msg.module_index = module_image.getModuleId();
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        return false;
    }

    const auto& types = module_image.module().types();
    if (types.empty()) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidTypeTable;
        msg.text = "Module type table is empty.";
        msg.module_index = module_image.getModuleId();
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        return false;
    }

    bool ok = true;
    for (std::size_t i = 0; i < types.size(); ++i) {
        if (!verifySingleType(module_image, types[i], i, result)) {
            ok = false;
        }
    }

    return ok;
}

bool vmVerifyFunctionTypeUsage(
    const ModuleImage& module_image,
    VerifierResult& result) {
    if (!module_image.hasModule()) {
        VerifierMessage msg;
        msg.severity = VerifierSeverity::Error;
        msg.code = VerifierCode::InvalidModuleImage;
        msg.text = "Module image does not contain a decoded module.";
        msg.module_index = module_image.getModuleId();
        result.messages.push_back(std::move(msg));
        ++result.error_count;
        return false;
    }

    const auto& functions = module_image.module().functions();
    bool ok = true;

    for (std::size_t i = 0; i < functions.size(); ++i) {
        if (!verifyFunctionTypeUse(module_image, functions[i], i, result)) {
            ok = false;
        }
    }

    return ok;
}

bool vmVerifyAllTypes(
    const ModuleImage& module_image,
    VerifierResult& result) {
    bool ok = true;

    if (!vmVerifyTypeTable(module_image, result)) {
        ok = false;
    }

    if (!vmVerifyFunctionTypeUsage(module_image, result)) {
        ok = false;
    }

    return ok;
}

} /* namespace vm */
} /* namespace veyra */