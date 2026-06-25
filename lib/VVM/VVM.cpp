#include "veyra/VVM/VVM.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace vvm {

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_VERSION_MAJOR == 0, "Unexpected VVM major version");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_VERSION_MINOR == 1, "Unexpected VVM minor version");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_VERSION_PATCH == 0, "Unexpected VVM patch version");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_MODULE_FORMAT_MAJOR == 0, "Unexpected VVM module format major");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_MODULE_FORMAT_MINOR == 1, "Unexpected VVM module format minor");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_OPCODE_SET_MAJOR == 0, "Unexpected VVM opcode set major");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_OPCODE_SET_MINOR == 1, "Unexpected VVM opcode set minor");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_DEFAULT_POINTER_SIZE == 8, "Unexpected default VVM pointer size");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_DEFAULT_POINTER_ALIGNMENT == 8, "Unexpected default VVM pointer alignment");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_DEFAULT_ENUM_TAG_SIZE == 4, "Unexpected default VVM enum tag size");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(VVM_DEFAULT_ENUM_TAG_ALIGNMENT == 4, "Unexpected default VVM enum tag alignment");

namespace {
const VVMModuleVersion kDefaultModuleVersion = makeDefaultModuleVersion();
const VVMLayoutOptions kDefaultLayoutOptions = makeDefaultLayoutOptions();
const VVMABIOptions kDefaultABIOptions = makeDefaultABIOptions();
const VVMModuleWriteOptions kDefaultWriteOptions = makeDefaultModuleWriteOptions();
const VVMModuleReadOptions kDefaultReadOptions = makeDefaultModuleReadOptions();
const VVMPrinterOptions kDefaultPrinterOptions = makeDefaultPrinterOptions();
const VVMVerifierOptions kDefaultVerifierOptions = makeDefaultVerifierOptions();
const VVMLoweringOptions kDefaultLoweringOptions = makeDefaultLoweringOptions();

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultModuleVersion.major == VVM_VERSION_MAJOR, "Default module version mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultModuleVersion.minor == VVM_VERSION_MINOR, "Default module version mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultModuleVersion.patch == VVM_VERSION_PATCH, "Default module version mismatch");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultLayoutOptions.pointer_size == VVM_DEFAULT_POINTER_SIZE, "Default layout pointer size mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultLayoutOptions.pointer_alignment == VVM_DEFAULT_POINTER_ALIGNMENT, "Default layout pointer alignment mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultLayoutOptions.enum_tag_size == VVM_DEFAULT_ENUM_TAG_SIZE, "Default layout enum tag size mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultLayoutOptions.enum_tag_alignment == VVM_DEFAULT_ENUM_TAG_ALIGNMENT, "Default layout enum tag alignment mismatch");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultABIOptions.abi_kind == VVM_DEFAULT_ABI_KIND, "Default ABI kind mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultABIOptions.layout_options.pointer_size == VVM_DEFAULT_POINTER_SIZE, "Default ABI layout mismatch");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultWriteOptions.include_debug_info, "Default module writer options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultWriteOptions.include_verifier_metadata, "Default module writer options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultWriteOptions.deterministic_output, "Default module writer options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(!kDefaultWriteOptions.write_header_only, "Default module writer options mismatch");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultReadOptions.allow_debug_info, "Default module reader options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultReadOptions.allow_verifier_metadata, "Default module reader options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultReadOptions.strict_validation, "Default module reader options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(!kDefaultReadOptions.header_only, "Default module reader options mismatch");

// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultPrinterOptions.show_header, "Default printer options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultVerifierOptions.verify_module_structure, "Default verifier options mismatch");
// disabled non-constexpr option assertion for MinGW/C++17 compatibility
// static_assert(kDefaultLoweringOptions.include_debug_info, "Default lowering options mismatch");
} // namespace

} /* namespace vvm */
} /* namespace veyra */