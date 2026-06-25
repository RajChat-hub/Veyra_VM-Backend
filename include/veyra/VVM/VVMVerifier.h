#ifndef VEYRA_VVM_VVMVERIFIER_H
#define VEYRA_VVM_VVMVERIFIER_H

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

enum class VVMVerifierSeverity : std::uint8_t {
    Note = 0,
    Warning,
    Error
};

enum class VVMVerifierCode : std::uint16_t {
    None = 0,

    InvalidModule,
    InvalidFunction,
    InvalidBlock,
    InvalidInstruction,

    EmptyModuleName,
    EmptyFunctionName,
    EmptyBlockName,

    DuplicateFunctionName,
    DuplicateBlockName,
    DuplicateGlobalName,
    DuplicateImport,
    DuplicateExport,

    MissingEntryFunction,
    MissingBlockTerminator,
    InvalidTerminatorPlacement,
    InvalidBlockEdge,

    InvalidOpcodeEncoding,
    ReservedOpcodeUsed,
    InvalidConstPoolReference,
    InvalidTypeReference,
    InvalidFunctionReference,
    InvalidGlobalReference,
    InvalidImportReference,
    InvalidExportReference,
    InvalidLocalReference,
    InvalidFieldReference,
    InvalidVariantReference,

    MalformedFunctionSignature,
    MalformedTypeDefinition,
    MalformedGlobalDefinition,

    ExternalFunctionHasBody,
    NonExternalFunctionMissingBody,

    InvalidStackEffect,
    StackUnderflow,
    StackOverflow,
    InvalidControlFlow,

    NotWellFormed
};

struct VVMVerifierMessage {
    VVMVerifierSeverity severity;
    VVMVerifierCode code;
    std::string text;

    std::size_t function_index;
    std::size_t block_index;
    std::size_t instruction_index;

    VVMVerifierMessage() noexcept
        : severity(VVMVerifierSeverity::Error),
          code(VVMVerifierCode::None),
          text(),
          function_index(VVMModule::kInvalidIndex),
          block_index(VVMBlock::kInvalidIndex),
          instruction_index(static_cast<std::size_t>(-1)) {}
};

struct VVMVerifierOptions {
    bool verify_module_structure;
    bool verify_function_structure;
    bool verify_block_structure;
    bool verify_instruction_encoding;
    bool verify_references;
    bool verify_control_flow;
    bool verify_stack_discipline;
    bool treat_warnings_as_errors;

    VVMVerifierOptions() noexcept
        : verify_module_structure(true),
          verify_function_structure(true),
          verify_block_structure(true),
          verify_instruction_encoding(true),
          verify_references(true),
          verify_control_flow(true),
          verify_stack_discipline(true),
          treat_warnings_as_errors(false) {}
};

struct VVMVerifierResult {
    bool success;
    std::size_t error_count;
    std::size_t warning_count;
    std::vector<VVMVerifierMessage> messages;

    VVMVerifierResult() noexcept
        : success(true),
          error_count(0),
          warning_count(0),
          messages() {}
};

class VVMVerifier {
public:
    VVMVerifier();
    explicit VVMVerifier(VVMVerifierOptions options) noexcept;

    const VVMVerifierOptions& getOptions() const noexcept;
    void setOptions(const VVMVerifierOptions& options) noexcept;

    VVMVerifierResult verifyModule(const VVMModule& module) const;
    VVMVerifierResult verifyFunction(const VVMModule& module, const VVMFunction& function) const;
    VVMVerifierResult verifyBlock(const VVMModule& module, const VVMFunction& function, const VVMBlock& block) const;
    VVMVerifierResult verifyInstruction(const VVMModule& module, const VVMFunction& function, const VVMBlock& block, const VVMInstruction& instruction) const;

    static VVMVerifierResult verifyModule(
        const VVMModule& module,
        const VVMVerifierOptions& options);

private:
    VVMVerifierOptions options_;

    static void addMessage(
        VVMVerifierResult& result,
        VVMVerifierSeverity severity,
        VVMVerifierCode code,
        const std::string& text,
        std::size_t function_index = VVMModule::kInvalidIndex,
        std::size_t block_index = VVMBlock::kInvalidIndex,
        std::size_t instruction_index = static_cast<std::size_t>(-1));

    static bool finalizeSuccess(
        const VVMVerifierResult& result,
        const VVMVerifierOptions& options) noexcept;

    static void verifyModuleStructure(
        const VVMModule& module,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifyFunctions(
        const VVMModule& module,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifySingleFunction(
        const VVMModule& module,
        const VVMFunction& function,
        std::size_t function_index,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifyBlocks(
        const VVMModule& module,
        const VVMFunction& function,
        std::size_t function_index,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifySingleBlock(
        const VVMModule& module,
        const VVMFunction& function,
        const VVMBlock& block,
        std::size_t function_index,
        std::size_t block_index,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifyInstructions(
        const VVMModule& module,
        const VVMFunction& function,
        const VVMBlock& block,
        std::size_t function_index,
        std::size_t block_index,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifySingleInstruction(
        const VVMModule& module,
        const VVMFunction& function,
        const VVMBlock& block,
        const VVMInstruction& instruction,
        std::size_t function_index,
        std::size_t block_index,
        std::size_t instruction_index,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifyReferences(
        const VVMModule& module,
        const VVMFunction& function,
        const VVMBlock& block,
        const VVMInstruction& instruction,
        std::size_t function_index,
        std::size_t block_index,
        std::size_t instruction_index,
        VVMVerifierResult& result);

    static void verifyControlFlow(
        const VVMModule& module,
        const VVMFunction& function,
        std::size_t function_index,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);

    static void verifyStackDiscipline(
        const VVMFunction& function,
        std::size_t function_index,
        const VVMVerifierOptions& options,
        VVMVerifierResult& result);
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMVERIFIER_H */