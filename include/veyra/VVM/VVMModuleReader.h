#ifndef VEYRA_VVM_VVMMODULEREADER_H
#define VEYRA_VVM_VVMMODULEREADER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMModuleReaderStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidFormat,
    InvalidMagic,
    UnsupportedVersion,
    DecodeError,
    UnexpectedEOF,
    IOError
};

struct VVMModuleReadOptions {
    bool allow_debug_info;
    bool allow_verifier_metadata;
    bool strict_validation;
    bool header_only;

    VVMModuleReadOptions() noexcept
        : allow_debug_info(true),
          allow_verifier_metadata(true),
          strict_validation(true),
          header_only(false) {}
};

struct VVMModuleReadResult {
    VVMModuleReaderStatus status;
    std::string message;
    std::size_t bytes_read;

    VVMModuleReadResult() noexcept
        : status(VVMModuleReaderStatus::Ok),
          message(),
          bytes_read(0) {}

    bool ok() const noexcept {
        return status == VVMModuleReaderStatus::Ok;
    }
};

class VVMModuleReader {
public:
    VVMModuleReader();
    explicit VVMModuleReader(VVMModuleReadOptions options) noexcept;

    const VVMModuleReadOptions& getOptions() const noexcept;
    void setOptions(const VVMModuleReadOptions& options) noexcept;

    VVMModuleReadResult readFromBuffer(
        const std::vector<std::uint8_t>& input_buffer,
        VVMModule& out_module) const;

    VVMModuleReadResult readFromFile(
        const std::string& input_path,
        VVMModule& out_module) const;

    static VVMModuleReadResult readModuleFromBuffer(
        const std::vector<std::uint8_t>& input_buffer,
        VVMModule& out_module,
        const VVMModuleReadOptions& options = VVMModuleReadOptions());

    static VVMModuleReadResult readModuleFromFile(
        const std::string& input_path,
        VVMModule& out_module,
        const VVMModuleReadOptions& options = VVMModuleReadOptions());

private:
    class Cursor {
    public:
        Cursor(const std::uint8_t* data, std::size_t size) noexcept
            : data_(data), size_(size), offset_(0) {}

        const std::uint8_t* data() const noexcept { return data_; }
        std::size_t size() const noexcept { return size_; }
        std::size_t offset() const noexcept { return offset_; }
        std::size_t remaining() const noexcept { return offset_ <= size_ ? size_ - offset_ : 0; }

        bool canRead(std::size_t n) const noexcept {
            return offset_ <= size_ && n <= (size_ - offset_);
        }

        bool advance(std::size_t n) noexcept {
            if (!canRead(n)) {
                return false;
            }
            offset_ += n;
            return true;
        }

    private:
        friend class VVMModuleReader;

        const std::uint8_t* data_;
        std::size_t size_;
        std::size_t offset_;
    };

    VVMModuleReadOptions options_;

    static VVMModuleReadResult makeError(
        VVMModuleReaderStatus status,
        const std::string& message,
        std::size_t bytes_read = 0) noexcept;

    static bool readU8(Cursor& cursor, std::uint8_t& out_value) noexcept;
    static bool readU16(Cursor& cursor, std::uint16_t& out_value) noexcept;
    static bool readU32(Cursor& cursor, std::uint32_t& out_value) noexcept;
    static bool readU64(Cursor& cursor, std::uint64_t& out_value) noexcept;
    static bool readBytes(Cursor& cursor, void* out_data, std::size_t size) noexcept;
    static bool readString(Cursor& cursor, std::string& out_value);

    static bool decodeHeader(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);

    static bool decodeConstPool(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);

    static bool decodeImports(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);

    static bool decodeExports(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);

    static bool decodeTypes(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);

    static bool decodeGlobals(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);

    static bool decodeFunctions(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);

    static bool decodeDependencies(
        Cursor& cursor,
        const VVMModuleReadOptions& options,
        VVMModule& out_module);
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMMODULEREADER_H */