#include "veyra/Interop/ExternResolver.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <utility>

namespace veyra {
namespace interop {

ExternResolver::ExternResolver()
    : options_(),
      bindings_() {}

ExternResolver::ExternResolver(ExternResolverOptions options) noexcept
    : options_(options),
      bindings_() {}

const ExternResolverOptions& ExternResolver::getOptions() const noexcept {
    return options_;
}

void ExternResolver::setOptions(const ExternResolverOptions& options) noexcept {
    options_ = options;
}

void ExternResolver::clear() noexcept {
    bindings_.clear();
}

std::vector<ExternBinding>& ExternResolver::bindings() noexcept {
    return bindings_;
}

const std::vector<ExternBinding>& ExternResolver::bindings() const noexcept {
    return bindings_;
}

std::size_t ExternResolver::addBinding(const ExternBinding& binding) {
    bindings_.push_back(binding);
    return bindings_.size() - 1u;
}

std::size_t ExternResolver::addBinding(ExternBinding&& binding) {
    bindings_.push_back(std::move(binding));
    return bindings_.size() - 1u;
}

std::size_t ExternResolver::addNativeFunctionBinding(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t address,
    std::uint32_t type_index) {
    ExternBinding binding;
    binding.binding_kind = ExternBindingKind::NativeFunction;
    binding.module_name = module_name;
    binding.symbol_name = symbol_name;
    binding.address_or_handle = address;
    binding.type_index = type_index;
    binding.required = true;
    binding.resolved = false;
    return addBinding(std::move(binding));
}

std::size_t ExternResolver::addNativeGlobalBinding(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t address,
    std::uint32_t type_index) {
    ExternBinding binding;
    binding.binding_kind = ExternBindingKind::NativeGlobal;
    binding.module_name = module_name;
    binding.symbol_name = symbol_name;
    binding.address_or_handle = address;
    binding.type_index = type_index;
    binding.required = true;
    binding.resolved = false;
    return addBinding(std::move(binding));
}

std::size_t ExternResolver::addHostServiceBinding(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t handle,
    std::uint32_t type_index) {
    ExternBinding binding;
    binding.binding_kind = ExternBindingKind::HostService;
    binding.module_name = module_name;
    binding.symbol_name = symbol_name;
    binding.address_or_handle = handle;
    binding.type_index = type_index;
    binding.required = true;
    binding.resolved = false;
    return addBinding(std::move(binding));
}

ExternResolverResult ExternResolver::resolveModuleImports(
    const vvm::VVMModule& module,
    std::vector<ExternSymbolRef>& out_resolved_symbols) const {
    out_resolved_symbols.clear();

    if (!module.isWellFormed()) {
        return makeError(
            ExternResolverStatus::InvalidModule,
            "Module is not well formed");
    }

    const std::vector<vvm::VVMImportEntry>& imports = module.imports().entries();
    std::size_t resolved_count = 0;
    std::size_t unresolved_count = 0;

    for (std::size_t i = 0; i < imports.size(); ++i) {
        ExternSymbolRef symbol;
        ExternResolverResult single = resolveSingleImport(module, i, symbol);
        if (single.ok()) {
            out_resolved_symbols.push_back(std::move(symbol));
            ++resolved_count;
        } else {
            ++unresolved_count;
            if (options_.require_all_symbols) {
                ExternResolverResult result = single;
                result.resolved_count = resolved_count;
                result.unresolved_count = unresolved_count;
                return result;
            }
        }
    }

    ExternResolverResult result;
    result.status = ExternResolverStatus::Ok;
    result.resolved_count = resolved_count;
    result.unresolved_count = unresolved_count;
    if (unresolved_count != 0 && !options_.require_all_symbols) {
        result.message = "One or more extern imports were not resolved";
    }
    return result;
}

ExternResolverResult ExternResolver::resolveSingleImport(
    const vvm::VVMModule& module,
    std::size_t import_index,
    ExternSymbolRef& out_symbol) const {
    out_symbol = ExternSymbolRef{};

    if (!module.isWellFormed()) {
        return makeError(
            ExternResolverStatus::InvalidModule,
            "Module is not well formed");
    }

    const std::vector<vvm::VVMImportEntry>& imports = module.imports().entries();
    if (import_index >= imports.size()) {
        return makeError(
            ExternResolverStatus::InvalidArgument,
            "Import index is out of range");
    }

    const vvm::VVMImportEntry& import_entry = imports[import_index];

    const ExternBinding* binding =
        findBinding(import_entry.module_name, import_entry.symbol_name);
    if (binding == nullptr) {
        return makeError(
            ExternResolverStatus::SymbolNotFound,
            "Extern symbol not found: " +
                import_entry.module_name + "::" + import_entry.symbol_name);
    }

    if (!isBindingCompatible(module, import_entry, *binding)) {
        return makeError(
            ExternResolverStatus::TypeMismatch,
            "Extern binding is incompatible with import: " +
                import_entry.module_name + "::" + import_entry.symbol_name);
    }

    out_symbol.module_name = import_entry.module_name;
    out_symbol.symbol_name = import_entry.symbol_name;
    out_symbol.type_index = import_entry.type_index;
    out_symbol.import_index = import_index;

    switch (import_entry.kind) {
        case vvm::VVMImportKind::Function:
            out_symbol.symbol_kind = ExternSymbolKind::Function;
            break;
        case vvm::VVMImportKind::Global:
            out_symbol.symbol_kind = ExternSymbolKind::Global;
            break;
        case vvm::VVMImportKind::Type:
            out_symbol.symbol_kind = ExternSymbolKind::Type;
            break;
        case vvm::VVMImportKind::Module:
            out_symbol.symbol_kind = ExternSymbolKind::Module;
            break;
        case vvm::VVMImportKind::Invalid:
        default:
            return makeError(
                ExternResolverStatus::UnsupportedExtern,
                "Unsupported or invalid import kind");
    }

    ExternResolverResult result;
    result.status = ExternResolverStatus::Ok;
    result.resolved_count = 1;
    result.unresolved_count = 0;
    return result;
}

const ExternBinding* ExternResolver::findBinding(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    const std::size_t index = findBindingIndex(module_name, symbol_name);
    if (index == static_cast<std::size_t>(-1)) {
        return nullptr;
    }
    return &bindings_[index];
}

ExternBinding* ExternResolver::findBinding(
    const std::string& module_name,
    const std::string& symbol_name) noexcept {
    const std::size_t index = findBindingIndex(module_name, symbol_name);
    if (index == static_cast<std::size_t>(-1)) {
        return nullptr;
    }
    return &bindings_[index];
}

std::size_t ExternResolver::findBindingIndex(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    for (std::size_t i = 0; i < bindings_.size(); ++i) {
        if (bindings_[i].module_name == module_name &&
            bindings_[i].symbol_name == symbol_name) {
            return i;
        }
    }
    return static_cast<std::size_t>(-1);
}

bool ExternResolver::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < bindings_.size(); ++i) {
        const ExternBinding& binding = bindings_[i];

        if (binding.binding_kind == ExternBindingKind::Invalid) {
            return false;
        }
        if (binding.module_name.empty() || binding.symbol_name.empty()) {
            return false;
        }

        if (!options_.allow_duplicate_symbol_names_across_modules) {
            for (std::size_t j = i + 1; j < bindings_.size(); ++j) {
                if (bindings_[i].symbol_name == bindings_[j].symbol_name) {
                    return false;
                }
            }
        }

        for (std::size_t j = i + 1; j < bindings_.size(); ++j) {
            if (bindings_[i].module_name == bindings_[j].module_name &&
                bindings_[i].symbol_name == bindings_[j].symbol_name) {
                return false;
            }
        }
    }

