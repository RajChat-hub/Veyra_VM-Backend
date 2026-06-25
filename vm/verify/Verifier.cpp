#include "veyravm/Verifier.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMType.h"
#include "veyra/VVM/VVMValue.h"
#include "veyra/VVM/VVMImportTable.h"
#include "veyra/VVM/VVMExportTable.h"
#include "veyra/VVM/VVMConstPool.h"

#include <utility>

namespace veyra {
namespace vm {

Verifier::Verifier()
    : options_() {}

Verifier::Verifier(VerifierOptions options) noexcept
    : options_(std::move(options)) {}

const VerifierOptions& Verifier::getOptions() const noexcept {
    return options_;
}

void Verifier::setOptions(const VerifierOptions& options) noexcept {
    options_ = options;
}

VerifierResult Verifier::verify(const ModuleImage& module_image) const {
    return Verifier::verify(module_image, options_);
}

VerifierResult Verifier::verify(
    const ModuleImage& module_image,
    const VerifierOptions& options) {
    VerifierResult result;

    verifyModuleImage(module_image, options, result);

    if (options.verify_types) {
        verifyTypes(module_image, options, result);
    }

    if (options.verify_functions) {
        verifyFunctions(module_image, options, result);
    }

    if (options.verify_imports) {
        verifyImports(module_image, options, result);
    }

    if (options.verify_exports) {
        verifyExports(module_image, options, result);
    }

    if (options.verify_debug_info) {
        verifyDebugInfo(module_image, options, result);
    }

    result.success = finalizeSuccess(result, options);
    return result;
}

void Verifier::addMessage(
    VerifierResult& result,
    VerifierSeverity severity,
    VerifierCode code,
    const std::string& text,
    std::size_t module_index,
    std::size_t function_index,
    std::size_t block_index,
    std::size_t instruction_index) {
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

bool Verifier::finalizeSuccess(
    const VerifierResult& result,
    const VerifierOptions& options) noexcept {
    if (result.error_count != 0u) {
        return false;
    }

    if (options.treat_warnings_as_errors && result.warning_count != 0u) {
        return false;
    }

    return true;
}

void Verifier::verifyModuleImage(
    const ModuleImage& module_image,
    const VerifierOptions& options,
    VerifierResult& result) {
    (void)options;

    if (!module_image.isWellFormed()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::NotWellFormed,
            "Module image is not well formed.",
            module_image.getModuleId());
        return;
    }

    if (!module_image.isLoaded()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleImage,
            "Module image is not loaded.",
            module_image.getModuleId());
        return;
    }

    if (module_image.getName().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::InvalidModuleName,
            "Module image does not have a logical name.",
            module_image.getModuleId());
    }

    if (!module_image.hasModule()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleImage,
            "Module image does not contain a decoded VVM module.",
            module_image.getModuleId());
        return;
    }

    if (!module_image.buffer().empty() && module_image.sections().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::MalformedMetadata,
            "Loaded module buffer is present but no section metadata was recorded.",
            module_image.getModuleId());
    }

    if (module_image.hasFlag(ModuleImageFlag::HasDebugInfo) &&
        module_image.sections().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::MalformedDebugSection,
            "Debug-info flag is set but the module image has no section descriptors.",
            module_image.getModuleId());
    }
}

void Verifier::verifyTypes(
    const ModuleImage& module_image,
    const VerifierOptions& options,
    VerifierResult& result) {
    (void)options;

    if (!module_image.hasModule()) {
        return;
    }

    const auto& types = module_image.module().types();
    const std::size_t module_index = module_image.getModuleId();

    for (std::size_t i = 0; i < types.size(); ++i) {
        const auto& type = types[i];

        if (type.kind == vvm::VVMTypeKind::Invalid) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidTypeLayout,
                "Encountered invalid VVM type kind.",
                module_index,
                i);
        }

        if (type.size == 0u &&
            type.kind != vvm::VVMTypeKind::Void) {
            addMessage(
                result,
                VerifierSeverity::Warning,
                VerifierCode::InvalidTypeLayout,
                "Non-void VVM type has zero size.",
                module_index,
                i);
        }

        if (type.alignment == 0u) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidTypeLayout,
                "VVM type has zero alignment.",
                module_index,
                i);
        }

        if (type.alignment > 0u &&
            (type.alignment & (type.alignment - 1u)) != 0u) {
            addMessage(
                result,
                VerifierSeverity::Warning,
                VerifierCode::InvalidTypeLayout,
                "VVM type alignment is not a power of two.",
                module_index,
                i);
        }
    }
}

void Verifier::verifyFunctions(
    const ModuleImage& module_image,
    const VerifierOptions& options,
    VerifierResult& result) {
    if (!module_image.hasModule()) {
        return;
    }

    const auto& functions = module_image.module().functions();
    const auto& types = module_image.module().types();
    const std::size_t module_index = module_image.getModuleId();

    bool found_entry_like = false;

    for (std::size_t i = 0; i < functions.size(); ++i) {
        const auto& function = functions[i];

        if (function.type_index >= types.size()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidTypeIndex,
                "Function references an out-of-range type index.",
                module_index,
                i);
        }

        if (function.blocks().empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidFunctionTable,
                "Function has no blocks.",
                module_index,
                i);
            continue;
        }

        if (!function.name.empty()) {
            if (function.name == "main" || function.name == "_start") {
                found_entry_like = true;
            }

            for (std::size_t j = i + 1; j < functions.size(); ++j) {
                if (!functions[j].name.empty() &&
                    functions[j].name == function.name) {
                    addMessage(
                        result,
                        VerifierSeverity::Warning,
                        VerifierCode::DuplicateFunctionName,
                        "Duplicate function name found in module.",
                        module_index,
                        i);
                    break;
                }
            }
        }

        const auto& blocks = function.blocks();
        for (std::size_t block_index = 0; block_index < blocks.size(); ++block_index) {
            const auto& block = blocks[block_index];
            const auto& instructions = block.instructions();

            if (instructions.empty()) {
                addMessage(
                    result,
                    VerifierSeverity::Error,
                    VerifierCode::MissingTerminator,
                    "Block contains no instructions.",
                    module_index,
                    i,
                    block_index);
                continue;
            }

            if (options.verify_control_flow) {
                const auto& tail = instructions.back();
                if (!tail.isTerminator()) {
                    addMessage(
                        result,
                        VerifierSeverity::Error,
                        VerifierCode::MissingTerminator,
                        "Block does not end with a terminator instruction.",
                        module_index,
                        i,
                        block_index,
                        instructions.size() - 1u);
                }

                for (std::size_t inst_index = 0; inst_index + 1u < instructions.size(); ++inst_index) {
                    if (instructions[inst_index].isTerminator()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidTerminatorPlacement,
                            "Terminator appears before the end of the block.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                        break;
                    }
                }
            }

            if (options.verify_stack_discipline) {
                std::ptrdiff_t stack_depth = 0;
                for (std::size_t inst_index = 0; inst_index < instructions.size(); ++inst_index) {
                    const auto& inst = instructions[inst_index];

                    stack_depth -= static_cast<std::ptrdiff_t>(inst.stack_pop_count);
                    if (stack_depth < 0) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::StackUnderflow,
                            "Instruction causes stack underflow.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                        stack_depth = 0;
                    }

                    stack_depth += static_cast<std::ptrdiff_t>(inst.stack_push_count);

                    if (stack_depth > 65536) {
                        addMessage(
                            result,
                            VerifierSeverity::Warning,
                            VerifierCode::StackOverflow,
                            "Instruction sequence produces unusually deep stack growth.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                        break;
                    }

                    if (!inst.isValidOpcode()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidOpcode,
                            "Instruction opcode is invalid.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                    }

                    if (inst.hasTypeIndex() && inst.type_index >= types.size()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidTypeIndex,
                            "Instruction references an out-of-range type index.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                    }

                    if (inst.hasFunctionIndex() &&
                        inst.function_index >= functions.size()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidFunctionIndex,
                            "Instruction references an out-of-range function index.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                    }

                    if (inst.hasBlockIndex() &&
                        inst.block_index >= blocks.size()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidBlockIndex,
                            "Instruction references an out-of-range block index.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                    }

                    if (inst.hasConstantIndex() &&
                        inst.constant_index >= module_image.module().constPool().entries().size()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidConstantIndex,
                            "Instruction references an out-of-range constant pool index.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                    }

                    if (inst.isCallLike() && !inst.hasFunctionIndex() && !inst.hasImportIndex()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidCallTarget,
                            "Call-like instruction does not carry a valid call target.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                    }

                    if (inst.isBranchLike() && !inst.hasBlockIndex()) {
                        addMessage(
                            result,
                            VerifierSeverity::Error,
                            VerifierCode::InvalidBranchTarget,
                            "Branch-like instruction does not carry a valid target block.",
                            module_index,
                            i,
                            block_index,
                            inst_index);
                    }
                }
            }
        }
    }

    if (functions.empty()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidFunctionTable,
            "Module contains no functions.",
            module_index);
    } else if (!found_entry_like) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::MissingEntryFunction,
            "Module does not expose an obvious entry function (main or _start).",
            module_index);
    }
}

void Verifier::verifyImports(
    const ModuleImage& module_image,
    const VerifierOptions& options,
    VerifierResult& result) {
    (void)options;

    if (!module_image.hasModule()) {
        return;
    }

    const auto& imports = module_image.module().imports();
    const auto& types = module_image.module().types();
    const std::size_t module_index = module_image.getModuleId();

    for (std::size_t i = 0; i < imports.size(); ++i) {
        const auto& import_entry = imports[i];

        if (import_entry.module_name.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidImportBinding,
                "Import entry is missing module name.",
                module_index,
                i);
        }

        if (import_entry.symbol_name.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidImportBinding,
                "Import entry is missing symbol name.",
                module_index,
                i);
        }

        if (import_entry.type_index >= types.size() &&
            !types.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidTypeIndex,
                "Import entry references an out-of-range type index.",
                module_index,
                i);
        }

        for (std::size_t j = i + 1; j < imports.size(); ++j) {
            if (imports[j].module_name == import_entry.module_name &&
                imports[j].symbol_name == import_entry.symbol_name &&
                !import_entry.module_name.empty() &&
                !import_entry.symbol_name.empty()) {
                addMessage(
                    result,
                    VerifierSeverity::Warning,
                    VerifierCode::DuplicateImportName,
                    "Duplicate import binding found.",
                    module_index,
                    i);
                break;
            }
        }
    }
}

