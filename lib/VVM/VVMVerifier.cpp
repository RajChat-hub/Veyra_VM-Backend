#include "veyra/VVM/VVMVerifier.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace vvm {

VVMVerifier::VVMVerifier()
    : options_() {}

VVMVerifier::VVMVerifier(VVMVerifierOptions options) noexcept
    : options_(options) {}

const VVMVerifierOptions& VVMVerifier::getOptions() const noexcept {
    return options_;
}

void VVMVerifier::setOptions(const VVMVerifierOptions& options) noexcept {
    options_ = options;
}

VVMVerifierResult VVMVerifier::verifyModule(const VVMModule& module) const {
    return verifyModule(module, options_);
}

VVMVerifierResult VVMVerifier::verifyFunction(
    const VVMModule& module,
    const VVMFunction& function) const {
    VVMVerifierResult result;

    verifySingleFunction(
        module,
        function,
        VVMModule::kInvalidIndex,
        options_,
        result);

    result.success = finalizeSuccess(result, options_);
    return result;
}

VVMVerifierResult VVMVerifier::verifyBlock(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMBlock& block) const {
    VVMVerifierResult result;

    verifySingleBlock(
        module,
        function,
        block,
        VVMModule::kInvalidIndex,
        VVMBlock::kInvalidIndex,
        options_,
        result);

    result.success = finalizeSuccess(result, options_);
    return result;
}

VVMVerifierResult VVMVerifier::verifyInstruction(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMBlock& block,
    const VVMInstruction& instruction) const {
    VVMVerifierResult result;

    verifySingleInstruction(
        module,
        function,
        block,
        instruction,
        VVMModule::kInvalidIndex,
        VVMBlock::kInvalidIndex,
        static_cast<std::size_t>(-1),
        options_,
        result);

    result.success = finalizeSuccess(result, options_);
    return result;
}

VVMVerifierResult VVMVerifier::verifyModule(
    const VVMModule& module,
    const VVMVerifierOptions& options) {
    VVMVerifierResult result;

    if (options.verify_module_structure) {
        verifyModuleStructure(module, options, result);
    }

    verifyFunctions(module, options, result);

    result.success = finalizeSuccess(result, options);
    return result;
}

void VVMVerifier::addMessage(
    VVMVerifierResult& result,
    VVMVerifierSeverity severity,
    VVMVerifierCode code,
    const std::string& text,
    std::size_t function_index,
    std::size_t block_index,
    std::size_t instruction_index) {
    VVMVerifierMessage message;
    message.severity = severity;
    message.code = code;
    message.text = text;
    message.function_index = function_index;
    message.block_index = block_index;
    message.instruction_index = instruction_index;
    result.messages.push_back(message);

    if (severity == VVMVerifierSeverity::Error) {
        ++result.error_count;
    } else if (severity == VVMVerifierSeverity::Warning) {
        ++result.warning_count;
    }
}

bool VVMVerifier::finalizeSuccess(
    const VVMVerifierResult& result,
    const VVMVerifierOptions& options) noexcept {
    if (result.error_count != 0) {
        return false;
    }

    if (options.treat_warnings_as_errors && result.warning_count != 0) {
        return false;
    }

    return true;
}

