#ifndef VEYRAVM_MODULELOADER_H
#define VEYRAVM_MODULELOADER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/ModuleImage.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

class VMContext;

enum class ModuleLoaderStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    NotInitialized,
    AlreadyLoaded,
    NotFound,
    ReadFailure,
    ParseFailure,
    VerificationFailed,
    ImportResolutionFailed,
    DuplicateModuleName,
    UnsupportedFormat
};

struct ModuleLoaderOptions {
    bool verify_on_load;
    bool resolve_imports_on_load;
    bool allow_duplicate_names;
    bool preserve_input_buffer;
    bool load_debug_sections;
    bool strict_format_validation;

    ModuleLoaderOptions() noexcept
        : verify_on_load(true),
          resolve_imports_on_load(true),
          allow_duplicate_names(false),
          preserve_input_buffer(false),
          load_debug_sections(true),
          strict_format_validation(true) {}
};

struct ModuleLoaderResult {
    ModuleLoaderStatus status;
    std::string message;
    std::size_t module_index;

    ModuleLoaderResult() noexcept
        : status(ModuleLoaderStatus::Ok),
          message(),
          module_index(static_cast<std::size_t>(-1)) {}

    bool ok() const noexcept {
        return status == ModuleLoaderStatus::Ok;
    }
};

class ModuleLoader {
public:
    ModuleLoader() noexcept;
    explicit ModuleLoader(ModuleLoaderOptions options) noexcept;

    const ModuleLoaderOptions& getOptions() const noexcept;
    void setOptions(const ModuleLoaderOptions& options) noexcept;

    VMContext* getContext() noexcept;
    const VMContext* getContext() const noexcept;
    void setContext(VMContext* context) noexcept;

    std::vector<std::unique_ptr<ModuleImage>>& modules() noexcept;
    const std::vector<std::unique_ptr<ModuleImage>>& modules() const noexcept;

    std::size_t moduleCount() const noexcept;
    bool empty() const noexcept;

    ModuleImage* getModule(std::size_t index) noexcept;
    const ModuleImage* getModule(std::size_t index) const noexcept;

    ModuleImage* findModuleByName(const std::string& module_name) noexcept;
    const ModuleImage* findModuleByName(const std::string& module_name) const noexcept;

    std::size_t findModuleIndexByName(const std::string& module_name) const noexcept;

    ModuleLoaderResult loadFromFile(const std::string& file_path);
    ModuleLoaderResult loadFromBuffer(
        const std::vector<std::uint8_t>& buffer,
        const std::string& logical_name = std::string());

    ModuleLoaderResult registerModule(std::unique_ptr<ModuleImage> module_image);

    ModuleLoaderResult unloadByIndex(std::size_t index);
    ModuleLoaderResult unloadByName(const std::string& module_name);

    void clear() noexcept;

    bool isWellFormed() const noexcept;

private:
    ModuleLoaderOptions options_;
    VMContext* context_;
    std::vector<std::unique_ptr<ModuleImage>> modules_;

    static ModuleLoaderResult makeError(
        ModuleLoaderStatus status,
        const std::string& message) noexcept;
};

constexpr bool isValidModuleLoaderStatus(ModuleLoaderStatus status) noexcept {
    switch (status) {
        case ModuleLoaderStatus::Ok:
        case ModuleLoaderStatus::InvalidArgument:
        case ModuleLoaderStatus::InvalidState:
        case ModuleLoaderStatus::NotInitialized:
        case ModuleLoaderStatus::AlreadyLoaded:
        case ModuleLoaderStatus::NotFound:
        case ModuleLoaderStatus::ReadFailure:
        case ModuleLoaderStatus::ParseFailure:
        case ModuleLoaderStatus::VerificationFailed:
        case ModuleLoaderStatus::ImportResolutionFailed:
        case ModuleLoaderStatus::DuplicateModuleName:
        case ModuleLoaderStatus::UnsupportedFormat:
            return true;
        default:
            return false;
    }
}

const char* toString(ModuleLoaderStatus status) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_MODULELOADER_H */