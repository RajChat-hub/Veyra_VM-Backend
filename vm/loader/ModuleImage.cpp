#include "veyravm/ModuleImage.h"

#include <utility>

namespace veyra {
namespace vm {

/* ========================================================================= */
/* ModuleImage                                                               */
/* ========================================================================= */

ModuleImage::ModuleImage() noexcept
    : name_(),
      source_path_(),
      flags_(static_cast<std::uint32_t>(ModuleImageFlag::None)),
      buffer_(),
      module_(),
      has_module_(false),
      sections_(),
      module_id_(kInvalidIndex) {}

ModuleImage::ModuleImage(std::string module_name)
    : name_(std::move(module_name)),
      source_path_(),
      flags_(static_cast<std::uint32_t>(ModuleImageFlag::None)),
      buffer_(),
      module_(),
      has_module_(false),
      sections_(),
      module_id_(kInvalidIndex) {}

const std::string& ModuleImage::getName() const noexcept {
    return name_;
}

void ModuleImage::setName(const std::string& module_name) {
    name_ = module_name;
}

void ModuleImage::setName(std::string&& module_name) {
    name_ = std::move(module_name);
}

const std::string& ModuleImage::getSourcePath() const noexcept {
    return source_path_;
}

void ModuleImage::setSourcePath(const std::string& source_path) {
    source_path_ = source_path;
}

void ModuleImage::setSourcePath(std::string&& source_path) {
    source_path_ = std::move(source_path);
}

std::uint32_t ModuleImage::getFlagsRaw() const noexcept {
    return flags_;
}

void ModuleImage::setFlags(std::uint32_t flags) noexcept {
    flags_ = flags;
}

bool ModuleImage::hasFlag(ModuleImageFlag flag) const noexcept {
    return (flags_ & static_cast<std::uint32_t>(flag)) != 0u;
}

void ModuleImage::addFlag(ModuleImageFlag flag) noexcept {
    flags_ |= static_cast<std::uint32_t>(flag);
}

void ModuleImage::clearFlag(ModuleImageFlag flag) noexcept {
    flags_ &= ~static_cast<std::uint32_t>(flag);
}

std::vector<std::uint8_t>& ModuleImage::buffer() noexcept {
    return buffer_;
}

const std::vector<std::uint8_t>& ModuleImage::buffer() const noexcept {
    return buffer_;
}

void ModuleImage::setBuffer(const std::vector<std::uint8_t>& input_buffer) {
    buffer_ = input_buffer;
}

void ModuleImage::setBuffer(std::vector<std::uint8_t>&& input_buffer) {
    buffer_ = std::move(input_buffer);
}

void ModuleImage::clearBuffer() noexcept {
    buffer_.clear();
}

vvm::VVMModule& ModuleImage::module() noexcept {
    return module_;
}

const vvm::VVMModule& ModuleImage::module() const noexcept {
    return module_;
}

void ModuleImage::setModule(const vvm::VVMModule& module) {
    module_ = module;
    has_module_ = true;
}

void ModuleImage::setModule(vvm::VVMModule&& module) noexcept {
    module_ = std::move(module);
    has_module_ = true;
}

bool ModuleImage::hasModule() const noexcept {
    return has_module_;
}

void ModuleImage::clearModule() noexcept {
    module_ = vvm::VVMModule();
    has_module_ = false;
}

std::vector<ModuleImageSectionInfo>& ModuleImage::sections() noexcept {
    return sections_;
}

const std::vector<ModuleImageSectionInfo>& ModuleImage::sections() const noexcept {
    return sections_;
}

std::size_t ModuleImage::addSection(const ModuleImageSectionInfo& section) {
    sections_.push_back(section);
    return sections_.size() - 1u;
}

std::size_t ModuleImage::addSection(ModuleImageSectionInfo&& section) {
    sections_.push_back(std::move(section));
    return sections_.size() - 1u;
}

void ModuleImage::clearSections() noexcept {
    sections_.clear();
}

std::size_t ModuleImage::getModuleId() const noexcept {
    return module_id_;
}

void ModuleImage::setModuleId(std::size_t module_id) noexcept {
    module_id_ = module_id;
}

std::size_t ModuleImage::functionCount() const noexcept {
    if (!has_module_) {
        return 0u;
    }

    return module_.functions().size();
}

std::size_t ModuleImage::typeCount() const noexcept {
    if (!has_module_) {
        return 0u;
    }

    return module_.types().size();
}

std::size_t ModuleImage::importCount() const noexcept {
    if (!has_module_) {
        return 0u;
    }

    return module_.imports().size();
}

std::size_t ModuleImage::exportCount() const noexcept {
    if (!has_module_) {
        return 0u;
    }

    return module_.exports().size();
}

bool ModuleImage::empty() const noexcept {
    return name_.empty() &&
           source_path_.empty() &&
           buffer_.empty() &&
           !has_module_ &&
           sections_.empty();
}

bool ModuleImage::isLoaded() const noexcept {
    return has_module_ || !buffer_.empty();
}

bool ModuleImage::isWellFormed() const noexcept {
    if (has_module_ && name_.empty()) {
        return false;
    }

    for (const ModuleImageSectionInfo& section : sections_) {
        if (section.name.empty()) {
            return false;
        }

        if (section.offset + section.size < section.offset) {
            return false;
        }

        if (!buffer_.empty() && section.offset + section.size > buffer_.size()) {
            return false;
        }
    }

    return true;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(ModuleImageStatus status) noexcept {
    switch (status) {
        case ModuleImageStatus::Ok:
            return "ok";
        case ModuleImageStatus::InvalidArgument:
            return "invalid-argument";
        case ModuleImageStatus::InvalidState:
            return "invalid-state";
        case ModuleImageStatus::InvalidModule:
            return "invalid-module";
        case ModuleImageStatus::InvalidBytecode:
            return "invalid-bytecode";
        case ModuleImageStatus::NotLoaded:
            return "not-loaded";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */