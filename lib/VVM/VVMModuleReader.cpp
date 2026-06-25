#include "veyra/VVM/VVMModuleReader.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <fstream>
#include <vector>

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

VVMModuleReader::VVMModuleReader()
    : options_() {}

VVMModuleReader::VVMModuleReader(VVMModuleReadOptions options) noexcept
    : options_(options) {}

/* ========================================================================= */
/* Options                                                                   */
/* ========================================================================= */

const VVMModuleReadOptions& VVMModuleReader::getOptions() const noexcept {
    return options_;
}

void VVMModuleReader::setOptions(const VVMModuleReadOptions& options) noexcept {
    options_ = options;
}

/* ========================================================================= */
/* Result helpers                                                            */
/* ========================================================================= */

VVMModuleReadResult VVMModuleReader::makeError(
    VVMModuleReaderStatus status,
    const std::string& message,
    std::size_t bytes_read) noexcept {
    VVMModuleReadResult result;
    result.status = status;
    result.message = message;
    result.bytes_read = bytes_read;
    return result;
}

/* ========================================================================= */
/* Public API                                                                */
/* ========================================================================= */

VVMModuleReadResult VVMModuleReader::readFromBuffer(
    const std::vector<std::uint8_t>& input_buffer,
    VVMModule& out_module) const {
    return readModuleFromBuffer(input_buffer, out_module, options_);
}

VVMModuleReadResult VVMModuleReader::readFromFile(
    const std::string& input_path,
    VVMModule& out_module) const {
    return readModuleFromFile(input_path, out_module, options_);
}

VVMModuleReadResult VVMModuleReader::readModuleFromBuffer(
    const std::vector<std::uint8_t>& input_buffer,
    VVMModule& out_module,
    const VVMModuleReadOptions& options) {
    if (input_buffer.empty()) {
        return makeError(
            VVMModuleReaderStatus::InvalidArgument,
            "Input buffer is empty",
            0);
    }

    out_module.clear();

    Cursor cursor(input_buffer.data(), input_buffer.size());

    if (!decodeHeader(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::InvalidFormat,
            "Failed to decode module header",
            cursor.offset());
    }

    if (options.header_only) {
        VVMModuleReadResult result;
        result.status = VVMModuleReaderStatus::Ok;
        result.bytes_read = cursor.offset();
        return result;
    }

    if (!decodeConstPool(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::DecodeError,
            "Failed to decode constant pool",
            cursor.offset());
    }

    if (!decodeImports(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::DecodeError,
            "Failed to decode imports",
            cursor.offset());
    }

    if (!decodeExports(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::DecodeError,
            "Failed to decode exports",
            cursor.offset());
    }

    if (!decodeTypes(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::DecodeError,
            "Failed to decode types",
            cursor.offset());
    }

    if (!decodeGlobals(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::DecodeError,
            "Failed to decode globals",
            cursor.offset());
    }

    if (!decodeFunctions(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::DecodeError,
            "Failed to decode functions",
            cursor.offset());
    }

    if (!decodeDependencies(cursor, options, out_module)) {
        return makeError(
            VVMModuleReaderStatus::DecodeError,
            "Failed to decode dependencies",
            cursor.offset());
    }

    if (options.strict_validation && !out_module.isWellFormed()) {
        return makeError(
            VVMModuleReaderStatus::InvalidFormat,
            "Decoded module is not well formed",
            cursor.offset());
    }

    VVMModuleReadResult result;
    result.status = VVMModuleReaderStatus::Ok;
    result.bytes_read = cursor.offset();
    return result;
}

VVMModuleReadResult VVMModuleReader::readModuleFromFile(
    const std::string& input_path,
    VVMModule& out_module,
    const VVMModuleReadOptions& options) {
    if (input_path.empty()) {
        return makeError(
            VVMModuleReaderStatus::InvalidArgument,
            "Input path is empty",
            0);
    }

    std::ifstream file(input_path, std::ios::binary);
    if (!file) {
        return makeError(
            VVMModuleReaderStatus::IOError,
            "Failed to open input file",
            0);
    }

    file.seekg(0, std::ios::end);
    const std::streamoff size = file.tellg();
    if (size < 0) {
        return makeError(
            VVMModuleReaderStatus::IOError,
            "Failed to determine input file size",
            0);
    }

    file.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> buffer(static_cast<std::size_t>(size));
    if (!buffer.empty()) {
        file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        if (!file) {
            return makeError(
                VVMModuleReaderStatus::IOError,
                "Failed to read input file",
                0);
        }
    }

    return readModuleFromBuffer(buffer, out_module, options);
}

/* ========================================================================= */
/* Primitive readers                                                         */
/* ========================================================================= */

bool VVMModuleReader::readU8(Cursor& cursor, std::uint8_t& out_value) noexcept {
    if (!cursor.canRead(1)) {
        return false;
    }

    out_value = cursor.data_[cursor.offset_];
    cursor.offset_ += 1;
    return true;
}

