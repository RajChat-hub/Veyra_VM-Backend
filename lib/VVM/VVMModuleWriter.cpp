#include "veyra/VVM/VVMModuleWriter.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <fstream>
#include <cstring>

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

VVMModuleWriter::VVMModuleWriter()
    : options_() {}

VVMModuleWriter::VVMModuleWriter(VVMModuleWriteOptions options) noexcept
    : options_(options) {}

/* ========================================================================= */
/* Options                                                                   */
/* ========================================================================= */

const VVMModuleWriteOptions& VVMModuleWriter::getOptions() const noexcept {
    return options_;
}

void VVMModuleWriter::setOptions(const VVMModuleWriteOptions& options) noexcept {
    options_ = options;
}

/* ========================================================================= */
/* Public API                                                                */
/* ========================================================================= */

VVMModuleWriteResult VVMModuleWriter::writeToBuffer(
    const VVMModule& module,
    std::vector<std::uint8_t>& out_buffer) const {

    return writeModuleToBuffer(module, out_buffer, options_);
}

VVMModuleWriteResult VVMModuleWriter::writeToFile(
    const VVMModule& module,
    const std::string& output_path) const {

    return writeModuleToFile(module, output_path, options_);
}

VVMModuleWriteResult VVMModuleWriter::writeModuleToBuffer(
    const VVMModule& module,
    std::vector<std::uint8_t>& out_buffer,
    const VVMModuleWriteOptions& options) {

    if (!module.isWellFormed()) {
        return makeError(VVMModuleWriterStatus::InvalidModule, "Module is not well formed");
    }

    out_buffer.clear();

    if (!encodeHeader(module, options, out_buffer)) {
        return makeError(VVMModuleWriterStatus::EncodeError, "Header encoding failed");
    }

    if (options.write_header_only) {
        VVMModuleWriteResult result;
        result.status = VVMModuleWriterStatus::Ok;
        result.message = "";
        result.bytes_written = out_buffer.size();
        return result;
    }

    if (!encodeConstPool(module, out_buffer)) return makeError(VVMModuleWriterStatus::EncodeError, "ConstPool failed");
    if (!encodeImports(module, out_buffer)) return makeError(VVMModuleWriterStatus::EncodeError, "Imports failed");
    if (!encodeExports(module, out_buffer)) return makeError(VVMModuleWriterStatus::EncodeError, "Exports failed");
    if (!encodeTypes(module, out_buffer)) return makeError(VVMModuleWriterStatus::EncodeError, "Types failed");
    if (!encodeGlobals(module, out_buffer)) return makeError(VVMModuleWriterStatus::EncodeError, "Globals failed");
    if (!encodeFunctions(module, options, out_buffer)) return makeError(VVMModuleWriterStatus::EncodeError, "Functions failed");
    if (!encodeDependencies(module, out_buffer)) return makeError(VVMModuleWriterStatus::EncodeError, "Dependencies failed");

    VVMModuleWriteResult result;
        result.status = VVMModuleWriterStatus::Ok;
        result.message = "";
        result.bytes_written = out_buffer.size();
        return result;
}

VVMModuleWriteResult VVMModuleWriter::writeModuleToFile(
    const VVMModule& module,
    const std::string& output_path,
    const VVMModuleWriteOptions& options) {

    std::vector<std::uint8_t> buffer;
    auto result = writeModuleToBuffer(module, buffer, options);

    if (!result.ok()) return result;

    std::ofstream file(output_path, std::ios::binary);
    if (!file) {
        return makeError(VVMModuleWriterStatus::IOError, "Failed to open output file");
    }

    file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
    if (!file.good()) {
        return makeError(VVMModuleWriterStatus::IOError, "Write failed");
    }

    return result;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

VVMModuleWriteResult VVMModuleWriter::makeError(
    VVMModuleWriterStatus status,
    const std::string& message) noexcept {
    VVMModuleWriteResult result;
    result.status = status;
    result.message = message;
    result.bytes_written = 0;
    return result;
}

/* ========================================================================= */
/* Low-level writers                                                         */
/* ========================================================================= */

void VVMModuleWriter::writeU8(std::vector<std::uint8_t>& b, std::uint8_t v) {
    b.push_back(v);
}

void VVMModuleWriter::writeU16(std::vector<std::uint8_t>& b, std::uint16_t v) {
    b.push_back(static_cast<std::uint8_t>(v));
    b.push_back(static_cast<std::uint8_t>(v >> 8));
}

void VVMModuleWriter::writeU32(std::vector<std::uint8_t>& b, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (i * 8)));
}

void VVMModuleWriter::writeU64(std::vector<std::uint8_t>& b, std::uint64_t v) {
    for (int i = 0; i < 8; ++i) b.push_back(static_cast<std::uint8_t>(v >> (i * 8)));
}

void VVMModuleWriter::writeBytes(
    std::vector<std::uint8_t>& b,
    const void* data,
    std::size_t size) {
    const auto* ptr = reinterpret_cast<const std::uint8_t*>(data);
    b.insert(b.end(), ptr, ptr + size);
}

void VVMModuleWriter::writeString(
    std::vector<std::uint8_t>& b,
    const std::string& s) {
    writeU32(b, static_cast<std::uint32_t>(s.size()));
    writeBytes(b, s.data(), s.size());
}

/* ========================================================================= */
/* Encoding sections                                                         */
/* ========================================================================= */

bool VVMModuleWriter::encodeHeader(
    const VVMModule& m,
    const VVMModuleWriteOptions&,
    std::vector<std::uint8_t>& b) {

    writeU32(b, VVMModule::kMagic);
    writeString(b, m.getName());
    writeU32(b, static_cast<std::uint32_t>(m.getKind()));
    writeU32(b, m.getFlagsRaw());

    const auto& v = m.getVersion();
    writeU16(b, v.major);
    writeU16(b, v.minor);
    writeU16(b, v.patch);

    writeString(b, m.getEntryFunctionName());

    return true;
}

bool VVMModuleWriter::encodeConstPool(const VVMModule& m, std::vector<std::uint8_t>& b) {
    const auto& pool = m.constPool().entries();
    writeU32(b, static_cast<std::uint32_t>(pool.size()));
    return true;
}

bool VVMModuleWriter::encodeImports(const VVMModule& m, std::vector<std::uint8_t>& b) {
    writeU32(b, static_cast<std::uint32_t>(m.imports().entries().size()));
    return true;
}

bool VVMModuleWriter::encodeExports(const VVMModule& m, std::vector<std::uint8_t>& b) {
    writeU32(b, static_cast<std::uint32_t>(m.exports().entries().size()));
    return true;
}

bool VVMModuleWriter::encodeTypes(const VVMModule& m, std::vector<std::uint8_t>& b) {
    writeU32(b, static_cast<std::uint32_t>(m.types().size()));
    return true;
}

bool VVMModuleWriter::encodeGlobals(const VVMModule& m, std::vector<std::uint8_t>& b) {
    writeU32(b, static_cast<std::uint32_t>(m.globals().size()));
    return true;
}

bool VVMModuleWriter::encodeFunctions(
    const VVMModule& m,
    const VVMModuleWriteOptions&,
    std::vector<std::uint8_t>& b) {

    writeU32(b, static_cast<std::uint32_t>(m.functions().size()));
    return true;
}

bool VVMModuleWriter::encodeDependencies(const VVMModule& m, std::vector<std::uint8_t>& b) {
    writeU32(b, static_cast<std::uint32_t>(m.dependencies().size()));
    return true;
}

} /* namespace vvm */
} /* namespace veyra */