void Verifier::verifyExports(
    const ModuleImage& module_image,
    const VerifierOptions& options,
    VerifierResult& result) {
    (void)options;

    if (!module_image.hasModule()) {
        return;
    }

    const auto& exports = module_image.module().exports();
    const auto& functions = module_image.module().functions();
    const std::size_t module_index = module_image.getModuleId();

    for (std::size_t i = 0; i < exports.size(); ++i) {
        const auto& export_entry = exports[i];

        if (export_entry.name.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidExportBinding,
                "Export entry is missing symbol name.",
                module_index,
                i);
        }

        if (export_entry.function_index >= functions.size() &&
            !functions.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidFunctionIndex,
                "Export entry references an out-of-range function index.",
                module_index,
                i);
        }

        for (std::size_t j = i + 1; j < exports.size(); ++j) {
            if (!export_entry.name.empty() &&
                exports[j].name == export_entry.name) {
                addMessage(
                    result,
                    VerifierSeverity::Warning,
                    VerifierCode::DuplicateExportName,
                    "Duplicate export name found.",
                    module_index,
                    i);
                break;
            }
        }
    }
}

void Verifier::verifyDebugInfo(
    const ModuleImage& module_image,
    const VerifierOptions& options,
    VerifierResult& result) {
    (void)options;

    const std::size_t module_index = module_image.getModuleId();

    if (!module_image.hasFlag(ModuleImageFlag::HasDebugInfo)) {
        if (!module_image.sections().empty()) {
            bool has_debug_named_section = false;
            for (const auto& section : module_image.sections()) {
                if (section.name.find("debug") != std::string::npos) {
                    has_debug_named_section = true;
                    break;
                }
            }

            if (has_debug_named_section) {
                addMessage(
                    result,
                    VerifierSeverity::Note,
                    VerifierCode::MalformedDebugSection,
                    "Module image has debug-like sections but debug flag is not set.",
                    module_index);
            }
        }
        return;
    }

    if (module_image.sections().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::MalformedDebugSection,
            "Debug info is enabled but no image sections are available.",
            module_index);
        return;
    }

    bool found_debug_section = false;
    for (const auto& section : module_image.sections()) {
        if (section.name.empty()) {
            addMessage(
                result,
                VerifierSeverity::Warning,
                VerifierCode::MalformedMetadata,
                "Section entry has an empty name.",
                module_index);
        }

        if (section.name.find("debug") != std::string::npos) {
            found_debug_section = true;
        }
    }

    if (!found_debug_section) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::MalformedDebugSection,
            "Module advertises debug info but no debug-like section names were found.",
            module_index);
    }
}

