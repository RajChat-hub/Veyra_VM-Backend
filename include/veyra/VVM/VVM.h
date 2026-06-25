#ifndef VEYRA_VVM_VVM_H
#define VEYRA_VVM_VVM_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMOpcode.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMType.h"
#include "veyra/VVM/VVMValue.h"
#include "veyra/VVM/VVMConstPool.h"
#include "veyra/VVM/VVMImportTable.h"
#include "veyra/VVM/VVMExportTable.h"
#include "veyra/VVM/VVMModuleWriter.h"
#include "veyra/VVM/VVMModuleReader.h"
#include "veyra/VVM/VVMEmitter.h"
#include "veyra/VVM/VVMLowering.h"
#include "veyra/VVM/VVMPrinter.h"
#include "veyra/VVM/VVMVerifier.h"
#include "veyra/VVM/VVMLayout.h"
#include "veyra/VVM/VVMABI.h"

#include <cstdint>

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* VVM version contract                                                      */
/* ========================================================================= */

constexpr std::uint16_t VVM_VERSION_MAJOR = 0;
constexpr std::uint16_t VVM_VERSION_MINOR = 1;
constexpr std::uint16_t VVM_VERSION_PATCH = 0;

constexpr const char* VVM_VERSION_STRING = "0.1.0";
constexpr const char* VVM_NAME = "Veyra Virtual Machine";
constexpr const char* VVM_SHORT_NAME = "VVM";

/* ========================================================================= */
/* Module format contract                                                    */
/* ========================================================================= */

constexpr std::uint32_t VVM_MODULE_MAGIC = VVMModule::kMagic;
constexpr std::uint16_t VVM_MODULE_FORMAT_MAJOR = 0;
constexpr std::uint16_t VVM_MODULE_FORMAT_MINOR = 1;
constexpr const char* VVM_MODULE_FORMAT_NAME = "vvm-module-v0.1";

/* ========================================================================= */
/* ABI / layout defaults                                                     */
/* ========================================================================= */

constexpr VVMABIKind VVM_DEFAULT_ABI_KIND = VVMABIKind::Portable64;
constexpr std::uint32_t VVM_DEFAULT_POINTER_SIZE = 8;
constexpr std::uint32_t VVM_DEFAULT_POINTER_ALIGNMENT = 8;
constexpr std::uint32_t VVM_DEFAULT_ENUM_TAG_SIZE = 4;
constexpr std::uint32_t VVM_DEFAULT_ENUM_TAG_ALIGNMENT = 4;

/* ========================================================================= */
/* Canonical convenience factories                                           */
/* ========================================================================= */

inline VVMModuleVersion makeDefaultModuleVersion() noexcept {
    return VVMModuleVersion(
        VVM_VERSION_MAJOR,
        VVM_VERSION_MINOR,
        VVM_VERSION_PATCH);
}

inline VVMLayoutOptions makeDefaultLayoutOptions() noexcept {
    VVMLayoutOptions options;
    options.pointer_size = VVM_DEFAULT_POINTER_SIZE;
    options.pointer_alignment = VVM_DEFAULT_POINTER_ALIGNMENT;
    options.enum_tag_size = VVM_DEFAULT_ENUM_TAG_SIZE;
    options.enum_tag_alignment = VVM_DEFAULT_ENUM_TAG_ALIGNMENT;
    options.pack_structs = false;
    options.preserve_decl_order = true;
    return options;
}

inline VVMABIOptions makeDefaultABIOptions() noexcept {
    VVMABIOptions options;
    options.abi_kind = VVM_DEFAULT_ABI_KIND;
    options.use_indirect_for_large_aggregates = true;
    options.indirect_threshold = 16;
    options.align_stack_to_pointer = true;
    options.layout_options = makeDefaultLayoutOptions();
    return options;
}

inline VVMModuleWriteOptions makeDefaultModuleWriteOptions() noexcept {
    VVMModuleWriteOptions options;
    options.include_debug_info = true;
    options.include_verifier_metadata = true;
    options.deterministic_output = true;
    options.write_header_only = false;
    return options;
}

inline VVMModuleReadOptions makeDefaultModuleReadOptions() noexcept {
    VVMModuleReadOptions options;
    options.allow_debug_info = true;
    options.allow_verifier_metadata = true;
    options.strict_validation = true;
    options.header_only = false;
    return options;
}

inline VVMPrinterOptions makeDefaultPrinterOptions() noexcept {
    VVMPrinterOptions options;
    return options;
}

