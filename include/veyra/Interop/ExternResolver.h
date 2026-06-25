#ifndef VEYRA_INTEROP_EXTERNRESOLVER_H
#define VEYRA_INTEROP_EXTERNRESOLVER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace interop {

enum class ExternResolverStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    InvalidModule,
    SymbolNotFound,
    TypeMismatch,
    DuplicateBinding,
    UnsupportedExtern
};

enum class ExternSymbolKind : std::uint8_t {
    Invalid = 0,
    Function,
    Global,
    Type,
    Module
};

enum class ExternBindingKind : std::uint8_t {
    Invalid = 0,
    NativeFunction,
    NativeGlobal,
    HostService
};

struct ExternSymbolRef {
    std::string module_name;
    std::string symbol_name;
    ExternSymbolKind symbol_kind;
    std::uint32_t type_index;
    std::size_t import_index;

    ExternSymbolRef() noexcept
        : module_name(),
          symbol_name(),
          symbol_kind(ExternSymbolKind::Invalid),
          type_index(0),
          import_index(static_cast<std::size_t>(-1)) {}
};

struct ExternBinding {
    ExternBindingKind binding_kind;
    std::string module_name;
    std::string symbol_name;
    std::uint64_t address_or_handle;
    std::uint32_t type_index;
    bool required;
    bool resolved;

    ExternBinding() noexcept
        : binding_kind(ExternBindingKind::Invalid),
          module_name(),
          symbol_name(),
          address_or_handle(0),
          type_index(0),
          required(true),
          resolved(false) {}
};

struct ExternResolverOptions {
    bool require_all_symbols;
    bool validate_type_indices;
    bool allow_duplicate_symbol_names_across_modules;
    bool allow_untyped_bindings;

    ExternResolverOptions() noexcept
        : require_all_symbols(true),
          validate_type_indices(true),
          allow_duplicate_symbol_names_across_modules(true),
          allow_untyped_bindings(false) {}
};

struct ExternResolverResult {
    ExternResolverStatus status;
    std::string message;
    std::size_t resolved_count;
    std::size_t unresolved_count;

    ExternResolverResult() noexcept
        : status(ExternResolverStatus::Ok),
          message(),
          resolved_count(0),
          unresolved_count(0) {}

    bool ok() const noexcept {
        return status == ExternResolverStatus::Ok;
    }
};

class ExternResolver {
public:
    ExternResolver();
    explicit ExternResolver(ExternResolverOptions options) noexcept;

    const ExternResolverOptions& getOptions() const noexcept;
    void setOptions(const ExternResolverOptions& options) noexcept;

    void clear() noexcept;

    std::vector<ExternBinding>& bindings() noexcept;
    const std::vector<ExternBinding>& bindings() const noexcept;

    std::size_t addBinding(const ExternBinding& binding);
    std::size_t addBinding(ExternBinding&& binding);

    std::size_t addNativeFunctionBinding(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t address,
        std::uint32_t type_index = 0);

    std::size_t addNativeGlobalBinding(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t address,
        std::uint32_t type_index = 0);

    std::size_t addHostServiceBinding(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t handle,
        std::uint32_t type_index = 0);

    ExternResolverResult resolveModuleImports(
        const vvm::VVMModule& module,
        std::vector<ExternSymbolRef>& out_resolved_symbols) const;

    ExternResolverResult resolveSingleImport(
        const vvm::VVMModule& module,
        std::size_t import_index,
        ExternSymbolRef& out_symbol) const;

    const ExternBinding* findBinding(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    ExternBinding* findBinding(
        const std::string& module_name,
        const std::string& symbol_name) noexcept;

    std::size_t findBindingIndex(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    bool isWellFormed() const noexcept;

private:
    ExternResolverOptions options_;
    std::vector<ExternBinding> bindings_;

    static ExternResolverResult makeError(
        ExternResolverStatus status,
        const std::string& message) noexcept;

    bool matchesBinding(
        const vvm::VVMImportEntry& import_entry,
        const ExternBinding& binding) const noexcept;

    bool isBindingCompatible(
        const vvm::VVMModule& module,
        const vvm::VVMImportEntry& import_entry,
        const ExternBinding& binding) const noexcept;
};

} /* namespace interop */
} /* namespace veyra */

#endif /* VEYRA_INTEROP_EXTERNRESOLVER_H */