const char* toString(VerifierSeverity severity) noexcept {
    switch (severity) {
        case VerifierSeverity::Note:
            return "note";
        case VerifierSeverity::Warning:
            return "warning";
        case VerifierSeverity::Error:
            return "error";
        default:
            return "unknown";
    }
}

const char* toString(VerifierCode code) noexcept {
    switch (code) {
        case VerifierCode::None:
            return "none";
        case VerifierCode::InvalidModuleImage:
            return "invalid-module-image";
        case VerifierCode::InvalidModuleBuffer:
            return "invalid-module-buffer";
        case VerifierCode::InvalidModuleName:
            return "invalid-module-name";
        case VerifierCode::InvalidModuleHeader:
            return "invalid-module-header";
        case VerifierCode::InvalidTypeTable:
            return "invalid-type-table";
        case VerifierCode::InvalidFunctionTable:
            return "invalid-function-table";
        case VerifierCode::InvalidImportTable:
            return "invalid-import-table";
        case VerifierCode::InvalidExportTable:
            return "invalid-export-table";
        case VerifierCode::InvalidConstPool:
            return "invalid-const-pool";
        case VerifierCode::DuplicateFunctionName:
            return "duplicate-function-name";
        case VerifierCode::DuplicateExportName:
            return "duplicate-export-name";
        case VerifierCode::DuplicateImportName:
            return "duplicate-import-name";
        case VerifierCode::InvalidFunctionIndex:
            return "invalid-function-index";
        case VerifierCode::InvalidTypeIndex:
            return "invalid-type-index";
        case VerifierCode::InvalidImportIndex:
            return "invalid-import-index";
        case VerifierCode::InvalidExportIndex:
            return "invalid-export-index";
        case VerifierCode::InvalidConstantIndex:
            return "invalid-constant-index";
        case VerifierCode::InvalidBlockIndex:
            return "invalid-block-index";
        case VerifierCode::MissingEntryFunction:
            return "missing-entry-function";
        case VerifierCode::MissingTerminator:
            return "missing-terminator";
        case VerifierCode::InvalidTerminatorPlacement:
            return "invalid-terminator-placement";
        case VerifierCode::InvalidControlFlowEdge:
            return "invalid-control-flow-edge";
        case VerifierCode::UnreachableBlock:
            return "unreachable-block";
        case VerifierCode::InvalidOpcode:
            return "invalid-opcode";
        case VerifierCode::InvalidOperandEncoding:
            return "invalid-operand-encoding";
        case VerifierCode::InvalidStackEffect:
            return "invalid-stack-effect";
        case VerifierCode::StackUnderflow:
            return "stack-underflow";
        case VerifierCode::StackOverflow:
            return "stack-overflow";
        case VerifierCode::InvalidCallTarget:
            return "invalid-call-target";
        case VerifierCode::InvalidLoadTarget:
            return "invalid-load-target";
        case VerifierCode::InvalidStoreTarget:
            return "invalid-store-target";
        case VerifierCode::InvalidBranchTarget:
            return "invalid-branch-target";
        case VerifierCode::InvalidReturnType:
            return "invalid-return-type";
        case VerifierCode::InvalidImportBinding:
            return "invalid-import-binding";
        case VerifierCode::InvalidExportBinding:
            return "invalid-export-binding";
        case VerifierCode::InvalidTypeLayout:
            return "invalid-type-layout";
        case VerifierCode::InvalidABIUse:
            return "invalid-abi-use";
        case VerifierCode::MalformedDebugSection:
            return "malformed-debug-section";
        case VerifierCode::MalformedMetadata:
            return "malformed-metadata";
        case VerifierCode::NotWellFormed:
            return "not-well-formed";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */