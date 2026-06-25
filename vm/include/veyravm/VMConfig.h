#ifndef VEYRAVM_VMCONFIG_H
#define VEYRAVM_VMCONFIG_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vm {

enum class VMExecutionMode : std::uint8_t {
    Interpreter = 0,
    CheckedInterpreter,
    TraceInterpreter
};

enum class VMStackGrowthPolicy : std::uint8_t {
    Fixed = 0,
    Geometric
};

enum class VMVerificationLevel : std::uint8_t {
    None = 0,
    Basic,
    Full
};

enum class VMNativeBridgeMode : std::uint8_t {
    Disabled = 0,
    Safe,
    Trusted
};

struct VMGCConfig {
    bool enabled;
    bool collect_on_module_load;
    bool collect_on_thread_exit;
    std::size_t allocation_threshold_bytes;
    std::uint32_t growth_factor_percent;

    VMGCConfig() noexcept
        : enabled(true),
          collect_on_module_load(false),
          collect_on_thread_exit(true),
          allocation_threshold_bytes(1024u * 1024u),
          growth_factor_percent(200u) {}
};

struct VMStackConfig {
    std::size_t initial_value_stack_slots;
    std::size_t max_value_stack_slots;
    std::size_t initial_call_frames;
    std::size_t max_call_frames;
    VMStackGrowthPolicy growth_policy;
    bool zero_initialize;

    VMStackConfig() noexcept
        : initial_value_stack_slots(1024u),
          max_value_stack_slots(1024u * 1024u),
          initial_call_frames(128u),
          max_call_frames(64u * 1024u),
          growth_policy(VMStackGrowthPolicy::Geometric),
          zero_initialize(false) {}
};

struct VMDispatchConfig {
    bool enable_direct_threading;
    bool enable_superinstructions;
    bool enable_opcode_counters;
    bool enable_trace_logging;
    bool check_stack_bounds;

    VMDispatchConfig() noexcept
        : enable_direct_threading(false),
          enable_superinstructions(false),
          enable_opcode_counters(false),
          enable_trace_logging(false),
          check_stack_bounds(true) {}
};

struct VMLoaderConfig {
    bool verify_on_load;
    bool allow_header_only_modules;
    bool allow_duplicate_module_names;
    bool resolve_imports_eagerly;
    bool preserve_module_buffers;

    VMLoaderConfig() noexcept
        : verify_on_load(true),
          allow_header_only_modules(false),
          allow_duplicate_module_names(false),
          resolve_imports_eagerly(true),
          preserve_module_buffers(false) {}
};

struct VMRuntimeBindingConfig {
    VMNativeBridgeMode native_bridge_mode;
    bool enable_intrinsics;
    bool enable_extern_calls;
    bool strict_abi_validation;
    bool allow_unresolved_imports;

    VMRuntimeBindingConfig() noexcept
        : native_bridge_mode(VMNativeBridgeMode::Safe),
          enable_intrinsics(true),
          enable_extern_calls(true),
          strict_abi_validation(true),
          allow_unresolved_imports(false) {}
};

struct VMDiagnosticsConfig {
    bool enable_assertions;
    bool capture_last_error;
    bool include_opcode_name_in_errors;
    bool include_module_name_in_errors;
    bool include_function_name_in_errors;

    VMDiagnosticsConfig() noexcept
        : enable_assertions(true),
          capture_last_error(true),
          include_opcode_name_in_errors(true),
          include_module_name_in_errors(true),
          include_function_name_in_errors(true) {}
};

struct VMConfig {
    VMExecutionMode execution_mode;
    VMVerificationLevel verification_level;

    bool deterministic_execution;
    bool single_threaded;
    bool fail_fast_on_runtime_error;
    bool halt_on_verifier_error;
    bool allow_debug_features;

    std::string target_triple;
    std::string runtime_name;

    VMGCConfig gc;
    VMStackConfig stack;
    VMDispatchConfig dispatch;
    VMLoaderConfig loader;
    VMRuntimeBindingConfig runtime_binding;
    VMDiagnosticsConfig diagnostics;

    VMConfig() noexcept
        : execution_mode(VMExecutionMode::CheckedInterpreter),
          verification_level(VMVerificationLevel::Full),
          deterministic_execution(true),
          single_threaded(true),
          fail_fast_on_runtime_error(true),
          halt_on_verifier_error(true),
          allow_debug_features(true),
          target_triple("vvm64-unknown-veyra"),
          runtime_name("veyra_runtime"),
          gc(),
          stack(),
          dispatch(),
          loader(),
          runtime_binding(),
          diagnostics() {}
};

constexpr bool isValidExecutionMode(VMExecutionMode mode) noexcept {
    switch (mode) {
        case VMExecutionMode::Interpreter:
        case VMExecutionMode::CheckedInterpreter:
        case VMExecutionMode::TraceInterpreter:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidStackGrowthPolicy(VMStackGrowthPolicy policy) noexcept {
    switch (policy) {
        case VMStackGrowthPolicy::Fixed:
        case VMStackGrowthPolicy::Geometric:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidVerificationLevel(VMVerificationLevel level) noexcept {
    switch (level) {
        case VMVerificationLevel::None:
        case VMVerificationLevel::Basic:
        case VMVerificationLevel::Full:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidNativeBridgeMode(VMNativeBridgeMode mode) noexcept {
    switch (mode) {
        case VMNativeBridgeMode::Disabled:
        case VMNativeBridgeMode::Safe:
        case VMNativeBridgeMode::Trusted:
            return true;
        default:
            return false;
    }
}

inline VMConfig makeDefaultVMConfig() noexcept {
    return VMConfig();
}

inline bool isWellFormed(const VMGCConfig& config) noexcept {
    return config.growth_factor_percent >= 100u &&
           config.allocation_threshold_bytes > 0u;
}

inline bool isWellFormed(const VMStackConfig& config) noexcept {
    return config.initial_value_stack_slots > 0u &&
           config.max_value_stack_slots >= config.initial_value_stack_slots &&
           config.initial_call_frames > 0u &&
           config.max_call_frames >= config.initial_call_frames &&
           isValidStackGrowthPolicy(config.growth_policy);
}

inline bool isWellFormed(const VMDispatchConfig& config) noexcept {
    (void)config;
    return true;
}

inline bool isWellFormed(const VMLoaderConfig& config) noexcept {
    (void)config;
    return true;
}

inline bool isWellFormed(const VMRuntimeBindingConfig& config) noexcept {
    return isValidNativeBridgeMode(config.native_bridge_mode);
}

inline bool isWellFormed(const VMDiagnosticsConfig& config) noexcept {
    (void)config;
    return true;
}

inline bool isWellFormed(const VMConfig& config) noexcept {
    return isValidExecutionMode(config.execution_mode) &&
           isValidVerificationLevel(config.verification_level) &&
           !config.target_triple.empty() &&
           !config.runtime_name.empty() &&
           isWellFormed(config.gc) &&
           isWellFormed(config.stack) &&
           isWellFormed(config.dispatch) &&
           isWellFormed(config.loader) &&
           isWellFormed(config.runtime_binding) &&
           isWellFormed(config.diagnostics);
}

const char* toString(VMExecutionMode mode) noexcept;
const char* toString(VMStackGrowthPolicy policy) noexcept;
const char* toString(VMVerificationLevel level) noexcept;
const char* toString(VMNativeBridgeMode mode) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VMCONFIG_H */