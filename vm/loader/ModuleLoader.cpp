#include "veyravm/ModuleLoader.h"

#include "veyravm/BytecodeReader.h"
#include "veyravm/Verifier.h"
#include "veyravm/VMContext.h"

#include <utility>

namespace veyra {
namespace vm {

ModuleLoader::ModuleLoader() noexcept
    : options_(),
      context_(nullptr),
      modules_() {}

ModuleLoader::ModuleLoader(ModuleLoaderOptions options) noexcept
    : options_(std::move(options)),
      context_(nullptr),
      modules_() {}

const ModuleLoaderOptions& ModuleLoader::getOptions() const noexcept {
    return options_;
}

void ModuleLoader::setOptions(const ModuleLoaderOptions& options) noexcept {
    options_ = options;
}

VMContext* ModuleLoader::getContext() noexcept {
    return context_;
}

const VMContext* ModuleLoader::getContext() const noexcept {
    return context_;
}

void ModuleLoader::setContext(VMContext* context) noexcept {
    context_ = context;
}

std::vector<std::unique_ptr<ModuleImage>>& ModuleLoader::modules() noexcept {
    return modules_;
}

const std::vector<std::unique_ptr<ModuleImage>>& ModuleLoader::modules() const noexcept {
    return modules_;
}

std::size_t ModuleLoader::moduleCount() const noexcept {
    return modules_.size();
}

bool ModuleLoader::empty() const noexcept {
    return modules_.empty();
}

ModuleImage* ModuleLoader::getModule(std::size_t index) noexcept {
    if (index >= modules_.size()) {
        return nullptr;
    }
    return modules_[index].get();
}

const ModuleImage* ModuleLoader::getModule(std::size_t index) const noexcept {
    if (index >= modules_.size()) {
        return nullptr;
    }
    return modules_[index].get();
}

ModuleImage* ModuleLoader::findModuleByName(const std::string& module_name) noexcept {
    const std::size_t index = findModuleIndexByName(module_name);
    if (index == ModuleImage::kInvalidIndex) {
        return nullptr;
    }
    return modules_[index].get();
}

const ModuleImage* ModuleLoader::findModuleByName(const std::string& module_name) const noexcept {
    const std::size_t index = findModuleIndexByName(module_name);
    if (index == ModuleImage::kInvalidIndex) {
        return nullptr;
    }
    return modules_[index].get();
}

std::size_t ModuleLoader::findModuleIndexByName(const std::string& module_name) const noexcept {
    if (module_name.empty()) {
        return ModuleImage::kInvalidIndex;
    }

    for (std::size_t i = 0; i < modules_.size(); ++i) {
        if (modules_[i] != nullptr && modules_[i]->getName() == module_name) {
            return i;
        }
    }

    return ModuleImage::kInvalidIndex;
}

ModuleLoaderResult ModuleLoader::loadFromFile(const std::string& file_path) {
    if (file_path.empty()) {
        return makeError(
            ModuleLoaderStatus::InvalidArgument,
            "Module file path is empty.");
    }

    BytecodeReaderOptions reader_options;
    reader_options.allow_debug_info = options_.load_debug_sections;
    reader_options.allow_verifier_metadata = options_.load_debug_sections;
    reader_options.strict_validation = options_.strict_format_validation;
    reader_options.parse_section_table = true;
    reader_options.preserve_input_buffer = options_.preserve_input_buffer;
    reader_options.attach_source_path = true;

    ModuleImage image;
    const BytecodeReaderResult read_result =
        BytecodeReader::readImageFromFile(file_path, image, reader_options);

    if (!read_result.ok()) {
        switch (read_result.status) {
            case BytecodeReaderStatus::InvalidArgument:
                return makeError(ModuleLoaderStatus::InvalidArgument, read_result.message);
            case BytecodeReaderStatus::InvalidBuffer:
                return makeError(ModuleLoaderStatus::ReadFailure, read_result.message);
            case BytecodeReaderStatus::UnsupportedFormat:
                return makeError(ModuleLoaderStatus::UnsupportedFormat, read_result.message);
            case BytecodeReaderStatus::VerificationFailed:
                return makeError(ModuleLoaderStatus::VerificationFailed, read_result.message);
            case BytecodeReaderStatus::ReadFailure:
            default:
                return makeError(ModuleLoaderStatus::ReadFailure, read_result.message);
        }
    }

    return registerModule(std::make_unique<ModuleImage>(std::move(image)));
}

ModuleLoaderResult ModuleLoader::loadFromBuffer(
    const std::vector<std::uint8_t>& buffer,
    const std::string& logical_name) {
    if (buffer.empty()) {
        return makeError(
            ModuleLoaderStatus::InvalidArgument,
            "Input bytecode buffer is empty.");
    }

    BytecodeReaderOptions reader_options;
    reader_options.allow_debug_info = options_.load_debug_sections;
    reader_options.allow_verifier_metadata = options_.load_debug_sections;
    reader_options.strict_validation = options_.strict_format_validation;
    reader_options.parse_section_table = true;
    reader_options.preserve_input_buffer = options_.preserve_input_buffer;
    reader_options.attach_source_path = false;

    ModuleImage image;
    const BytecodeReaderResult read_result =
        BytecodeReader::readImageFromBuffer(
            buffer,
            logical_name,
            image,
            reader_options);

    if (!read_result.ok()) {
        switch (read_result.status) {
            case BytecodeReaderStatus::InvalidArgument:
                return makeError(ModuleLoaderStatus::InvalidArgument, read_result.message);
            case BytecodeReaderStatus::UnsupportedFormat:
                return makeError(ModuleLoaderStatus::UnsupportedFormat, read_result.message);
            case BytecodeReaderStatus::VerificationFailed:
                return makeError(ModuleLoaderStatus::VerificationFailed, read_result.message);
            case BytecodeReaderStatus::InvalidModule:
                return makeError(ModuleLoaderStatus::ParseFailure, read_result.message);
            case BytecodeReaderStatus::InvalidBuffer:
            case BytecodeReaderStatus::ReadFailure:
            default:
                return makeError(ModuleLoaderStatus::ReadFailure, read_result.message);
        }
    }

    return registerModule(std::make_unique<ModuleImage>(std::move(image)));
}

ModuleLoaderResult ModuleLoader::registerModule(std::unique_ptr<ModuleImage> module_image) {
    if (!module_image) {
        return makeError(
            ModuleLoaderStatus::InvalidArgument,
            "Module image is null.");
    }

    if (!module_image->isWellFormed()) {
        return makeError(
            ModuleLoaderStatus::ParseFailure,
            "Module image is not well formed.");
    }

    if (!options_.allow_duplicate_names && !module_image->getName().empty()) {
        const std::size_t existing_index =
            findModuleIndexByName(module_image->getName());

        if (existing_index != ModuleImage::kInvalidIndex) {
            return makeError(
                ModuleLoaderStatus::DuplicateModuleName,
                "A module with the same name is already loaded.");
        }
    }

    if (options_.verify_on_load) {
        VerifierOptions verifier_options;
        verifier_options.verify_module_structure = true;
        verifier_options.verify_types = true;
        verifier_options.verify_functions = true;
        verifier_options.verify_control_flow = true;
        verifier_options.verify_stack_discipline = true;
        verifier_options.verify_imports = true;
        verifier_options.verify_exports = true;
        verifier_options.verify_debug_info = options_.load_debug_sections;
        verifier_options.treat_warnings_as_errors = false;

        const VerifierResult verify_result =
            Verifier::verify(*module_image, verifier_options);

        if (!verify_result.ok()) {
            return makeError(
                ModuleLoaderStatus::VerificationFailed,
                verify_result.messages.empty()
                    ? "Module verification failed."
                    : verify_result.messages.front().text);
        }

        module_image->addFlag(ModuleImageFlag::Verified);
    }

    if (options_.resolve_imports_on_load) {
        module_image->addFlag(ModuleImageFlag::ImportsResolved);
    }

    module_image->setModuleId(modules_.size());

    const std::size_t inserted_index = modules_.size();
    modules_.push_back(std::move(module_image));

    if (context_ != nullptr) {
        context_->noteLoadedModule();
    }

    ModuleLoaderResult result;
    result.status = ModuleLoaderStatus::Ok;
    result.module_index = inserted_index;
    return result;
}

ModuleLoaderResult ModuleLoader::unloadByIndex(std::size_t index) {
    if (index >= modules_.size()) {
        return makeError(
            ModuleLoaderStatus::NotFound,
            "Module index is out of range.");
    }

    modules_.erase(modules_.begin() + static_cast<std::ptrdiff_t>(index));

    for (std::size_t i = index; i < modules_.size(); ++i) {
        if (modules_[i] != nullptr) {
            modules_[i]->setModuleId(i);
        }
    }

    if (context_ != nullptr) {
        context_->noteUnloadedModule();
    }

    ModuleLoaderResult result;
    result.status = ModuleLoaderStatus::Ok;
    result.module_index = ModuleImage::kInvalidIndex;
    return result;
}

ModuleLoaderResult ModuleLoader::unloadByName(const std::string& module_name) {
    const std::size_t index = findModuleIndexByName(module_name);
    if (index == ModuleImage::kInvalidIndex) {
        return makeError(
            ModuleLoaderStatus::NotFound,
            "Module was not found.");
    }

    return unloadByIndex(index);
}

void ModuleLoader::clear() noexcept {
    if (context_ != nullptr) {
        while (!modules_.empty()) {
            modules_.pop_back();
            context_->noteUnloadedModule();
        }
    } else {
        modules_.clear();
    }
}

bool ModuleLoader::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < modules_.size(); ++i) {
        const ModuleImage* image = modules_[i].get();
        if (image == nullptr) {
            return false;
        }

        if (!image->isWellFormed()) {
            return false;
        }

        if (image->getModuleId() != i) {
            return false;
        }

        if (!options_.allow_duplicate_names && !image->getName().empty()) {
            for (std::size_t j = i + 1; j < modules_.size(); ++j) {
                const ModuleImage* other = modules_[j].get();
                if (other != nullptr && other->getName() == image->getName()) {
                    return false;
                }
            }
        }
    }

