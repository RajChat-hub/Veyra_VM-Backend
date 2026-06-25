#ifndef VEYRA_INTEROP_HOSTBINDING_H
#define VEYRA_INTEROP_HOSTBINDING_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Interop/ForeignFunction.h"
#include "veyra/Interop/ForeignTypes.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace interop {

/* ========================================================================= */
/* Host Binding Kinds                                                        */
/* ========================================================================= */

enum class HostBindingKind : std::uint8_t {
    Invalid = 0,
    Function,
    Global,
    Type,
    Service
};

/* ========================================================================= */
/* Host Binding Flags                                                        */
/* ========================================================================= */

enum class HostBindingFlag : std::uint32_t {
    None            = 0,
    Required        = 1u << 0u,
    Lazy            = 1u << 1u,
    ThreadSafe      = 1u << 2u,
    Pure            = 1u << 3u,
    Initialized     = 1u << 4u
};

inline constexpr HostBindingFlag operator|(
    HostBindingFlag lhs,
    HostBindingFlag rhs) noexcept {
    return static_cast<HostBindingFlag>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs));
}

inline constexpr HostBindingFlag operator&(
    HostBindingFlag lhs,
    HostBindingFlag rhs) noexcept {
    return static_cast<HostBindingFlag>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs));
}

inline constexpr HostBindingFlag& operator|=(
    HostBindingFlag& lhs,
    HostBindingFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

/* ========================================================================= */
/* Host Binding Entry                                                        */
/* ========================================================================= */

struct HostBindingEntry {
    HostBindingKind kind;
    std::string module_name;
    std::string symbol_name;

    std::uint64_t address_or_handle;
    std::uint32_t type_index;
    std::uint32_t flags;

    HostBindingEntry() noexcept
        : kind(HostBindingKind::Invalid),
          module_name(),
          symbol_name(),
          address_or_handle(0),
          type_index(0),
          flags(static_cast<std::uint32_t>(HostBindingFlag::None)) {}

    bool hasFlag(HostBindingFlag flag) const noexcept {
        return (flags & static_cast<std::uint32_t>(flag)) != 0;
    }

    void addFlag(HostBindingFlag flag) noexcept {
        flags |= static_cast<std::uint32_t>(flag);
    }

    void clearFlag(HostBindingFlag flag) noexcept {
        flags &= ~static_cast<std::uint32_t>(flag);
    }

    bool isWellFormed() const noexcept {
        return kind != HostBindingKind::Invalid &&
               !module_name.empty() &&
               !symbol_name.empty();
    }
};

/* ========================================================================= */
/* Host Binding Table                                                        */
/* ========================================================================= */

class HostBindingTable {
public:
    static constexpr std::size_t kInvalidIndex =
        static_cast<std::size_t>(-1);

    HostBindingTable();

    std::vector<HostBindingEntry>& entries() noexcept;
    const std::vector<HostBindingEntry>& entries() const noexcept;

    std::size_t add(const HostBindingEntry& entry);
    std::size_t add(HostBindingEntry&& entry);

    std::size_t addFunctionBinding(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t address,
        std::uint32_t type_index = 0);

    std::size_t addGlobalBinding(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t address,
        std::uint32_t type_index = 0);

    std::size_t addServiceBinding(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t handle,
        std::uint32_t type_index = 0);

    HostBindingEntry* get(std::size_t index) noexcept;
    const HostBindingEntry* get(std::size_t index) const noexcept;

    HostBindingEntry* find(
        const std::string& module_name,
        const std::string& symbol_name) noexcept;

    const HostBindingEntry* find(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    std::size_t findIndex(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    void clear() noexcept;

    bool isWellFormed() const noexcept;

private:
    std::vector<HostBindingEntry> entries_;
};

/* ========================================================================= */
/* Host Binding Context                                                      */
/* ========================================================================= */

class HostBindingContext {
public:
    HostBindingContext();

    HostBindingTable& table() noexcept;
    const HostBindingTable& table() const noexcept;

    void clear() noexcept;

    bool hasBinding(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    HostBindingEntry* resolve(
        const std::string& module_name,
        const std::string& symbol_name) noexcept;

    const HostBindingEntry* resolve(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    bool isWellFormed() const noexcept;

private:
    HostBindingTable table_;
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(HostBindingKind kind) noexcept;
bool isWellFormed(const HostBindingEntry& entry) noexcept;

} /* namespace interop */
} /* namespace veyra */

#endif /* VEYRA_INTEROP_HOSTBINDING_H */