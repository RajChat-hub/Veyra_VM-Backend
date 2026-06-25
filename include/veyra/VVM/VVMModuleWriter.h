#ifndef VEYRA_VVM_VVMMODULEWRITER_H
#define VEYRA_VVM_VVMMODULEWRITER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMModuleWriterStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidModule,
    EncodeError,
    IOError
};

struct VVMModuleWriteOptions {
    bool include_debug_info;
    bool include_verifier_metadata;
    bool deterministic_output;
    bool write_header_only;

    VVMModuleWriteOptions() noexcept
        : include_debug_info(true),
          include_verifier_metadata(true),
          deterministic_output(true),
          write_header_only(false) {}
};

struct VVMModuleWriteResult {
    VVMModuleWriterStatus status;
    std::string message;
    std::size_t bytes_written;

    VVMModuleWriteResult() noexcept
        : status(VVMModuleWriterStatus::Ok),
          message(),
          bytes_written(0) {}

    bool ok() const noexcept {
        return status == VVMModuleWriterStatus::Ok;
    }
};

class VVMModuleWriter {
public:
    VVMModuleWriter();
    explicit VVMModuleWriter(VVMModuleWriteOptions options) noexcept;

    const VVMModuleWriteOptions& getOptions() const noexcept;
    void setOptions(const VVMModuleWriteOptions& options) noexcept;

    VVMModuleWriteResult writeToBuffer(
        const VVMModule& module,
        std::vector<std::uint8_t>& out_buffer) const;

    VVMModuleWriteResult writeToFile(
        const VVMModule& module,
        const std::string& output_path) const;

    static VVMModuleWriteResult writeModuleToBuffer(
        const VVMModule& module,
        std::vector<std::uint8_t>& out_buffer,
        const VVMModuleWriteOptions& options = VVMModuleWriteOptions());

    static VVMModuleWriteResult writeModuleToFile(
        const VVMModule& module,
        const std::string& output_path,
        const VVMModuleWriteOptions& options = VVMModuleWriteOptions());

private:
    VVMModuleWriteOptions options_;

    static VVMModuleWriteResult makeError(
        VVMModuleWriterStatus status,
        const std::string& message) noexcept;

    static void writeU8(std::vector<std::uint8_t>& buffer, std::uint8_t value);
    static void writeU16(std::vector<std::uint8_t>& buffer, std::uint16_t value);
    static void writeU32(std::vector<std::uint8_t>& buffer, std::uint32_t value);
    static void writeU64(std::vector<std::uint8_t>& buffer, std::uint64_t value);
    static void writeBytes(
        std::vector<std::uint8_t>& buffer,
        const void* data,
        std::size_t size);
    static void writeString(
        std::vector<std::uint8_t>& buffer,
        const std::string& value);

    static bool encodeHeader(
        const VVMModule& module,
        const VVMModuleWriteOptions& options,
        std::vector<std::uint8_t>& buffer);

    static bool encodeConstPool(
        const VVMModule& module,
        std::vector<std::uint8_t>& buffer);

    static bool encodeImports(
        const VVMModule& module,
        std::vector<std::uint8_t>& buffer);

    static bool encodeExports(
        const VVMModule& module,
        std::vector<std::uint8_t>& buffer);

    static bool encodeTypes(
        const VVMModule& module,
        std::vector<std::uint8_t>& buffer);

    static bool encodeGlobals(
        const VVMModule& module,
        std::vector<std::uint8_t>& buffer);

    static bool encodeFunctions(
        const VVMModule& module,
        const VVMModuleWriteOptions& options,
        std::vector<std::uint8_t>& buffer);

    static bool encodeDependencies(
        const VVMModule& module,
        std::vector<std::uint8_t>& buffer);
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMMODULEWRITER_H */