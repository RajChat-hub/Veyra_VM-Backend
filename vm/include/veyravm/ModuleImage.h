#ifndef VEYRAVM_MODULEIMAGE_H
#define VEYRAVM_MODULEIMAGE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

enum class ModuleImageStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    InvalidModule,
    InvalidBytecode,
    NotLoaded
};

enum class ModuleImageFlag : std::uint32_t {
    None                = 0,
    LoadedFromFile      = 1u << 0u,
    LoadedFromMemory    = 1u << 1u,
    Verified            = 1u << 2u,
    ImportsResolved     = 1u << 3u,
    ReadOnlyBuffer      = 1u << 4u,
    HasDebugInfo        = 1u << 5u
};

inline constexpr ModuleImageFlag operator|(
    ModuleImageFlag lhs,
    ModuleImageFlag rhs) noexcept {
    return static_cast<ModuleImageFlag>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ModuleImageFlag operator&(
    ModuleImageFlag lhs,
    ModuleImageFlag rhs) noexcept {
    return static_cast<ModuleImageFlag>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ModuleImageFlag& operator|=(
    ModuleImageFlag& lhs,
    ModuleImageFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct ModuleImageSectionInfo {
    std::string name;
    std::size_t offset;
    std::size_t size;

    ModuleImageSectionInfo() noexcept
        : name(),
          offset(0),
          size(0) {}
};

class ModuleImage {
public:
    static constexpr std::size_t kInvalidIndex =
        static_cast<std::size_t>(-1);

    ModuleImage() noexcept;
    explicit ModuleImage(std::string module_name);

    const std::string& getName() const noexcept;
    void setName(const std::string& module_name);
    void setName(std::string&& module_name);

    const std::string& getSourcePath() const noexcept;
    void setSourcePath(const std::string& source_path);
    void setSourcePath(std::string&& source_path);

    std::uint32_t getFlagsRaw() const noexcept;
    void setFlags(std::uint32_t flags) noexcept;
    bool hasFlag(ModuleImageFlag flag) const noexcept;
    void addFlag(ModuleImageFlag flag) noexcept;
    void clearFlag(ModuleImageFlag flag) noexcept;

    std::vector<std::uint8_t>& buffer() noexcept;
    const std::vector<std::uint8_t>& buffer() const noexcept;

    void setBuffer(const std::vector<std::uint8_t>& input_buffer);
    void setBuffer(std::vector<std::uint8_t>&& input_buffer);
    void clearBuffer() noexcept;

    vvm::VVMModule& module() noexcept;
    const vvm::VVMModule& module() const noexcept;

    void setModule(const vvm::VVMModule& module);
    void setModule(vvm::VVMModule&& module) noexcept;
    bool hasModule() const noexcept;
    void clearModule() noexcept;

    std::vector<ModuleImageSectionInfo>& sections() noexcept;
    const std::vector<ModuleImageSectionInfo>& sections() const noexcept;

    std::size_t addSection(const ModuleImageSectionInfo& section);
    std::size_t addSection(ModuleImageSectionInfo&& section);
    void clearSections() noexcept;

    std::size_t getModuleId() const noexcept;
    void setModuleId(std::size_t module_id) noexcept;

    std::size_t functionCount() const noexcept;
    std::size_t typeCount() const noexcept;
    std::size_t importCount() const noexcept;
    std::size_t exportCount() const noexcept;

    bool empty() const noexcept;
    bool isLoaded() const noexcept;
    bool isWellFormed() const noexcept;

private:
    std::string name_;
    std::string source_path_;
    std::uint32_t flags_;
    std::vector<std::uint8_t> buffer_;
    vvm::VVMModule module_;
    bool has_module_;
    std::vector<ModuleImageSectionInfo> sections_;
    std::size_t module_id_;
};

constexpr bool isValidModuleImageStatus(ModuleImageStatus status) noexcept {
    switch (status) {
        case ModuleImageStatus::Ok:
        case ModuleImageStatus::InvalidArgument:
        case ModuleImageStatus::InvalidState:
        case ModuleImageStatus::InvalidModule:
        case ModuleImageStatus::InvalidBytecode:
        case ModuleImageStatus::NotLoaded:
            return true;
        default:
            return false;
    }
}

const char* toString(ModuleImageStatus status) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_MODULEIMAGE_H */