#ifndef VEYRA_VVM_VVMIMPORTTABLE_H
#define VEYRA_VVM_VVMIMPORTTABLE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMImportKind : std::uint8_t {
    Invalid = 0,
    Function,
    Global,
    Type,
    Module
};

enum class VVMImportFlag : std::uint32_t {
    None        = 0,
    Required    = 1u << 0u,
    Weak        = 1u << 1u,
    Verified    = 1u << 2u
};

inline constexpr VVMImportFlag operator|(VVMImportFlag lhs, VVMImportFlag rhs) noexcept {
    return static_cast<VVMImportFlag>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMImportFlag operator&(VVMImportFlag lhs, VVMImportFlag rhs) noexcept {
    return static_cast<VVMImportFlag>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMImportFlag& operator|=(VVMImportFlag& lhs, VVMImportFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct VVMImportEntry {
    std::string module_name;
    std::string symbol_name;
    VVMImportKind kind;
    std::uint32_t type_index;
    std::uint32_t flags;

    VVMImportEntry()
        : module_name(),
          symbol_name(),
          kind(VVMImportKind::Invalid),
          type_index(0),
          flags(static_cast<std::uint32_t>(VVMImportFlag::None)) {}

    VVMImportEntry(
        std::string module,
        std::string symbol,
        VVMImportKind import_kind,
        std::uint32_t imported_type_index = 0)
        : module_name(std::move(module)),
          symbol_name(std::move(symbol)),
          kind(import_kind),
          type_index(imported_type_index),
          flags(static_cast<std::uint32_t>(VVMImportFlag::None)) {}

    bool hasFlag(VVMImportFlag flag) const noexcept {
        return (flags & static_cast<std::uint32_t>(flag)) != 0;
    }

    void addFlag(VVMImportFlag flag) noexcept {
        flags |= static_cast<std::uint32_t>(flag);
    }

    void clearFlag(VVMImportFlag flag) noexcept {
        flags &= ~static_cast<std::uint32_t>(flag);
    }

    bool isWellFormed() const noexcept {
        return kind != VVMImportKind::Invalid &&
               !module_name.empty() &&
               !symbol_name.empty();
    }
};

class VVMImportTable {
public:
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    VVMImportTable();

    std::vector<VVMImportEntry>& entries() noexcept;
    const std::vector<VVMImportEntry>& entries() const noexcept;

    std::size_t add(const VVMImportEntry& entry);
    std::size_t add(VVMImportEntry&& entry);

    std::size_t addFunctionImport(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint32_t type_index = 0);

    std::size_t addGlobalImport(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint32_t type_index = 0);

    std::size_t addTypeImport(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint32_t type_index = 0);

    std::size_t addModuleImport(
        const std::string& module_name,
        const std::string& symbol_name = "");

    VVMImportEntry* get(std::size_t index) noexcept;
    const VVMImportEntry* get(std::size_t index) const noexcept;

    VVMImportEntry* find(
        const std::string& module_name,
        const std::string& symbol_name,
        VVMImportKind kind) noexcept;

    const VVMImportEntry* find(
        const std::string& module_name,
        const std::string& symbol_name,
        VVMImportKind kind) const noexcept;

    std::size_t findIndex(
        const std::string& module_name,
        const std::string& symbol_name,
        VVMImportKind kind) const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    void clear() noexcept;
    bool isWellFormed() const noexcept;

private:
    std::vector<VVMImportEntry> entries_;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMIMPORTTABLE_H */