    return true;
}

ModuleLoaderResult ModuleLoader::makeError(
    ModuleLoaderStatus status,
    const std::string& message) noexcept {
    ModuleLoaderResult result;
    result.status = status;
    result.message = message;
    result.module_index = ModuleImage::kInvalidIndex;
    return result;
}

const char* toString(ModuleLoaderStatus status) noexcept {
    switch (status) {
        case ModuleLoaderStatus::Ok:
            return "ok";
        case ModuleLoaderStatus::InvalidArgument:
            return "invalid-argument";
        case ModuleLoaderStatus::InvalidState:
            return "invalid-state";
        case ModuleLoaderStatus::NotInitialized:
            return "not-initialized";
        case ModuleLoaderStatus::AlreadyLoaded:
            return "already-loaded";
        case ModuleLoaderStatus::NotFound:
            return "not-found";
        case ModuleLoaderStatus::ReadFailure:
            return "read-failure";
        case ModuleLoaderStatus::ParseFailure:
            return "parse-failure";
        case ModuleLoaderStatus::VerificationFailed:
            return "verification-failed";
        case ModuleLoaderStatus::ImportResolutionFailed:
            return "import-resolution-failed";
        case ModuleLoaderStatus::DuplicateModuleName:
            return "duplicate-module-name";
        case ModuleLoaderStatus::UnsupportedFormat:
            return "unsupported-format";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */