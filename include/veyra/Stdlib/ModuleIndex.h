#ifndef VEYRA_STDLIB_MODULEINDEX_H
#define VEYRA_STDLIB_MODULEINDEX_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace stdlib {

enum class StdlibModuleKind : std::uint8_t {
    Invalid = 0,
    Core,
    Sys,
    Collections,
    Runtime,
    Internal
};

enum class StdlibModuleFlag : std::uint32_t {
    None            = 0,
    Required        = 1u << 0u,
    ImplicitImport  = 1u << 1u,
    InternalOnly    = 1u << 2u,
    RuntimeBound    = 1u << 3u,
    Verified        = 1u << 4u
};

inline constexpr StdlibModuleFlag operator|(
    StdlibModuleFlag lhs,
    StdlibModuleFlag rhs) noexcept {
    return static_cast<StdlibModuleFlag>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs));
}

inline constexpr StdlibModuleFlag operator&(
    StdlibModuleFlag lhs,
    StdlibModuleFlag rhs) noexcept {
    return static_cast<StdlibModuleFlag>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs));
}

inline constexpr StdlibModuleFlag& operator|=(
    StdlibModuleFlag& lhs,
    StdlibModuleFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct StdlibModuleVersion {
    std::uint16_t major;
    std::uint16_t minor;
    std::uint16_t patch;

    constexpr StdlibModuleVersion() noexcept
        : major(0),
          minor(1),
          patch(0) {}

    constexpr StdlibModuleVersion(
        std::uint16_t module_major,
        std::uint16_t module_minor,
        std::uint16_t module_patch) noexcept
        : major(module_major),
          minor(module_minor),
          patch(module_patch) {}
};

struct StdlibModuleEntry {
    std::string name;
    std::string path;
    StdlibModuleKind kind;
    StdlibModuleVersion version;
    std::uint32_t flags;

    StdlibModuleEntry() noexcept
        : name(),
          path(),
          kind(StdlibModuleKind::Invalid),
          version(),
          flags(static_cast<std::uint32_t>(StdlibModuleFlag::None)) {}

    StdlibModuleEntry(
        std::string module_name,
        std::string module_path,
        StdlibModuleKind module_kind) noexcept
        : name(std::move(module_name)),
          path(std::move(module_path)),
          kind(module_kind),
          version(),
          flags(static_cast<std::uint32_t>(StdlibModuleFlag::None)) {}

    bool hasFlag(StdlibModuleFlag flag) const noexcept {
        return (flags & static_cast<std::uint32_t>(flag)) != 0;
    }

    void addFlag(StdlibModuleFlag flag) noexcept {
        flags |= static_cast<std::uint32_t>(flag);
    }

    void clearFlag(StdlibModuleFlag flag) noexcept {
        flags &= ~static_cast<std::uint32_t>(flag);
    }

    bool isWellFormed() const noexcept {
        return kind != StdlibModuleKind::Invalid &&
               !name.empty() &&
               !path.empty();
    }
};

class ModuleIndex {
public:
    static constexpr std::size_t kInvalidIndex =
        static_cast<std::size_t>(-1);

    ModuleIndex();

    std::vector<StdlibModuleEntry>& entries() noexcept;
    const std::vector<StdlibModuleEntry>& entries() const noexcept;

    std::size_t add(const StdlibModuleEntry& entry);
    std::size_t add(StdlibModuleEntry&& entry);

    std::size_t addCoreModule(
        const std::string& name,
        const std::string& path);

    std::size_t addSysModule(
        const std::string& name,
        const std::string& path);

    std::size_t addCollectionsModule(
        const std::string& name,
        const std::string& path);

    std::size_t addRuntimeModule(
        const std::string& name,
        const std::string& path);

    std::size_t addInternalModule(
        const std::string& name,
        const std::string& path);

    StdlibModuleEntry* get(std::size_t index) noexcept;
    const StdlibModuleEntry* get(std::size_t index) const noexcept;

    StdlibModuleEntry* findByName(const std::string& name) noexcept;
    const StdlibModuleEntry* findByName(const std::string& name) const noexcept;

    StdlibModuleEntry* findByPath(const std::string& path) noexcept;
    const StdlibModuleEntry* findByPath(const std::string& path) const noexcept;

    std::size_t findIndexByName(const std::string& name) const noexcept;
    std::size_t findIndexByPath(const std::string& path) const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    void clear() noexcept;

    bool isWellFormed() const noexcept;

private:
    std::vector<StdlibModuleEntry> entries_;
};

const char* toString(StdlibModuleKind kind) noexcept;

} /* namespace stdlib */
} /* namespace veyra */

#endif /* VEYRA_STDLIB_MODULEINDEX_H */