inline VVMVerifierOptions makeDefaultVerifierOptions() noexcept {
    VVMVerifierOptions options;
    return options;
}

inline VVMLoweringOptions makeDefaultLoweringOptions() noexcept {
    VVMLoweringOptions options;
    return options;
}

/* ========================================================================= */
/* High-level status helpers                                                 */
/* ========================================================================= */

inline constexpr bool succeeded(VVMModuleWriterStatus status) noexcept {
    return status == VVMModuleWriterStatus::Ok;
}

inline constexpr bool succeeded(VVMModuleReaderStatus status) noexcept {
    return status == VVMModuleReaderStatus::Ok;
}

inline constexpr bool succeeded(VVMEmitterStatus status) noexcept {
    return status == VVMEmitterStatus::Ok;
}

inline constexpr bool succeeded(VVMLoweringStatus status) noexcept {
    return status == VVMLoweringStatus::Ok;
}

inline constexpr bool succeeded(VVMLayoutStatus status) noexcept {
    return status == VVMLayoutStatus::Ok;
}

inline constexpr bool succeeded(VVMABIStatus status) noexcept {
    return status == VVMABIStatus::Ok;
}

/* ========================================================================= */
/* Canonical one-shot utility wrappers                                       */
/* ========================================================================= */

inline VVMModuleWriteResult writeModuleToBuffer(
    const VVMModule& module,
    std::vector<std::uint8_t>& out_buffer,
    const VVMModuleWriteOptions& options = makeDefaultModuleWriteOptions()) {
    return VVMModuleWriter::writeModuleToBuffer(module, out_buffer, options);
}

inline VVMModuleWriteResult writeModuleToFile(
    const VVMModule& module,
    const std::string& output_path,
    const VVMModuleWriteOptions& options = makeDefaultModuleWriteOptions()) {
    return VVMModuleWriter::writeModuleToFile(module, output_path, options);
}

inline VVMModuleReadResult readModuleFromBuffer(
    const std::vector<std::uint8_t>& input_buffer,
    VVMModule& out_module,
    const VVMModuleReadOptions& options = makeDefaultModuleReadOptions()) {
    return VVMModuleReader::readModuleFromBuffer(input_buffer, out_module, options);
}

inline VVMModuleReadResult readModuleFromFile(
    const std::string& input_path,
    VVMModule& out_module,
    const VVMModuleReadOptions& options = makeDefaultModuleReadOptions()) {
    return VVMModuleReader::readModuleFromFile(input_path, out_module, options);
}

inline VVMVerifierResult verifyModule(
    const VVMModule& module,
    const VVMVerifierOptions& options = makeDefaultVerifierOptions()) {
    return VVMVerifier::verifyModule(module, options);
}

inline VVMLoweringResult lowerVIRToVVM(
    const vir::VIRModule& input_module,
    VVMModule& out_module,
    const VVMLoweringOptions& options = makeDefaultLoweringOptions()) {
    return VVMLowering::lowerVIRModule(input_module, out_module, options);
}

inline VVMLayoutResult computeTypeLayout(
    const VVMModule& module,
    std::uint32_t type_index,
    VVMTypeLayout& out_layout,
    const VVMLayoutOptions& options = makeDefaultLayoutOptions()) {
    return VVMLayout::computeModuleTypeLayout(module, type_index, out_layout, options);
}

inline VVMABIResult computeFunctionABI(
    const VVMModule& module,
    std::uint32_t function_index,
    VVMFunctionABIInfo& out_info,
    const VVMABIOptions& options = makeDefaultABIOptions()) {
    return VVMABI::computeModuleFunctionABI(module, function_index, out_info, options);
}

/* ========================================================================= */
/* Sanity helpers                                                            */
/* ========================================================================= */

inline bool isKnownModuleMagic(std::uint32_t magic) noexcept {
    return magic == VVM_MODULE_MAGIC;
}

inline bool isSupportedModuleFormat(
    std::uint16_t major,
    std::uint16_t minor) noexcept {
    return major == VVM_MODULE_FORMAT_MAJOR &&
           minor == VVM_MODULE_FORMAT_MINOR;
}

inline bool isSupportedOpcodeSet(
    std::uint16_t major,
    std::uint16_t minor) noexcept {
    return major == VVM_OPCODE_SET_MAJOR &&
           minor == VVM_OPCODE_SET_MINOR;
}

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVM_H */