void VVMVerifier::verifyModuleStructure(
    const VVMModule& module,
    const VVMVerifierOptions&,
    VVMVerifierResult& result) {
    if (module.getName().empty()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::EmptyModuleName,
            "Module name is empty");
    }

    if (!module.isWellFormed()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::InvalidModule,
            "Module is not well formed");
    }

    if (module.hasFlag(VVMModuleFlag::HasEntryPoint) &&
        module.getEntryFunctionName().empty()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::MissingEntryFunction,
            "Module declares an entry point flag but has no entry function name");
    }

    const std::vector<VVMGlobal>& globals = module.globals();
    for (std::size_t i = 0; i < globals.size(); ++i) {
        if (globals[i].name.empty()) {
            addMessage(
                result,
                VVMVerifierSeverity::Error,
                VVMVerifierCode::MalformedGlobalDefinition,
                "Global name is empty");
        }

        for (std::size_t j = i + 1; j < globals.size(); ++j) {
            if (globals[i].name == globals[j].name) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::DuplicateGlobalName,
                    "Duplicate global name: " + globals[i].name);
            }
        }
    }

    const std::vector<VVMImportEntry>& imports = module.imports().entries();
    for (std::size_t i = 0; i < imports.size(); ++i) {
        for (std::size_t j = i + 1; j < imports.size(); ++j) {
            if (imports[i].kind == imports[j].kind &&
                imports[i].module_name == imports[j].module_name &&
                imports[i].symbol_name == imports[j].symbol_name) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::DuplicateImport,
                    "Duplicate import: " + imports[i].module_name + "::" + imports[i].symbol_name);
            }
        }
    }

    const std::vector<VVMExportEntry>& exports = module.exports().entries();
    for (std::size_t i = 0; i < exports.size(); ++i) {
        for (std::size_t j = i + 1; j < exports.size(); ++j) {
            if (exports[i].kind == exports[j].kind &&
                exports[i].symbol_name == exports[j].symbol_name) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::DuplicateExport,
                    "Duplicate export: " + exports[i].symbol_name);
            }
        }
    }
}

void VVMVerifier::verifyFunctions(
    const VVMModule& module,
    const VVMVerifierOptions& options,
    VVMVerifierResult& result) {
    const std::vector<VVMFunction>& functions = module.functions();

    for (std::size_t i = 0; i < functions.size(); ++i) {
        for (std::size_t j = i + 1; j < functions.size(); ++j) {
            if (functions[i].getName() == functions[j].getName()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::DuplicateFunctionName,
                    "Duplicate function name: " + functions[i].getName(),
                    i);
            }
        }
    }

    for (std::size_t i = 0; i < functions.size(); ++i) {
        verifySingleFunction(module, functions[i], i, options, result);
    }

    if (module.hasFlag(VVMModuleFlag::HasEntryPoint)) {
        const std::string& entry_name = module.getEntryFunctionName();
        if (!entry_name.empty() && module.findFunctionByName(entry_name) == nullptr) {
            addMessage(
                result,
                VVMVerifierSeverity::Error,
                VVMVerifierCode::MissingEntryFunction,
                "Entry function not found: " + entry_name);
        }
    }
}

void VVMVerifier::verifySingleFunction(
    const VVMModule& module,
    const VVMFunction& function,
    std::size_t function_index,
    const VVMVerifierOptions& options,
    VVMVerifierResult& result) {
    if (function.getName().empty()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::EmptyFunctionName,
            "Function name is empty",
            function_index);
    }

    if (!function.isWellFormed()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::InvalidFunction,
            "Function is not well formed",
            function_index);
    }

    if (function.isExternal() && function.hasBody()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::ExternalFunctionHasBody,
            "External function must not have a body",
            function_index);
    }

    if (!function.isExternal() && !function.isIntrinsic() && !function.hasBody()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::NonExternalFunctionMissingBody,
            "Non-external function is missing a body",
            function_index);
    }

    if (options.verify_function_structure || options.verify_block_structure) {
        verifyBlocks(module, function, function_index, options, result);
    }

    if (options.verify_control_flow) {
        verifyControlFlow(module, function, function_index, options, result);
    }

    if (options.verify_stack_discipline) {
        verifyStackDiscipline(function, function_index, options, result);
    }
}

void VVMVerifier::verifyBlocks(
    const VVMModule& module,
    const VVMFunction& function,
    std::size_t function_index,
    const VVMVerifierOptions& options,
    VVMVerifierResult& result) {
    const std::vector<VVMBlock>& blocks = function.blocks();

    for (std::size_t i = 0; i < blocks.size(); ++i) {
        for (std::size_t j = i + 1; j < blocks.size(); ++j) {
            if (blocks[i].getName() == blocks[j].getName()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::DuplicateBlockName,
                    "Duplicate block name: " + blocks[i].getName(),
                    function_index,
                    i);
            }
        }
    }

    for (std::size_t i = 0; i < blocks.size(); ++i) {
        verifySingleBlock(module, function, blocks[i], function_index, i, options, result);
    }
}

void VVMVerifier::verifySingleBlock(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMBlock& block,
    std::size_t function_index,
    std::size_t block_index,
    const VVMVerifierOptions& options,
    VVMVerifierResult& result) {
    if (block.getName().empty()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::EmptyBlockName,
            "Block name is empty",
            function_index,
            block_index);
    }

    if (!block.isWellFormed()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::InvalidBlock,
            "Block is not well formed",
            function_index,
            block_index);
    }

    if (!block.hasTerminator()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::MissingBlockTerminator,
            "Block has no terminator instruction",
            function_index,
            block_index);
    }

    const std::vector<std::uint16_t>& successors = block.successors();
    for (std::size_t i = 0; i < successors.size(); ++i) {
        if (successors[i] >= function.blocks().size()) {
            addMessage(
                result,
                VVMVerifierSeverity::Error,
                VVMVerifierCode::InvalidBlockEdge,
                "Block successor index is out of range",
                function_index,
                block_index);
        }
    }

    const std::vector<std::uint16_t>& predecessors = block.predecessors();
    for (std::size_t i = 0; i < predecessors.size(); ++i) {
        if (predecessors[i] >= function.blocks().size()) {
            addMessage(
                result,
                VVMVerifierSeverity::Error,
                VVMVerifierCode::InvalidBlockEdge,
                "Block predecessor index is out of range",
                function_index,
                block_index);
        }
    }

    if (options.verify_instruction_encoding || options.verify_references) {
        verifyInstructions(module, function, block, function_index, block_index, options, result);
    }
}

void VVMVerifier::verifyInstructions(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMBlock& block,
    std::size_t function_index,
    std::size_t block_index,
    const VVMVerifierOptions& options,
    VVMVerifierResult& result) {
    const std::vector<VVMInstruction>& instructions = block.instructions();

    for (std::size_t i = 0; i < instructions.size(); ++i) {
        verifySingleInstruction(
            module,
            function,
            block,
            instructions[i],
            function_index,
            block_index,
            i,
            options,
            result);
    }

    for (std::size_t i = 0; i < instructions.size(); ++i) {
        if (isTerminatorOpcode(instructions[i].opcode) && i + 1 < instructions.size()) {
            addMessage(
                result,
                VVMVerifierSeverity::Error,
                VVMVerifierCode::InvalidTerminatorPlacement,
                "Terminator instruction must be the last instruction in a block",
                function_index,
                block_index,
                i);
            break;
        }
    }
}

void VVMVerifier::verifySingleInstruction(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMBlock& block,
    const VVMInstruction& instruction,
    std::size_t function_index,
    std::size_t block_index,
    std::size_t instruction_index,
    const VVMVerifierOptions& options,
    VVMVerifierResult& result) {
    (void)block;

    if (!instruction.isValid()) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::InvalidInstruction,
            "Instruction is invalid",
            function_index,
            block_index,
            instruction_index);
        return;
    }

    if (isReservedOpcode(instruction.opcode)) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::ReservedOpcodeUsed,
            "Reserved opcode is used",
            function_index,
            block_index,
            instruction_index);
    }

    if (options.verify_instruction_encoding && !validateInstructionEncoding(instruction)) {
        addMessage(
            result,
            VVMVerifierSeverity::Error,
            VVMVerifierCode::InvalidOpcodeEncoding,
            "Instruction encoding is invalid",
            function_index,
            block_index,
            instruction_index);
    }

    if (options.verify_references) {
        verifyReferences(
            module,
            function,
            block,
            instruction,
            function_index,
            block_index,
            instruction_index,
            result);
    }
}

