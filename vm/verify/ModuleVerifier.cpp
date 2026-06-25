/*
 * Veyra Virtual Machine
 * ModuleVerifier.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/Verifier.h"
#include "veyravm/ModuleImage.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMType.h"
#include "veyra/VVM/VVMImportTable.h"
#include "veyra/VVM/VVMExportTable.h"
#include "veyra/VVM/VVMConstPool.h"

#include <cstddef>
#include <cstdint>
#include <string>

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

static bool verifyModuleIdentity(
    const ModuleImage& module_image,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    bool ok = true;

    if (!module_image.isLoaded()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleImage,
            "Module image is not loaded.",
            module_id);
        return false;
    }

    if (!module_image.hasModule()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleImage,
            "Module image does not contain a decoded VVM module.",
            module_id);
        return false;
    }

    if (module_image.getName().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::InvalidModuleName,
            "Module image does not have a logical module name.",
            module_id);
    }

    if (!module_image.isWellFormed()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::NotWellFormed,
            "Module image failed structural well-formedness checks.",
            module_id);
        ok = false;
    }

    if (!module_image.buffer().empty() && module_image.sections().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::MalformedMetadata,
            "Raw module buffer exists but section descriptors are missing.",
            module_id);
    }

    return ok;
}

static bool verifyModuleTables(
    const ModuleImage& module_image,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    const auto& module = module_image.module();
    bool ok = true;

    if (module.types().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::InvalidTypeTable,
            "Module type table is empty.",
            module_id);
    }

    if (module.functions().empty()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidFunctionTable,
            "Module function table is empty.",
            module_id);
        ok = false;
    }

    /*
     * Import/export tables may be empty for self-contained modules,
     * so they are only checked for internal consistency elsewhere.
     */

    return ok;
}

static bool verifyConstantPool(
    const ModuleImage& module_image,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    const auto& const_entries = module_image.module().constPool().entries();
    bool ok = true;

    for (std::size_t i = 0; i < const_entries.size(); ++i) {
        const auto& entry = const_entries[i];

        if (!entry.isValid()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidConstPool,
                "Constant pool entry is invalid.",
                module_id,
                i);
            ok = false;
        }

        if (entry.hasTypeIndex() &&
            entry.type_index >= module_image.module().types().size()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidTypeIndex,
                "Constant pool entry references an out-of-range type index.",
                module_id,
                i);
            ok = false;
        }
    }

    return ok;
}

static bool verifyImportTable(
    const ModuleImage& module_image,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    const auto& imports = module_image.module().imports();
    const auto& types = module_image.module().types();
    bool ok = true;

    for (std::size_t i = 0; i < imports.size(); ++i) {
        const auto& import_entry = imports[i];

        if (import_entry.module_name.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidImportBinding,
                "Import entry is missing module name.",
                module_id,
                i);
            ok = false;
        }

        if (import_entry.symbol_name.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidImportBinding,
                "Import entry is missing symbol name.",
                module_id,
                i);
            ok = false;
        }

        if (!types.empty() && import_entry.type_index >= types.size()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidTypeIndex,
                "Import entry references an out-of-range type index.",
                module_id,
                i);
            ok = false;
        }

        for (std::size_t j = i + 1; j < imports.size(); ++j) {
            if (!import_entry.module_name.empty() &&
                !import_entry.symbol_name.empty() &&
                imports[j].module_name == import_entry.module_name &&
                imports[j].symbol_name == import_entry.symbol_name) {
                addMessage(
                    result,
                    VerifierSeverity::Warning,
                    VerifierCode::DuplicateImportName,
                    "Duplicate import binding detected.",
                    module_id,
                    i);
                break;
            }
        }
    }

    return ok;
}

static bool verifyExportTable(
    const ModuleImage& module_image,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    const auto& exports = module_image.module().exports();
    const auto& functions = module_image.module().functions();
    bool ok = true;

    for (std::size_t i = 0; i < exports.size(); ++i) {
        const auto& export_entry = exports[i];

        if (export_entry.name.empty()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidExportBinding,
                "Export entry is missing symbol name.",
                module_id,
                i);
            ok = false;
        }

        if (!functions.empty() &&
            export_entry.function_index >= functions.size()) {
            addMessage(
                result,
                VerifierSeverity::Error,
                VerifierCode::InvalidFunctionIndex,
                "Export entry references an out-of-range function index.",
                module_id,
                i);
            ok = false;
        }

        for (std::size_t j = i + 1; j < exports.size(); ++j) {
            if (!export_entry.name.empty() &&
                exports[j].name == export_entry.name) {
                addMessage(
                    result,
                    VerifierSeverity::Warning,
                    VerifierCode::DuplicateExportName,
                    "Duplicate export name detected.",
                    module_id,
                    i);
                break;
            }
        }
    }

    return ok;
}

static bool verifyEntryPointShape(
    const ModuleImage& module_image,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    const auto& functions = module_image.module().functions();

    bool found_main = false;
    bool found_start = false;

    for (std::size_t i = 0; i < functions.size(); ++i) {
        const auto& function = functions[i];

        if (function.name == "main") {
            found_main = true;
        } else if (function.name == "_start") {
            found_start = true;
        }
    }

    if (!found_main && !found_start) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::MissingEntryFunction,
            "Module has no obvious entry function (main or _start).",
            module_id);
        return false;
    }

    return true;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by verification pipeline                     */
/* ========================================================================= */

/*
 * This translation unit provides higher-level whole-module checks that
 * complement the focused verifier sources such as TypeVerifier.cpp and
 * ControlFlowVerifier.cpp.
 */

bool vmVerifyModuleStructure(
    const ModuleImage& module_image,
    VerifierResult& result) {
    bool ok = true;

    if (!verifyModuleIdentity(module_image, result)) {
        ok = false;
    }

    if (!module_image.hasModule()) {
        return false;
    }

    if (!verifyModuleTables(module_image, result)) {
        ok = false;
    }

    if (!verifyConstantPool(module_image, result)) {
        ok = false;
    }

    if (!verifyImportTable(module_image, result)) {
        ok = false;
    }

    if (!verifyExportTable(module_image, result)) {
        ok = false;
    }

    if (!verifyEntryPointShape(module_image, result)) {
        /*
         * Missing entry point is warning-level by policy, so do not force ok=false.
         */
    }

    return ok;
}

bool vmVerifyModuleHeader(
    const ModuleImage& module_image,
    VerifierResult& result) {
    const std::size_t module_id = module_image.getModuleId();
    bool ok = true;

    if (!module_image.isLoaded()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleHeader,
            "Module header cannot be validated because the image is not loaded.",
            module_id);
        return false;
    }

    if (module_image.buffer().empty() && !module_image.hasModule()) {
        addMessage(
            result,
            VerifierSeverity::Error,
            VerifierCode::InvalidModuleHeader,
            "Module image has neither raw bytecode nor decoded module state.",
            module_id);
        ok = false;
    }

    if (!module_image.getSourcePath().empty() && module_image.getName().empty()) {
        addMessage(
            result,
            VerifierSeverity::Warning,
            VerifierCode::InvalidModuleName,
            "Module has a source path but no logical module name.",
            module_id);
    }

    return ok;
}

bool vmVerifyFullModuleImage(
    const ModuleImage& module_image,
    VerifierResult& result) {
    bool ok = true;

    if (!vmVerifyModuleHeader(module_image, result)) {
        ok = false;
    }

    if (!vmVerifyModuleStructure(module_image, result)) {
        ok = false;
    }

    return ok;
}

} /* namespace vm */
} /* namespace veyra */