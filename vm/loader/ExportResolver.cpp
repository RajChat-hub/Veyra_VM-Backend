/*
 * Veyra Virtual Machine
 * ExportResolver.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/ModuleLoader.h"
#include "veyravm/ModuleImage.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMExportTable.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static bool exportHasUsableName(
    const vvm::VVMExportEntry& export_entry) {
    return !export_entry.name.empty();
}

static bool exportLooksWellFormed(
    const vvm::VVMExportEntry& export_entry) {
    return exportHasUsableName(export_entry);
}

static bool moduleImageCanExport(
    const ModuleImage& module_image) {
    return module_image.hasModule() &&
           !module_image.getName().empty();
}

static const vvm::VVMExportEntry* findExportInModule(
    const ModuleImage& module_image,
    const std::string& export_name,
    std::size_t* out_export_index = nullptr) {
    if (!moduleImageCanExport(module_image) || export_name.empty()) {
        return nullptr;
    }

    const auto& exports = module_image.module().exports();
    for (std::size_t i = 0; i < exports.size(); ++i) {
        const auto& export_entry = exports[i];
        if (!exportLooksWellFormed(export_entry)) {
            continue;
        }

        if (export_entry.name == export_name) {
            if (out_export_index != nullptr) {
                *out_export_index = i;
            }
            return &export_entry;
        }
    }

    return nullptr;
}

static const vvm::VVMExportEntry* findExportInNamedModule(
    const ModuleLoader& loader,
    const std::string& module_name,
    const std::string& export_name,
    const ModuleImage** out_module_image = nullptr,
    std::size_t* out_export_index = nullptr) {
    const ModuleImage* module_image = nullptr;

    if (module_name.empty() || export_name.empty()) {
        return nullptr;
    }

    module_image = loader.findModuleByName(module_name);
    if (module_image == nullptr) {
        return nullptr;
    }

    const vvm::VVMExportEntry* entry =
        findExportInModule(*module_image, export_name, out_export_index);

    if (entry != nullptr && out_module_image != nullptr) {
        *out_module_image = module_image;
    }

    return entry;
}

static const vvm::VVMExportEntry* findUniqueExportAcrossModules(
    const ModuleLoader& loader,
    const std::string& export_name,
    const ModuleImage** out_module_image = nullptr,
    std::size_t* out_module_index = nullptr,
    std::size_t* out_export_index = nullptr) {
    const vvm::VVMExportEntry* found_entry = nullptr;
    const ModuleImage* found_module = nullptr;
    std::size_t found_module_index = ModuleImage::kInvalidIndex;
    std::size_t found_export_index = static_cast<std::size_t>(-1);

    if (export_name.empty()) {
        return nullptr;
    }

    const auto& modules = loader.modules();
    for (std::size_t module_index = 0; module_index < modules.size(); ++module_index) {
        const ModuleImage* module_image = modules[module_index].get();
        if (module_image == nullptr) {
            continue;
        }

        std::size_t current_export_index = static_cast<std::size_t>(-1);
        const vvm::VVMExportEntry* current_entry =
            findExportInModule(*module_image, export_name, &current_export_index);

        if (current_entry == nullptr) {
            continue;
        }

        /*
         * Ambiguous export names across multiple modules are treated as
         * unresolved by this coarse resolver.
         */
        if (found_entry != nullptr) {
            return nullptr;
        }

        found_entry = current_entry;
        found_module = module_image;
        found_module_index = module_index;
        found_export_index = current_export_index;
    }

    if (found_entry != nullptr) {
        if (out_module_image != nullptr) {
            *out_module_image = found_module;
        }
        if (out_module_index != nullptr) {
            *out_module_index = found_module_index;
        }
        if (out_export_index != nullptr) {
            *out_export_index = found_export_index;
        }
    }

    return found_entry;
}

static bool hasDuplicateExportNamesWithinModule(
    const ModuleImage& module_image) {
    if (!module_image.hasModule()) {
        return false;
    }

    const auto& exports = module_image.module().exports();
    for (std::size_t i = 0; i < exports.size(); ++i) {
        if (!exportLooksWellFormed(exports[i])) {
            continue;
        }

        for (std::size_t j = i + 1; j < exports.size(); ++j) {
            if (!exportLooksWellFormed(exports[j])) {
                continue;
            }

            if (exports[i].name == exports[j].name) {
                return true;
            }
        }
    }

    return false;
}

static bool exportsAreConsistent(
    const ModuleImage& module_image) {
    if (!moduleImageCanExport(module_image)) {
        return false;
    }

    if (hasDuplicateExportNamesWithinModule(module_image)) {
        return false;
    }

    const auto& exports = module_image.module().exports();
    for (const auto& export_entry : exports) {
        if (!exportLooksWellFormed(export_entry)) {
            return false;
        }
    }

    return true;
}

static bool validateAllLoadedModuleExports(
    const ModuleLoader& loader) {
    for (const auto& module_ptr : loader.modules()) {
        if (module_ptr == nullptr) {
            return false;
        }

        if (!exportsAreConsistent(*module_ptr)) {
            return false;
        }
    }

    return true;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by loader-side pipeline                      */
/* ========================================================================= */

/*
 * These helpers are intentionally kept in this translation unit because the
 * current tree places ExportResolver.cpp under vm/loader/ without a matching
 * public header. They are designed to be called from future loader pipeline
 * code or folded into higher-level loader orchestration.
 */

const vvm::VVMExportEntry* vmFindExportInModule(
    const ModuleImage& module_image,
    const std::string& export_name,
    std::size_t* out_export_index) {
    return findExportInModule(module_image, export_name, out_export_index);
}

const vvm::VVMExportEntry* vmFindExportInNamedModule(
    const ModuleLoader& loader,
    const std::string& module_name,
    const std::string& export_name,
    const ModuleImage** out_module_image,
    std::size_t* out_export_index) {
    return findExportInNamedModule(
        loader,
        module_name,
        export_name,
        out_module_image,
        out_export_index);
}

const vvm::VVMExportEntry* vmFindUniqueExportAcrossModules(
    const ModuleLoader& loader,
    const std::string& export_name,
    const ModuleImage** out_module_image,
    std::size_t* out_module_index,
    std::size_t* out_export_index) {
    return findUniqueExportAcrossModules(
        loader,
        export_name,
        out_module_image,
        out_module_index,
        out_export_index);
}

bool vmValidateModuleExports(
    const ModuleImage& module_image) {
    return exportsAreConsistent(module_image);
}

bool vmValidateAllLoadedModuleExports(
    const ModuleLoader& loader) {
    return validateAllLoadedModuleExports(loader);
}

} /* namespace vm */
} /* namespace veyra */