void VVMVerifier::verifyReferences(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMBlock&,
    const VVMInstruction& instruction,
    std::size_t function_index,
    std::size_t block_index,
    std::size_t instruction_index,
    VVMVerifierResult& result) {
    const VVMOperandEncoding encoding = getOpcodeOperandEncoding(instruction.opcode);
    const VVMDecodedOperands operands = decodeOperands(instruction);

    switch (encoding) {
        case VVMOperandEncoding::ConstIndexU16:
            if (operands.a >= module.constPool().size()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidConstPoolReference,
                    "Constant pool reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::TypeIndexU16:
            if (operands.a >= module.types().size()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidTypeReference,
                    "Type reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::FunctionIndexU16:
            if (operands.a >= module.functions().size()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidFunctionReference,
                    "Function reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::GlobalIndexU16:
            if (operands.a >= module.globals().size()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidGlobalReference,
                    "Global reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::ImportIndexU16:
            if (operands.a >= module.imports().size()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidImportReference,
                    "Import reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::ExportIndexU16:
            if (operands.a >= module.exports().size()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidExportReference,
                    "Export reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::LocalIndexU16:
            if (operands.a >= function.getMaxLocals()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidLocalReference,
                    "Local reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::FieldIndexU16:
            if (module.types().empty()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidFieldReference,
                    "Field reference cannot be resolved because no types are available",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::VariantIndexU16:
            if (module.types().empty()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidVariantReference,
                    "Variant reference cannot be resolved because no types are available",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::LocalAndU8:
            if (operands.a >= function.getMaxLocals()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidLocalReference,
                    "Local reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        case VVMOperandEncoding::TypeAndU16:
            if (operands.a >= module.types().size()) {
                addMessage(
                    result,
                    VVMVerifierSeverity::Error,
                    VVMVerifierCode::InvalidTypeReference,
                    "Type reference is out of range",
                    function_index,
                    block_index,
                    instruction_index);
            }
            break;

        default:
            break;
    }
}

void VVMVerifier::verifyControlFlow(
    const VVMModule&,
    const VVMFunction& function,
    std::size_t function_index,
    const VVMVerifierOptions&,
    VVMVerifierResult& result) {
    const std::vector<VVMBlock>& blocks = function.blocks();

    for (std::size_t i = 0; i < blocks.size(); ++i) {
        const VVMInstruction* terminator = blocks[i].getTerminator();
        if (terminator == nullptr) {
            continue;
        }

        if (isBranchOpcode(terminator->opcode) && blocks[i].successors().empty()) {
            addMessage(
                result,
                VVMVerifierSeverity::Error,
                VVMVerifierCode::InvalidControlFlow,
                "Branching block has no successors",
                function_index,
                i);
        }
    }
}

void VVMVerifier::verifyStackDiscipline(
    const VVMFunction& function,
    std::size_t function_index,
    const VVMVerifierOptions&,
    VVMVerifierResult& result) {
    const std::vector<VVMBlock>& blocks = function.blocks();

    for (std::size_t bi = 0; bi < blocks.size(); ++bi) {
        std::ptrdiff_t depth = 0;
        const std::vector<VVMInstruction>& instructions = blocks[bi].instructions();

        for (std::size_t ii = 0; ii < instructions.size(); ++ii) {
            const VVMStackEffect effect = getOpcodeStackEffect(instructions[ii].opcode);

            if (effect.kind == VVMStackEffectKind::Fixed) {
                if (effect.pops >= 0) {
                    depth -= effect.pops;
                    if (depth < 0) {
                        addMessage(
                            result,
                            VVMVerifierSeverity::Error,
                            VVMVerifierCode::StackUnderflow,
                            "Stack underflow detected",
                            function_index,
                            bi,
                            ii);
                        depth = 0;
                    }
                }

                if (effect.pushes >= 0) {
                    depth += effect.pushes;
                }

                if (depth > static_cast<std::ptrdiff_t>(function.getMaxStack())) {
                    addMessage(
                        result,
                        VVMVerifierSeverity::Warning,
                        VVMVerifierCode::StackOverflow,
                        "Observed stack depth exceeds declared max_stack",
                        function_index,
                        bi,
                        ii);
                    depth = function.getMaxStack();
                }
            }
        }
    }
}

} /* namespace vvm */
} /* namespace veyra */