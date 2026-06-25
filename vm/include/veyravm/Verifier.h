#ifndef VEYRAVM_VERIFIER_H
#define VEYRAVM_VERIFIER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/ModuleImage.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

enum class VerifierSeverity : std::uint8_t {
    Note = 0,
    Warning,
    Error
};

enum class VerifierCode : std::uint16_t {
    None = 0,

    InvalidModuleImage,
    InvalidModuleBuffer,
    InvalidModuleName,
    InvalidModuleHeader,

    InvalidTypeTable,
    InvalidFunctionTable,
    InvalidImportTable,
    InvalidExportTable,
    InvalidConstPool,

    DuplicateFunctionName,
    DuplicateExportName,
    DuplicateImportName,

    InvalidFunctionIndex,
    InvalidTypeIndex,
    InvalidImportIndex,
    InvalidExportIndex,
    InvalidConstantIndex,
    InvalidBlockIndex,

    MissingEntryFunction,
    MissingTerminator,
    InvalidTerminatorPlacement,
    InvalidControlFlowEdge,
    UnreachableBlock,

    InvalidOpcode,
    InvalidOperandEncoding,
    InvalidStackEffect,
    StackUnderflow,
    StackOverflow,

    InvalidCallTarget,
    InvalidLoadTarget,
    InvalidStoreTarget,
    InvalidBranchTarget,
    InvalidReturnType,

    InvalidImportBinding,
    InvalidExportBinding,
    InvalidTypeLayout,
    InvalidABIUse,

    MalformedDebugSection,
    MalformedMetadata,

    NotWellFormed
};

struct VerifierMessage {
    VerifierSeverity severity;
    VerifierCode code;
    std::string text;

    std::size_t module_index;
    std::size_t function_index;
    std::size_t block_index;
    std::size_t instruction_index;

    VerifierMessage() noexcept
        : severity(VerifierSeverity::Error),
          code(VerifierCode::None),
          text(),
          module_index(static_cast<std::size_t>(-1)),
          function_index(static_cast<std::size_t>(-1)),
          block_index(static_cast<std::size_t>(-1)),
          instruction_index(static_cast<std::size_t>(-1)) {}
};

struct VerifierOptions {
    bool verify_module_structure;
    bool verify_types;
    bool verify_functions;
    bool verify_control_flow;
    bool verify_stack_discipline;
    bool verify_imports;
    bool verify_exports;
    bool verify_debug_info;
    bool treat_warnings_as_errors;

    VerifierOptions() noexcept
        : verify_module_structure(true),
          verify_types(true),
          verify_functions(true),
          verify_control_flow(true),
          verify_stack_discipline(true),
          verify_imports(true),
          verify_exports(true),
          verify_debug_info(true),
          treat_warnings_as_errors(false) {}
};

struct VerifierResult {
    bool success;
    std::size_t error_count;
    std::size_t warning_count;
    std::vector<VerifierMessage> messages;

    VerifierResult() noexcept
        : success(true),
          error_count(0),
          warning_count(0),
          messages() {}

    bool ok() const noexcept {
        return success;
    }
};

class Verifier {
public:
    Verifier();
    explicit Verifier(VerifierOptions options) noexcept;

    const VerifierOptions& getOptions() const noexcept;
    void setOptions(const VerifierOptions& options) noexcept;

    VerifierResult verify(const ModuleImage& module_image) const;

    static VerifierResult verify(
        const ModuleImage& module_image,
        const VerifierOptions& options);

private:
    VerifierOptions options_;

    static void addMessage(
        VerifierResult& result,
        VerifierSeverity severity,
        VerifierCode code,
        const std::string& text,
        std::size_t module_index = static_cast<std::size_t>(-1),
        std::size_t function_index = static_cast<std::size_t>(-1),
        std::size_t block_index = static_cast<std::size_t>(-1),
        std::size_t instruction_index = static_cast<std::size_t>(-1));

    static bool finalizeSuccess(
        const VerifierResult& result,
        const VerifierOptions& options) noexcept;

    static void verifyModuleImage(
        const ModuleImage& module_image,
        const VerifierOptions& options,
        VerifierResult& result);

    static void verifyTypes(
        const ModuleImage& module_image,
        const VerifierOptions& options,
        VerifierResult& result);

    static void verifyFunctions(
        const ModuleImage& module_image,
        const VerifierOptions& options,
        VerifierResult& result);

    static void verifyImports(
        const ModuleImage& module_image,
        const VerifierOptions& options,
        VerifierResult& result);

    static void verifyExports(
        const ModuleImage& module_image,
        const VerifierOptions& options,
        VerifierResult& result);

    static void verifyDebugInfo(
        const ModuleImage& module_image,
        const VerifierOptions& options,
        VerifierResult& result);
};

constexpr bool isValidVerifierSeverity(VerifierSeverity severity) noexcept {
    switch (severity) {
        case VerifierSeverity::Note:
        case VerifierSeverity::Warning:
        case VerifierSeverity::Error:
            return true;
        default:
            return false;
    }
}

const char* toString(VerifierSeverity severity) noexcept;
const char* toString(VerifierCode code) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VERIFIER_H */