    return true;
}

ExternResolverResult ExternResolver::makeError(
    ExternResolverStatus status,
    const std::string& message) noexcept {
    ExternResolverResult result;
    result.status = status;
    result.message = message;
    result.resolved_count = 0;
    result.unresolved_count = 0;
    return result;
}

bool ExternResolver::matchesBinding(
    const vvm::VVMImportEntry& import_entry,
    const ExternBinding& binding) const noexcept {
    if (import_entry.module_name != binding.module_name ||
        import_entry.symbol_name != binding.symbol_name) {
        return false;
    }

    switch (import_entry.kind) {
        case vvm::VVMImportKind::Function:
            return binding.binding_kind == ExternBindingKind::NativeFunction ||
                   binding.binding_kind == ExternBindingKind::HostService;

        case vvm::VVMImportKind::Global:
            return binding.binding_kind == ExternBindingKind::NativeGlobal;

        case vvm::VVMImportKind::Type:
        case vvm::VVMImportKind::Module:
            return binding.binding_kind == ExternBindingKind::HostService;

        case vvm::VVMImportKind::Invalid:
        default:
            return false;
    }
}

bool ExternResolver::isBindingCompatible(
    const vvm::VVMModule& module,
    const vvm::VVMImportEntry& import_entry,
    const ExternBinding& binding) const noexcept {
    (void)module;

    if (!matchesBinding(import_entry, binding)) {
        return false;
    }

    if (!options_.allow_untyped_bindings &&
        binding.type_index == 0 &&
        import_entry.type_index != 0) {
        return false;
    }

    if (options_.validate_type_indices) {
        if (import_entry.type_index != 0 &&
            import_entry.type_index >= module.types().size()) {
            return false;
        }

        if (binding.type_index != 0 &&
            binding.type_index >= module.types().size()) {
            return false;
        }

        if (import_entry.type_index != 0 &&
            binding.type_index != 0 &&
            import_entry.type_index != binding.type_index) {
            return false;
        }
    }

    return true;
}

} /* namespace interop */
} /* namespace veyra */