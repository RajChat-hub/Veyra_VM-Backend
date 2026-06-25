#ifndef VEYRA_BACKEND_BACKENDOPTIONS_H
#define VEYRA_BACKEND_BACKENDOPTIONS_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Backend/BackendKind.h"
#include "veyra/VVM/VVMABI.h"
#include "veyra/VVM/VVMLayout.h"
#include "veyra/VVM/VVMLowering.h"
#include "veyra/VVM/VVMModuleReader.h"
#include "veyra/VVM/VVMModuleWriter.h"
#include "veyra/VVM/VVMPrinter.h"
#include "veyra/VVM/VVMVerifier.h"

#include <cstdint>
#include <string>

namespace veyra {
namespace backend {

enum class BackendOutputKind : std::uint8_t {
    Invalid = 0,
    InMemory,
    File
};

enum class BackendOptimizationLevel : std::uint8_t {
    O0 = 0,
    O1,
    O2,
    O3
};

enum class BackendDebugLevel : std::uint8_t {
    None = 0,
    LineTables,
    Full
};

struct BackendOutputOptions {
    BackendOutputKind output_kind;
    std::string output_path;
    bool overwrite_existing;
    bool create_directories;

    BackendOutputOptions() noexcept
        : output_kind(BackendOutputKind::InMemory),
          output_path(),
          overwrite_existing(true),
          create_directories(false) {}
};

struct BackendVVMOptions {
    vvm::VVMLoweringOptions lowering;
    vvm::VVMVerifierOptions verifier;
    vvm::VVMModuleWriteOptions writer;
    vvm::VVMModuleReadOptions reader;
    vvm::VVMPrinterOptions printer;
    vvm::VVMLayoutOptions layout;
    vvm::VVMABIOptions abi;

    bool emit_binary_module;
    bool emit_text_module;
    bool verify_before_write;
    bool verify_after_read;
    bool attach_entry_point;
    bool preserve_names;
    bool deterministic_output;
    bool include_stdlib_imports;
    bool include_debug_sections;

    BackendVVMOptions() noexcept
        : lowering(),
          verifier(),
          writer(),
          reader(),
          printer(),
          layout(),
          abi(),
          emit_binary_module(true),
          emit_text_module(false),
          verify_before_write(true),
          verify_after_read(false),
          attach_entry_point(true),
          preserve_names(true),
          deterministic_output(true),
          include_stdlib_imports(true),
          include_debug_sections(true) {}
};

struct BackendTargetOptions {
    std::string target_triple;
    std::string cpu;
    std::string features;
    std::string abi_name;

    bool position_independent;
    bool little_endian;
    std::uint32_t pointer_size;

    BackendTargetOptions() noexcept
        : target_triple("vvm64-unknown-veyra"),
          cpu("generic"),
          features(),
          abi_name("portable64"),
          position_independent(false),
          little_endian(true),
          pointer_size(8) {}
};

struct BackendOptions {
    BackendKind kind;
    BackendOptimizationLevel optimization_level;
    BackendDebugLevel debug_level;

    bool enable_verification;
    bool enable_diagnostics;
    bool fail_on_backend_warning;
    bool deterministic_build;
    bool keep_intermediate_text;
    bool emit_metadata;

    BackendOutputOptions output;
    BackendTargetOptions target;
    BackendVVMOptions vvm;

    BackendOptions() noexcept
        : kind(kDefaultBackendKind),
          optimization_level(BackendOptimizationLevel::O0),
          debug_level(BackendDebugLevel::Full),
          enable_verification(true),
          enable_diagnostics(true),
          fail_on_backend_warning(false),
          deterministic_build(true),
          keep_intermediate_text(false),
          emit_metadata(true),
          output(),
          target(),
          vvm() {}
};

constexpr bool isValidBackendOutputKind(BackendOutputKind kind) noexcept {
    return kind != BackendOutputKind::Invalid;
}

constexpr bool isValidOptimizationLevel(BackendOptimizationLevel level) noexcept {
    switch (level) {
        case BackendOptimizationLevel::O0:
        case BackendOptimizationLevel::O1:
        case BackendOptimizationLevel::O2:
        case BackendOptimizationLevel::O3:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidDebugLevel(BackendDebugLevel level) noexcept {
    switch (level) {
        case BackendDebugLevel::None:
        case BackendDebugLevel::LineTables:
        case BackendDebugLevel::Full:
            return true;
        default:
            return false;
    }
}

BackendOptions makeDefaultBackendOptions() noexcept;
BackendOptions makeDefaultVVMBackendOptions() noexcept;

const char* toString(BackendOutputKind kind) noexcept;
const char* toString(BackendOptimizationLevel level) noexcept;
const char* toString(BackendDebugLevel level) noexcept;

bool isWellFormed(const BackendOutputOptions& options) noexcept;
bool isWellFormed(const BackendTargetOptions& options) noexcept;
bool isWellFormed(const BackendVVMOptions& options) noexcept;
bool isWellFormed(const BackendOptions& options) noexcept;

} /* namespace backend */
} /* namespace veyra */

#endif /* VEYRA_BACKEND_BACKENDOPTIONS_H */