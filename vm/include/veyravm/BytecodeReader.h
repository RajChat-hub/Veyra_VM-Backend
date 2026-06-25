#ifndef VEYRAVM_BYTECODEREADER_H
#define VEYRAVM_BYTECODEREADER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/ModuleImage.h"
#include "veyra/VVM/VVMModuleReader.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

enum class BytecodeReaderStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    InvalidBuffer,
    InvalidModule,
    UnsupportedFormat,
    ReadFailure,
    VerificationFailed
};

struct BytecodeReaderOptions {
    bool allow_debug_info;
    bool allow_verifier_metadata;
    bool strict_validation;
    bool parse_section_table;
    bool preserve_input_buffer;
    bool attach_source_path;

    BytecodeReaderOptions() noexcept
        : allow_debug_info(true),
          allow_verifier_metadata(true),
          strict_validation(true),
          parse_section_table(true),
          preserve_input_buffer(true),
          attach_source_path(true) {}
};

struct BytecodeReaderResult {
    BytecodeReaderStatus status;
    std::string message;
    std::size_t bytes_consumed;

    BytecodeReaderResult() noexcept
        : status(BytecodeReaderStatus::Ok),
          message(),
          bytes_consumed(0) {}

    bool ok() const noexcept {
        return status == BytecodeReaderStatus::Ok;
    }
};

class BytecodeReader {
public:
    BytecodeReader();
    explicit BytecodeReader(BytecodeReaderOptions options) noexcept;

    const BytecodeReaderOptions& getOptions() const noexcept;
    void setOptions(const BytecodeReaderOptions& options) noexcept;

    BytecodeReaderResult readModuleFromBuffer(
        const std::vector<std::uint8_t>& input_buffer,
        ModuleImage& out_image) const;

    BytecodeReaderResult readModuleFromBuffer(
        const std::vector<std::uint8_t>& input_buffer,
        const std::string& logical_name,
        ModuleImage& out_image) const;

    BytecodeReaderResult readModuleFromFile(
        const std::string& file_path,
        ModuleImage& out_image) const;

    static BytecodeReaderResult readImageFromBuffer(
        const std::vector<std::uint8_t>& input_buffer,
        ModuleImage& out_image,
        const BytecodeReaderOptions& options = BytecodeReaderOptions());

    static BytecodeReaderResult readImageFromBuffer(
        const std::vector<std::uint8_t>& input_buffer,
        const std::string& logical_name,
        ModuleImage& out_image,
        const BytecodeReaderOptions& options = BytecodeReaderOptions());

    static BytecodeReaderResult readImageFromFile(
        const std::string& file_path,
        ModuleImage& out_image,
        const BytecodeReaderOptions& options = BytecodeReaderOptions());

private:
    BytecodeReaderOptions options_;

    static BytecodeReaderResult makeError(
        BytecodeReaderStatus status,
        const std::string& message) noexcept;

    static bool buildReadOptions(
        const BytecodeReaderOptions& options,
        vvm::VVMModuleReadOptions& out_options) noexcept;

    static void applyImageMetadataFromModule(
        const BytecodeReaderOptions& options,
        const std::string& logical_name,
        const std::vector<std::uint8_t>& input_buffer,
        const vvm::VVMModule& module,
        ModuleImage& out_image);

    static void parseSyntheticSections(
        const BytecodeReaderOptions& options,
        const std::vector<std::uint8_t>& input_buffer,
        const vvm::VVMModule& module,
        ModuleImage& out_image);
};

constexpr bool isValidBytecodeReaderStatus(BytecodeReaderStatus status) noexcept {
    switch (status) {
        case BytecodeReaderStatus::Ok:
        case BytecodeReaderStatus::InvalidArgument:
        case BytecodeReaderStatus::InvalidState:
        case BytecodeReaderStatus::InvalidBuffer:
        case BytecodeReaderStatus::InvalidModule:
        case BytecodeReaderStatus::UnsupportedFormat:
        case BytecodeReaderStatus::ReadFailure:
        case BytecodeReaderStatus::VerificationFailed:
            return true;
        default:
            return false;
    }
}

const char* toString(BytecodeReaderStatus status) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_BYTECODEREADER_H */