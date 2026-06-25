#ifndef VEYRA_VVM_VVMEXPORTTABLE_H
#define VEYRA_VVM_VVMEXPORTTABLE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMExportKind : std::uint8_t {
    Invalid = 0,
    Function,
    Global,
    Type,
    Module
};

enum class VVMExportFlag : std::uint32_t {
    None        = 0,
    Public      = 1u << 0u,
    ReExported  = 1u << 1u,
    Verified    = 1u << 2u
};

inline constexpr VVMExportFlag operator|(VVMExportFlag lhs, VVMExportFlag rhs) noexcept {
    return static_cast<VVMExportFlag>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMExportFlag operator&(VVMExportFlag lhs, VVMExportFlag rhs) noexcept {
    return static_cast<VVMExportFlag>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMExportFlag& operator|=(VVMExportFlag& lhs, VVMExportFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct VVMExportEntry {
    std::string symbol_name;
    VVMExportKind kind;
    std::uint32_t target_index;
    std::uint32_t type_index;
    std::uint32_t flags;

    VVMExportEntry()
        : symbol_name(),
          kind(VVMExportKind::Invalid),
          target_index(0),
          type_index(0),
          flags(static_cast<std::uint32_t>(VVMExportFlag::None)) {}

    VVMExportEntry(
        std::string symbol,
        VVMExportKind export_kind,
        std::uint32_t exported_target_index,
        std::uint32_t exported_type_index = 0)
        : symbol_name(std::move(symbol)),
          kind(export_kind),
          target_index(exported_target_index),
          type_index(exported_type_index),
          flags(static_cast<std::uint32_t>(VVMExportFlag::None)) {}

    bool hasFlag(VVMExportFlag flag) const noexcept {
        return (flags & static_cast<std::uint32_t>(flag)) != 0;
    }

    void addFlag(VVMExportFlag flag) noexcept {
        flags |= static_cast<std::uint32_t>(flag);
    }

    void clearFlag(VVMExportFlag flag) noexcept {
        flags &= ~static_cast<std::uint32_t>(flag);
    }

    bool isWellFormed() const noexcept {
        return kind != VVMExportKind::Invalid &&
               !symbol_name.empty();
    }
};

class VVMExportTable {
public:
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    VVMExportTable();

    std::vector<VVMExportEntry>& entries() noexcept;
    const std::vector<VVMExportEntry>& entries() const noexcept;

    std::size_t add(const VVMExportEntry& entry);
    std::size_t add(VVMExportEntry&& entry);

    std::size_t addFunctionExport(
        const std::string& symbol_name,
        std::uint32_t function_index,
        std::uint32_t type_index = 0);

    std::size_t addGlobalExport(
        const std::string& symbol_name,
        std::uint32_t global_index,
        std::uint32_t type_index = 0);

    std::size_t addTypeExport(
        const std::string& symbol_name,
        std::uint32_t type_index);

    std::size_t addModuleExport(
        const std::string& symbol_name,
        std::uint32_t module_index = 0);

    VVMExportEntry* get(std::size_t index) noexcept;
    const VVMExportEntry* get(std::size_t index) const noexcept;

    VVMExportEntry* find(
        const std::string& symbol_name,
        VVMExportKind kind) noexcept;

    const VVMExportEntry* find(
        const std::string& symbol_name,
        VVMExportKind kind) const noexcept;

    std::size_t findIndex(
        const std::string& symbol_name,
        VVMExportKind kind) const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    void clear() noexcept;
    bool isWellFormed() const noexcept;

private:
    std::vector<VVMExportEntry> entries_;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMEXPORTTABLE_H */