bool VVMModuleReader::readU16(Cursor& cursor, std::uint16_t& out_value) noexcept {
    if (!cursor.canRead(2)) {
        return false;
    }

    const std::size_t o = cursor.offset_;
    out_value =
        static_cast<std::uint16_t>(cursor.data_[o]) |
        (static_cast<std::uint16_t>(cursor.data_[o + 1]) << 8u);

    cursor.offset_ += 2;
    return true;
}

bool VVMModuleReader::readU32(Cursor& cursor, std::uint32_t& out_value) noexcept {
    if (!cursor.canRead(4)) {
        return false;
    }

    const std::size_t o = cursor.offset_;
    out_value =
        static_cast<std::uint32_t>(cursor.data_[o]) |
        (static_cast<std::uint32_t>(cursor.data_[o + 1]) << 8u) |
        (static_cast<std::uint32_t>(cursor.data_[o + 2]) << 16u) |
        (static_cast<std::uint32_t>(cursor.data_[o + 3]) << 24u);

    cursor.offset_ += 4;
    return true;
}

bool VVMModuleReader::readU64(Cursor& cursor, std::uint64_t& out_value) noexcept {
    if (!cursor.canRead(8)) {
        return false;
    }

    const std::size_t o = cursor.offset_;
    out_value =
        static_cast<std::uint64_t>(cursor.data_[o]) |
        (static_cast<std::uint64_t>(cursor.data_[o + 1]) << 8u) |
        (static_cast<std::uint64_t>(cursor.data_[o + 2]) << 16u) |
        (static_cast<std::uint64_t>(cursor.data_[o + 3]) << 24u) |
        (static_cast<std::uint64_t>(cursor.data_[o + 4]) << 32u) |
        (static_cast<std::uint64_t>(cursor.data_[o + 5]) << 40u) |
        (static_cast<std::uint64_t>(cursor.data_[o + 6]) << 48u) |
        (static_cast<std::uint64_t>(cursor.data_[o + 7]) << 56u);

    cursor.offset_ += 8;
    return true;
}

bool VVMModuleReader::readBytes(Cursor& cursor, void* out_data, std::size_t size) noexcept {
    if (size == 0) {
        return true;
    }

    if (out_data == nullptr || !cursor.canRead(size)) {
        return false;
    }

    std::uint8_t* dst = reinterpret_cast<std::uint8_t*>(out_data);
    for (std::size_t i = 0; i < size; ++i) {
        dst[i] = cursor.data_[cursor.offset_ + i];
    }

    cursor.offset_ += size;
    return true;
}

bool VVMModuleReader::readString(Cursor& cursor, std::string& out_value) {
    std::uint32_t length = 0;
    if (!readU32(cursor, length)) {
        return false;
    }

    if (!cursor.canRead(length)) {
        return false;
    }

    out_value.assign(
        reinterpret_cast<const char*>(cursor.data_ + cursor.offset_),
        static_cast<std::size_t>(length));

    cursor.offset_ += static_cast<std::size_t>(length);
    return true;
}

/* ========================================================================= */
/* Section decoders                                                          */
/* ========================================================================= */

bool VVMModuleReader::decodeHeader(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule& out_module) {
    std::uint32_t magic = 0;
    if (!readU32(cursor, magic)) {
        return false;
    }

    if (magic != VVMModule::kMagic) {
        return false;
    }

    std::string module_name;
    if (!readString(cursor, module_name)) {
        return false;
    }
    out_module.setName(std::move(module_name));

    std::uint32_t module_kind_raw = 0;
    if (!readU32(cursor, module_kind_raw)) {
        return false;
    }
    out_module.setKind(static_cast<VVMModuleKind>(module_kind_raw));

    std::uint32_t flags = 0;
    if (!readU32(cursor, flags)) {
        return false;
    }
    out_module.setFlags(flags);

    VVMModuleVersion version;
    if (!readU16(cursor, version.major)) {
        return false;
    }
    if (!readU16(cursor, version.minor)) {
        return false;
    }
    if (!readU16(cursor, version.patch)) {
        return false;
    }
    out_module.setVersion(version);

    std::string entry_name;
    if (!readString(cursor, entry_name)) {
        return false;
    }
    out_module.setEntryFunctionName(std::move(entry_name));

    return true;
}

bool VVMModuleReader::decodeConstPool(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule&) {
    std::uint32_t count = 0;
    return readU32(cursor, count);
}

bool VVMModuleReader::decodeImports(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule&) {
    std::uint32_t count = 0;
    return readU32(cursor, count);
}

bool VVMModuleReader::decodeExports(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule&) {
    std::uint32_t count = 0;
    return readU32(cursor, count);
}

bool VVMModuleReader::decodeTypes(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule&) {
    std::uint32_t count = 0;
    return readU32(cursor, count);
}

bool VVMModuleReader::decodeGlobals(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule&) {
    std::uint32_t count = 0;
    return readU32(cursor, count);
}

bool VVMModuleReader::decodeFunctions(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule&) {
    std::uint32_t count = 0;
    return readU32(cursor, count);
}

bool VVMModuleReader::decodeDependencies(
    Cursor& cursor,
    const VVMModuleReadOptions&,
    VVMModule&) {
    std::uint32_t count = 0;
    return readU32(cursor, count);
}

} /* namespace vvm */
} /* namespace veyra */