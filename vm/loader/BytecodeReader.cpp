#include "veyravm/BytecodeReader.h"

#include <fstream>
#include <iterator>
#include <utility>

namespace veyra {
namespace vm {

BytecodeReader::BytecodeReader()
    : options_() {}

BytecodeReader::BytecodeReader(BytecodeReaderOptions options) noexcept
    : options_(std::move(options)) {}

const BytecodeReaderOptions& BytecodeReader::getOptions() const noexcept {
    return options_;
}

void BytecodeReader::setOptions(const BytecodeReaderOptions& options) noexcept {
    options_ = options;
}

BytecodeReaderResult BytecodeReader::readModuleFromBuffer(
    const std::vector<std::uint8_t>& input_buffer,
    ModuleImage& out_image) const {
    return readModuleFromBuffer(input_buffer, std::string(), out_image);
}

BytecodeReaderResult BytecodeReader::readModuleFromBuffer(
    const std::vector<std::uint8_t>& input_buffer,
    const std::string& logical_name,
    ModuleImage& out_image) const {
    return readImageFromBuffer(input_buffer, logical_name, out_image, options_);
}

BytecodeReaderResult BytecodeReader::readModuleFromFile(
    const std::string& file_path,
    ModuleImage& out_image) const {
    return readImageFromFile(file_path, out_image, options_);
}

BytecodeReaderResult BytecodeReader::readImageFromBuffer(
    const std::vector<std::uint8_t>& input_buffer,
    ModuleImage& out_image,
    const BytecodeReaderOptions& options) {
    return readImageFromBuffer(input_buffer, std::string(), out_image, options);
}

BytecodeReaderResult BytecodeReader::readImageFromBuffer(
    const std::vector<std::uint8_t>& input_buffer,
    const std::string& logical_name,
    ModuleImage& out_image,
    const BytecodeReaderOptions& options) {
    if (input_buffer.empty()) {
        return makeError(
            BytecodeReaderStatus::InvalidArgument,
            "Input buffer is empty.");
    }

    vvm::VVMModuleReadOptions read_options;
    if (!buildReadOptions(options, read_options)) {
        return makeError(
            BytecodeReaderStatus::InvalidState,
            "Failed to build VVM module read options.");
    }

    vvm::VVMModuleReadResult read_result;
    vvm::VVMModule module;

    /*
     * Best-effort assumption:
     * VVMModuleReader exposes a static readFromBuffer(...) style API.
     * This matches the overall Veyra library naming pattern.
     */
    read_result = vvm::VVMModuleReader::readFromBuffer(
        input_buffer,
        module,
        read_options);

    if (!read_result.ok()) {
        switch (read_result.status) {
            case vvm::VVMModuleReadStatus::InvalidArgument:
                return makeError(
                    BytecodeReaderStatus::InvalidArgument,
                    read_result.message.empty()
                        ? "Invalid arguments while reading bytecode buffer."
                        : read_result.message);

            case vvm::VVMModuleReadStatus::InvalidFormat:
                return makeError(
                    BytecodeReaderStatus::UnsupportedFormat,
                    read_result.message.empty()
                        ? "Unsupported or invalid VVM bytecode format."
                        : read_result.message);

            case vvm::VVMModuleReadStatus::VerificationFailed:
                return makeError(
                    BytecodeReaderStatus::VerificationFailed,
                    read_result.message.empty()
                        ? "VVM module verification failed during read."
                        : read_result.message);

            case vvm::VVMModuleReadStatus::InvalidModule:
                return makeError(
                    BytecodeReaderStatus::InvalidModule,
                    read_result.message.empty()
                        ? "Decoded VVM module is invalid."
                        : read_result.message);

            case vvm::VVMModuleReadStatus::ReadFailure:
            default:
                return makeError(
                    BytecodeReaderStatus::ReadFailure,
                    read_result.message.empty()
                        ? "Failed to read VVM bytecode buffer."
                        : read_result.message);
        }
    }

    applyImageMetadataFromModule(
        options,
        logical_name,
        input_buffer,
        module,
        out_image);

    return BytecodeReaderResult{
        BytecodeReaderStatus::Ok,
        std::string(),
        input_buffer.size()
    };
}

BytecodeReaderResult BytecodeReader::readImageFromFile(
    const std::string& file_path,
    ModuleImage& out_image,
    const BytecodeReaderOptions& options) {
    if (file_path.empty()) {
        return makeError(
            BytecodeReaderStatus::InvalidArgument,
            "File path is empty.");
    }

    std::ifstream input(file_path, std::ios::binary);
    if (!input) {
        return makeError(
            BytecodeReaderStatus::ReadFailure,
            "Failed to open bytecode file.");
    }

    std::vector<std::uint8_t> buffer(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>());

    if (!input.good() && !input.eof()) {
        return makeError(
            BytecodeReaderStatus::ReadFailure,
            "Failed while reading bytecode file.");
    }

    BytecodeReaderResult result =
        readImageFromBuffer(buffer, file_path, out_image, options);

    if (!result.ok()) {
        return result;
    }

    if (options.attach_source_path) {
        out_image.setSourcePath(file_path);
    }

    out_image.addFlag(ModuleImageFlag::LoadedFromFile);
    out_image.clearFlag(ModuleImageFlag::LoadedFromMemory);

    result.bytes_consumed = buffer.size();
    return result;
}

BytecodeReaderResult BytecodeReader::makeError(
    BytecodeReaderStatus status,
    const std::string& message) noexcept {
    BytecodeReaderResult result;
    result.status = status;
    result.message = message;
    result.bytes_consumed = 0;
    return result;
}

bool BytecodeReader::buildReadOptions(
    const BytecodeReaderOptions& options,
    vvm::VVMModuleReadOptions& out_options) noexcept {
    /*
     * Best-effort mapping of VM reader options to the lower-level VVM reader.
     * Field names are chosen to align with the rest of the project style.
     */
    out_options.strict_validation = options.strict_validation;
    out_options.allow_debug_info = options.allow_debug_info;
    out_options.allow_verifier_metadata = options.allow_verifier_metadata;
    out_options.parse_section_table = options.parse_section_table;
    out_options.preserve_input_buffer = options.preserve_input_buffer;
    return true;
}

void BytecodeReader::applyImageMetadataFromModule(
    const BytecodeReaderOptions& options,
    const std::string& logical_name,
    const std::vector<std::uint8_t>& input_buffer,
    const vvm::VVMModule& module,
    ModuleImage& out_image) {
    out_image.clearBuffer();
    out_image.clearSections();
    out_image.clearModule();
    out_image.setFlags(static_cast<std::uint32_t>(ModuleImageFlag::None));

    if (options.preserve_input_buffer) {
        out_image.setBuffer(input_buffer);
    }

    out_image.setModule(module);
    out_image.addFlag(ModuleImageFlag::LoadedFromMemory);

    if (options.allow_debug_info) {
        out_image.addFlag(ModuleImageFlag::HasDebugInfo);
    }

    if (!logical_name.empty()) {
        out_image.setName(logical_name);
    } else {
        /*
         * Best-effort assumption:
         * VVMModule provides a module-name accessor.
         */
        const std::string module_name = module.name();
        if (!module_name.empty()) {
            out_image.setName(module_name);
        }
    }

    parseSyntheticSections(options, input_buffer, module, out_image);
}

void BytecodeReader::parseSyntheticSections(
    const BytecodeReaderOptions& options,
    const std::vector<std::uint8_t>& input_buffer,
    const vvm::VVMModule& module,
    ModuleImage& out_image) {
    (void)module;

    if (!options.parse_section_table) {
        return;
    }

    /*
     * Best-effort synthetic layout:
     * if the lower VVM reader does not expose parsed section spans directly,
     * we still publish coarse-grained pseudo-sections for tooling.
     */
    if (!input_buffer.empty()) {
        ModuleImageSectionInfo whole_image;
        whole_image.name = "image";
        whole_image.offset = 0;
        whole_image.size = input_buffer.size();
        out_image.addSection(std::move(whole_image));
    }

    /*
     * These pseudo-sections are informational placeholders.
     * They let higher layers show a stable section list even before a richer
     * binary section parser is implemented.
     */
    ModuleImageSectionInfo header;
    header.name = "header";
    header.offset = 0;
    header.size = input_buffer.size() >= 32u ? 32u : input_buffer.size();
    out_image.addSection(std::move(header));

    if (input_buffer.size() > 32u) {
        ModuleImageSectionInfo payload;
        payload.name = "payload";
        payload.offset = 32u;
        payload.size = input_buffer.size() - 32u;
        out_image.addSection(std::move(payload));
    }
}

const char* toString(BytecodeReaderStatus status) noexcept {
    switch (status) {
        case BytecodeReaderStatus::Ok:
            return "ok";
        case BytecodeReaderStatus::InvalidArgument:
            return "invalid-argument";
        case BytecodeReaderStatus::InvalidState:
            return "invalid-state";
        case BytecodeReaderStatus::InvalidBuffer:
            return "invalid-buffer";
        case BytecodeReaderStatus::InvalidModule:
            return "invalid-module";
        case BytecodeReaderStatus::UnsupportedFormat:
            return "unsupported-format";
        case BytecodeReaderStatus::ReadFailure:
            return "read-failure";
        case BytecodeReaderStatus::VerificationFailed:
            return "verification-failed";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */