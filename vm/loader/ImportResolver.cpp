/*
 * Veyra Virtual Machine
 * ImportResolver.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/ModuleLoader.h"
#include "veyravm/ModuleImage.h"
#include "veyravm/VMContext.h"
#include "veyravm/NativeBridge.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMImportTable.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static bool importHasUsableModuleName(
    const vvm::VVMImportEntry& import_entry) {
    return !import_entry.module_name.empty();
}

static bool importHasUsableSymbolName(
    const vvm::VVMImportEntry& import_entry) {
    return !import_entry.symbol_name.empty();
}

static bool importLooksWellFormed(
    const vvm::VVMImportEntry& import_entry) {
    return importHasUsableModuleName(import_entry) &&
           importHasUsableSymbolName(import_entry);
}

static bool isSelfImport(
    const ModuleImage& requester,
    const vvm::VVMImportEntry& import_entry) {
    return !requester.getName().empty() &&
           requester.getName() == import_entry.module_name;
}

static ModuleImage* findImportedModule(
    ModuleLoader& loader,
    const ModuleImage& requester,
    const vvm::VVMImportEntry& import_entry) {
    if (!importLooksWellFormed(import_entry)) {
        return nullptr;
    }

    if (isSelfImport(requester, import_entry)) {
        return const_cast<ModuleImage*>(&requester);
    }

    return loader.findModuleByName(import_entry.module_name);
}

static bool moduleExportsSymbol(
    const ModuleImage& imported_module,
    const vvm::VVMImportEntry& import_entry,
    std::size_t* out_export_index = nullptr) {
    if (!imported_module.hasModule()) {
        return false;
    }

    const auto& exports = imported_module.module().exports();
    for (std::size_t i = 0; i < exports.size(); ++i) {
        const auto& export_entry = exports[i];
        if (export_entry.name == import_entry.symbol_name) {
            if (out_export_index != nullptr) {
                *out_export_index = i;
            }
            return true;
        }
    }

    return false;
}

static bool nativeBridgeCanResolve(
    const NativeBridge* bridge,
    const vvm::VVMImportEntry& import_entry) {
    if (bridge == nullptr) {
        return false;
    }

    return bridge->findBinding(
               import_entry.module_name,
               import_entry.symbol_name) != nullptr;
}

static bool resolveImportEntry(
    ModuleLoader& loader,
    ModuleImage& requester,
    const vvm::VVMImportEntry& import_entry) {
    ModuleImage* imported_module = nullptr;
    std::size_t export_index = static_cast<std::size_t>(-1);

    if (!importLooksWellFormed(import_entry)) {
        return false;
    }

    imported_module = findImportedModule(loader, requester, import_entry);
    if (imported_module != nullptr) {
        if (moduleExportsSymbol(*imported_module, import_entry, &export_index)) {
            (void)export_index;
            return true;
        }
    }

    if (nativeBridgeCanResolve(
            loader.getContext() != nullptr ? loader.getContext()->getNativeBridge()
                                           : nullptr,
            import_entry)) {
        return true;
    }

    return false;
}

static bool resolveAllImportsForModule(
    ModuleLoader& loader,
    ModuleImage& requester) {
    bool all_resolved = true;

    if (!requester.hasModule()) {
        return false;
    }

    const auto& imports = requester.module().imports();
    for (const auto& import_entry : imports) {
        if (!resolveImportEntry(loader, requester, import_entry)) {
            all_resolved = false;
            break;
        }
    }

    if (all_resolved) {
        requester.addFlag(ModuleImageFlag::ImportsResolved);
    } else {
        requester.clearFlag(ModuleImageFlag::ImportsResolved);
    }

    return all_resolved;
}

static bool resolveAllLoadedModules(ModuleLoader& loader) {
    bool all_ok = true;

    for (auto& module_ptr : loader.modules()) {
        if (module_ptr == nullptr) {
            all_ok = false;
            continue;
        }

        if (!resolveAllImportsForModule(loader, *module_ptr)) {
            all_ok = false;
        }
    }

    return all_ok;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by loader-side pipeline                      */
/* ========================================================================= */

/*
 * These helpers are intentionally kept in this translation unit because the
 * current tree places ImportResolver.cpp under vm/loader/ without a matching
 * public header. They are designed to be called from future loader pipeline
 * code or inlined into ModuleLoader.cpp if desired.
 */

bool vmResolveImportsForModule(
    ModuleLoader& loader,
    ModuleImage& requester) {
    return resolveAllImportsForModule(loader, requester);
}

bool vmResolveImportsForAllLoadedModules(
    ModuleLoader& loader) {
    return resolveAllLoadedModules(loader);
}

} /* namespace vm */
} /* namespace veyra */