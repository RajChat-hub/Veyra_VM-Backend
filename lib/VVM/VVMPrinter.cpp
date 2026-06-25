#include "veyra/VVM/VVMPrinter.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <ostream>
#include <sstream>

namespace veyra {
namespace vvm {

VVMPrinter::VVMPrinter()
    : options_() {}

VVMPrinter::VVMPrinter(VVMPrinterOptions options) noexcept
    : options_(options) {}

const VVMPrinterOptions& VVMPrinter::getOptions() const noexcept {
    return options_;
}

void VVMPrinter::setOptions(const VVMPrinterOptions& options) noexcept {
    options_ = options;
}

void VVMPrinter::printModule(const VVMModule& module, std::ostream& out) const {
    if (options_.show_header) {
        printModuleHeader(module, out);
    }

    if (options_.show_const_pool) {
        printModuleConstPool(module, out);
    }

    if (options_.show_imports) {
        printModuleImports(module, out);
    }

    if (options_.show_exports) {
        printModuleExports(module, out);
    }

    if (options_.show_types) {
        printModuleTypes(module, out);
    }

    if (options_.show_globals) {
        printModuleGlobals(module, out);
    }

    if (options_.show_functions) {
        printModuleFunctions(module, out);
    }
}

void VVMPrinter::printFunction(const VVMFunction& function, std::ostream& out) const {
    out << "function " << function.getName();

    if (!options_.compact) {
        out << " {\n";
        indent(out, 1);
        out << "kind: " << kindToString(function.getKind()) << "\n";

        if (options_.show_indices) {
            indent(out, 1);
            out << "return_type_index: " << function.getReturnTypeIndex() << "\n";
        }

        indent(out, 1);
        out << "max_stack: " << function.getMaxStack() << "\n";

        indent(out, 1);
        out << "max_locals: " << function.getMaxLocals() << "\n";

        indent(out, 1);
        out << "parameters: " << function.getParameterCount() << "\n";

        const std::vector<VVMFunctionParameter>& params = function.parameters();
        for (std::size_t i = 0; i < params.size(); ++i) {
            indent(out, 2);
            if (options_.show_indices) {
                out << "[" << i << "] ";
            }
            out << params[i].name;
            if (options_.show_indices) {
                out << " : type#" << params[i].type_index;
            }
            out << "\n";
        }

        indent(out, 1);
        out << "locals: " << function.getLocalCount() << "\n";

        const std::vector<VVMLocalSlot>& locals = function.locals();
        for (std::size_t i = 0; i < locals.size(); ++i) {
            indent(out, 2);
            if (options_.show_indices) {
                out << "[" << i << "] ";
            }
            out << locals[i].name;
            if (options_.show_indices) {
                out << " : type#" << locals[i].type_index;
            }
            out << (locals[i].mutable_slot ? " mutable" : " immutable") << "\n";
        }

        if (options_.show_blocks) {
            indent(out, 1);
            out << "blocks: " << function.getBlockCount() << "\n";
            const std::vector<VVMBlock>& blocks = function.blocks();
            for (std::size_t i = 0; i < blocks.size(); ++i) {
                indent(out, 2);
                if (options_.show_indices) {
                    out << "[" << i << "] ";
                }
                printBlock(blocks[i], out);
                out << "\n";
            }
        }

        out << "}";
    } else {
        out << "()";
    }
}

void VVMPrinter::printBlock(const VVMBlock& block, std::ostream& out) const {
    out << "block " << block.getName();

    if (!options_.compact) {
        out << " {\n";

        if (options_.show_flags) {
            indent(out, 1);
            out << "flags: " << block.getFlagsRaw() << "\n";
        }

        if (options_.show_indices) {
            indent(out, 1);
            out << "successors:";
            const std::vector<std::uint16_t>& successors = block.successors();
            if (successors.empty()) {
                out << " <none>";
            } else {
                for (std::size_t i = 0; i < successors.size(); ++i) {
                    out << (i == 0 ? " " : ", ") << successors[i];
                }
            }
            out << "\n";

            indent(out, 1);
            out << "predecessors:";
            const std::vector<std::uint16_t>& predecessors = block.predecessors();
            if (predecessors.empty()) {
                out << " <none>";
            } else {
                for (std::size_t i = 0; i < predecessors.size(); ++i) {
                    out << (i == 0 ? " " : ", ") << predecessors[i];
                }
            }
            out << "\n";
        }

        if (options_.show_instructions) {
            indent(out, 1);
            out << "instructions: " << block.getInstructionCount() << "\n";
            const std::vector<VVMInstruction>& insts = block.instructions();
            for (std::size_t i = 0; i < insts.size(); ++i) {
                indent(out, 2);
                if (options_.show_indices) {
                    out << "[" << i << "] ";
                }
                printInstruction(insts[i], out);
                out << "\n";
            }
        }

        out << "}";
    }
}

void VVMPrinter::printInstruction(const VVMInstruction& instruction, std::ostream& out) const {
    out << vvm::formatInstruction(instruction);
}

void VVMPrinter::printType(const VVMType& type, std::ostream& out) const {
    out << "type " << type.getName();

    if (!options_.compact) {
        out << " {\n";
        indent(out, 1);
        out << "kind: " << kindToString(type.getKind()) << "\n";

        if (options_.show_flags) {
            indent(out, 1);
            out << "flags: " << type.getFlagsRaw() << "\n";
        }

        if (options_.show_indices) {
            indent(out, 1);
            out << "element_type_index: " << type.getElementTypeIndex() << "\n";
            indent(out, 1);
            out << "return_type_index: " << type.getReturnTypeIndex() << "\n";
        }

        indent(out, 1);
        out << "array_length: " << type.getArrayLength() << "\n";
        indent(out, 1);
        out << "sizeof: " << type.getSizeOf() << "\n";
        indent(out, 1);
        out << "alignment: " << type.getAlignment() << "\n";

        const std::vector<std::uint32_t>& params = type.parameterTypeIndices();
        if (!params.empty()) {
            indent(out, 1);
            out << "parameter_types:";
            for (std::size_t i = 0; i < params.size(); ++i) {
                out << (i == 0 ? " " : ", ") << params[i];
            }
            out << "\n";
        }

        const std::vector<VVMStructField>& fields = type.fields();
        if (!fields.empty()) {
            indent(out, 1);
            out << "fields:\n";
            for (std::size_t i = 0; i < fields.size(); ++i) {
                indent(out, 2);
                if (options_.show_indices) {
                    out << "[" << i << "] ";
                }
                out << fields[i].name;
                if (options_.show_indices) {
                    out << " : type#" << fields[i].type_index
                        << " field_index=" << fields[i].field_index;
                }
                out << "\n";
            }
        }

        const std::vector<VVMEnumVariant>& variants = type.variants();
        if (!variants.empty()) {
            indent(out, 1);
            out << "variants:\n";
            for (std::size_t i = 0; i < variants.size(); ++i) {
                indent(out, 2);
                if (options_.show_indices) {
                    out << "[" << i << "] ";
                }
                out << variants[i].name << " tag=" << variants[i].tag;
                if (!variants[i].payload_type_indices.empty()) {
                    out << " payload(";
                    for (std::size_t j = 0; j < variants[i].payload_type_indices.size(); ++j) {
                        if (j != 0) {
                            out << ", ";
                        }
                        out << "type#" << variants[i].payload_type_indices[j];
                    }
                    out << ")";
                }
                out << "\n";
            }
        }

        out << "}";
    }
}

void VVMPrinter::printValue(const VVMValue& value, std::ostream& out) const {
    out << kindToString(value.getKind()) << "(" << value.toString() << ")";
}

void VVMPrinter::printConstant(const VVMConstant& constant, std::ostream& out) const {
    out << kindToString(constant.getKind()) << "(" << constant.toString() << ")";
}

void VVMPrinter::printImport(const VVMImportEntry& entry, std::ostream& out) const {
    out << "import " << entry.module_name << "::" << entry.symbol_name
        << " kind=" << kindToString(entry.kind);

    if (options_.show_indices) {
        out << " type#" << entry.type_index;
    }

    if (options_.show_flags) {
        out << " flags=" << entry.flags;
    }
}

void VVMPrinter::printExport(const VVMExportEntry& entry, std::ostream& out) const {
    out << "export " << entry.symbol_name
        << " kind=" << kindToString(entry.kind);

    if (options_.show_indices) {
        out << " target#" << entry.target_index
            << " type#" << entry.type_index;
    }

    if (options_.show_flags) {
        out << " flags=" << entry.flags;
    }
}

std::string VVMPrinter::toString(const VVMModule& module) const {
    std::ostringstream out;
    printModule(module, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMFunction& function) const {
    std::ostringstream out;
    printFunction(function, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMBlock& block) const {
    std::ostringstream out;
    printBlock(block, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMInstruction& instruction) const {
    std::ostringstream out;
    printInstruction(instruction, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMType& type) const {
    std::ostringstream out;
    printType(type, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMValue& value) const {
    std::ostringstream out;
    printValue(value, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMConstant& constant) const {
    std::ostringstream out;
    printConstant(constant, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMImportEntry& entry) const {
    std::ostringstream out;
    printImport(entry, out);
    return out.str();
}

std::string VVMPrinter::toString(const VVMExportEntry& entry) const {
    std::ostringstream out;
    printExport(entry, out);
    return out.str();
}

std::string VVMPrinter::formatModule(
    const VVMModule& module,
    const VVMPrinterOptions& options) {
    VVMPrinter printer(options);
    return printer.toString(module);
}

std::string VVMPrinter::formatFunction(
    const VVMFunction& function,
    const VVMPrinterOptions& options) {
    VVMPrinter printer(options);
    return printer.toString(function);
}

std::string VVMPrinter::formatBlock(
    const VVMBlock& block,
    const VVMPrinterOptions& options) {
    VVMPrinter printer(options);
    return printer.toString(block);
}

std::string VVMPrinter::formatInstruction(
    const VVMInstruction& instruction,
    const VVMPrinterOptions& options) {
    VVMPrinter printer(options);
    return printer.toString(instruction);
}

void VVMPrinter::printModuleHeader(const VVMModule& module, std::ostream& out) const {
    out << "module " << module.getName();

    if (!options_.compact) {
        out << " {\n";
        indent(out, 1);
        out << "kind: " << kindToString(module.getKind()) << "\n";

        if (options_.show_flags) {
            indent(out, 1);
            out << "flags: " << module.getFlagsRaw() << "\n";
        }

        indent(out, 1);
        out << "version: "
            << module.getVersion().major << "."
            << module.getVersion().minor << "."
            << module.getVersion().patch << "\n";

        indent(out, 1);
        out << "source_module_name: " << module.getSourceModuleName() << "\n";

        indent(out, 1);
        out << "entry_function_name: " << module.getEntryFunctionName() << "\n";
    } else {
        out << "\n";
    }
}

void VVMPrinter::printModuleConstPool(const VVMModule& module, std::ostream& out) const {
    const std::vector<VVMConstant>& entries = module.constPool().entries();
    if (!options_.compact) {
        indent(out, 1);
    }
    out << "const_pool: " << entries.size();
    if (options_.compact) {
        out << "\n";
        return;
    }
    out << "\n";

    for (std::size_t i = 0; i < entries.size(); ++i) {
        indent(out, 2);
        if (options_.show_indices) {
            out << "[" << i << "] ";
        }
        printConstant(entries[i], out);
        out << "\n";
    }
}

void VVMPrinter::printModuleImports(const VVMModule& module, std::ostream& out) const {
    const std::vector<VVMImportEntry>& entries = module.imports().entries();
    if (!options_.compact) {
        indent(out, 1);
    }
    out << "imports: " << entries.size();
    if (options_.compact) {
        out << "\n";
        return;
    }
    out << "\n";

    for (std::size_t i = 0; i < entries.size(); ++i) {
        indent(out, 2);
        if (options_.show_indices) {
            out << "[" << i << "] ";
        }
        printImport(entries[i], out);
        out << "\n";
    }
}

void VVMPrinter::printModuleExports(const VVMModule& module, std::ostream& out) const {
    const std::vector<VVMExportEntry>& entries = module.exports().entries();
    if (!options_.compact) {
        indent(out, 1);
    }
    out << "exports: " << entries.size();
    if (options_.compact) {
        out << "\n";
        return;
    }
    out << "\n";

    for (std::size_t i = 0; i < entries.size(); ++i) {
        indent(out, 2);
        if (options_.show_indices) {
            out << "[" << i << "] ";
        }
        printExport(entries[i], out);
        out << "\n";
    }
}

void VVMPrinter::printModuleTypes(const VVMModule& module, std::ostream& out) const {
    const std::vector<VVMType>& types = module.types();
    if (!options_.compact) {
        indent(out, 1);
    }
    out << "types: " << types.size();
    if (options_.compact) {
        out << "\n";
        return;
    }
    out << "\n";

    for (std::size_t i = 0; i < types.size(); ++i) {
        indent(out, 2);
        if (options_.show_indices) {
            out << "[" << i << "] ";
        }
        printType(types[i], out);
        out << "\n";
    }
}

void VVMPrinter::printModuleGlobals(const VVMModule& module, std::ostream& out) const {
    const std::vector<VVMGlobal>& globals = module.globals();
    if (!options_.compact) {
        indent(out, 1);
    }
    out << "globals: " << globals.size();
    if (options_.compact) {
        out << "\n";
        return;
    }
    out << "\n";

    for (std::size_t i = 0; i < globals.size(); ++i) {
        indent(out, 2);
        if (options_.show_indices) {
            out << "[" << i << "] ";
        }
        out << globals[i].name;
        if (options_.show_indices) {
            out << " : type#" << globals[i].type_index;
        }
        out << (globals[i].is_mutable ? " mutable" : " immutable");
        out << (globals[i].is_exported ? " exported" : "");
        out << (globals[i].has_initializer ? " init" : "");
        if (globals[i].has_initializer && options_.show_indices) {
            out << " const#" << globals[i].initializer_const_index;
        }
        out << "\n";
    }
}

void VVMPrinter::printModuleFunctions(const VVMModule& module, std::ostream& out) const {
    const std::vector<VVMFunction>& functions = module.functions();
    if (!options_.compact) {
        indent(out, 1);
    }
    out << "functions: " << functions.size();
    if (options_.compact) {
        out << "\n";
        return;
    }
    out << "\n";

    for (std::size_t i = 0; i < functions.size(); ++i) {
        indent(out, 2);
        if (options_.show_indices) {
            out << "[" << i << "] ";
        }
        printFunction(functions[i], out);
        out << "\n";
    }

    out << "}";
}

const char* VVMPrinter::kindToString(VVMModuleKind kind) noexcept {
    switch (kind) {
        case VVMModuleKind::Invalid: return "Invalid";
        case VVMModuleKind::Library: return "Library";
        case VVMModuleKind::Executable: return "Executable";
        case VVMModuleKind::Stdlib: return "Stdlib";
        case VVMModuleKind::Internal: return "Internal";
        default: return "Unknown";
    }
}

const char* VVMPrinter::kindToString(VVMFunctionKind kind) noexcept {
    switch (kind) {
        case VVMFunctionKind::Invalid: return "Invalid";
        case VVMFunctionKind::User: return "User";
        case VVMFunctionKind::Extern: return "Extern";
        case VVMFunctionKind::Intrinsic: return "Intrinsic";
        case VVMFunctionKind::EntryPoint: return "EntryPoint";
        default: return "Unknown";
    }
}

const char* VVMPrinter::kindToString(VVMTypeKind kind) noexcept {
    switch (kind) {
        case VVMTypeKind::Invalid: return "Invalid";
        case VVMTypeKind::Void: return "Void";
        case VVMTypeKind::Bool: return "Bool";
        case VVMTypeKind::I8: return "I8";
        case VVMTypeKind::I16: return "I16";
        case VVMTypeKind::I32: return "I32";
        case VVMTypeKind::I64: return "I64";
        case VVMTypeKind::U8: return "U8";
        case VVMTypeKind::U16: return "U16";
        case VVMTypeKind::U32: return "U32";
        case VVMTypeKind::U64: return "U64";
        case VVMTypeKind::F32: return "F32";
        case VVMTypeKind::F64: return "F64";
        case VVMTypeKind::Str: return "Str";
        case VVMTypeKind::Pointer: return "Pointer";
        case VVMTypeKind::Array: return "Array";
        case VVMTypeKind::Function: return "Function";
        case VVMTypeKind::Struct: return "Struct";
        case VVMTypeKind::Enum: return "Enum";
        case VVMTypeKind::Named: return "Named";
        default: return "Unknown";
    }
}

const char* VVMPrinter::kindToString(VVMValueKind kind) noexcept {
    switch (kind) {
        case VVMValueKind::Invalid: return "Invalid";
        case VVMValueKind::Void: return "Void";
        case VVMValueKind::Bool: return "Bool";
        case VVMValueKind::I8: return "I8";
        case VVMValueKind::I16: return "I16";
        case VVMValueKind::I32: return "I32";
        case VVMValueKind::I64: return "I64";
        case VVMValueKind::U8: return "U8";
        case VVMValueKind::U16: return "U16";
        case VVMValueKind::U32: return "U32";
        case VVMValueKind::U64: return "U64";
        case VVMValueKind::F32: return "F32";
        case VVMValueKind::F64: return "F64";
        case VVMValueKind::StringRef: return "StringRef";
        case VVMValueKind::ObjectRef: return "ObjectRef";
        case VVMValueKind::FunctionRef: return "FunctionRef";
        case VVMValueKind::TypeRef: return "TypeRef";
        case VVMValueKind::NullRef: return "NullRef";
        default: return "Unknown";
    }
}

const char* VVMPrinter::kindToString(VVMConstantKind kind) noexcept {
    switch (kind) {
        case VVMConstantKind::Invalid: return "Invalid";
        case VVMConstantKind::Bool: return "Bool";
        case VVMConstantKind::I32: return "I32";
        case VVMConstantKind::I64: return "I64";
        case VVMConstantKind::U32: return "U32";
        case VVMConstantKind::U64: return "U64";
        case VVMConstantKind::F32: return "F32";
        case VVMConstantKind::F64: return "F64";
        case VVMConstantKind::String: return "String";
        case VVMConstantKind::TypeRef: return "TypeRef";
        case VVMConstantKind::FunctionRef: return "FunctionRef";
        case VVMConstantKind::Null: return "Null";
        default: return "Unknown";
    }
}

const char* VVMPrinter::kindToString(VVMImportKind kind) noexcept {
    switch (kind) {
        case VVMImportKind::Invalid: return "Invalid";
        case VVMImportKind::Function: return "Function";
        case VVMImportKind::Global: return "Global";
        case VVMImportKind::Type: return "Type";
        case VVMImportKind::Module: return "Module";
        default: return "Unknown";
    }
}

const char* VVMPrinter::kindToString(VVMExportKind kind) noexcept {
    switch (kind) {
        case VVMExportKind::Invalid: return "Invalid";
        case VVMExportKind::Function: return "Function";
        case VVMExportKind::Global: return "Global";
        case VVMExportKind::Type: return "Type";
        case VVMExportKind::Module: return "Module";
        default: return "Unknown";
    }
}

void VVMPrinter::indent(std::ostream& out, std::size_t level) {
    for (std::size_t i = 0; i < level; ++i) {
        out << "    ";
    }
}

} /* namespace vvm */
} /* namespace veyra */