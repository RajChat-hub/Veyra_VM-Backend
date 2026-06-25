#ifndef VEYRAVM_NATIVEBRIDGE_H
#define VEYRAVM_NATIVEBRIDGE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/VMValue.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

class VMContext;
class VMThread;

enum class NativeBridgeStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    NotInitialized,
    SymbolNotFound,
    DuplicateBinding,
    ABIError,
    CallFailed,
    Unsupported
};

enum class NativeSymbolKind : std::uint8_t {
    Invalid = 0,
    NativeFunction,
    HostService,
    IntrinsicThunk
};

enum class NativeCallConvention : std::uint8_t {
    Invalid = 0,
    CDecl,
    StdCall,
    FastCall,
    VeyraHost
};

using NativeBridgeFunction = NativeBridgeStatus (*)(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result);

struct NativeBinding {
    NativeSymbolKind kind;
    NativeCallConvention convention;

    std::string module_name;
    std::string symbol_name;

    std::uint64_t address_or_handle;
    std::uint32_t signature_id;

    bool required;
    bool resolved;

    NativeBinding() noexcept
        : kind(NativeSymbolKind::Invalid),
          convention(NativeCallConvention::Invalid),
          module_name(),
          symbol_name(),
          address_or_handle(0),
          signature_id(0),
          required(true),
          resolved(false) {}
};

struct NativeBridgeOptions {
    bool allow_native_calls;
    bool allow_host_services;
    bool strict_signature_checking;
    bool require_resolved_symbols;
    bool capture_last_error;

    NativeBridgeOptions() noexcept
        : allow_native_calls(true),
          allow_host_services(true),
          strict_signature_checking(true),
          require_resolved_symbols(true),
          capture_last_error(true) {}
};

struct NativeBridgeResult {
    NativeBridgeStatus status;
    std::string message;
    VMValue return_value;

    NativeBridgeResult() noexcept
        : status(NativeBridgeStatus::Ok),
          message(),
          return_value() {}

    bool ok() const noexcept {
        return status == NativeBridgeStatus::Ok;
    }
};

class NativeBridge {
public:
    NativeBridge() noexcept;
    explicit NativeBridge(NativeBridgeOptions options) noexcept;

    const NativeBridgeOptions& getOptions() const noexcept;
    void setOptions(const NativeBridgeOptions& options) noexcept;

    VMContext* getContext() noexcept;
    const VMContext* getContext() const noexcept;
    void setContext(VMContext* context) noexcept;

    std::vector<NativeBinding>& bindings() noexcept;
    const std::vector<NativeBinding>& bindings() const noexcept;

    std::size_t bindingCount() const noexcept;
    bool empty() const noexcept;

    std::size_t addBinding(const NativeBinding& binding);
    std::size_t addBinding(NativeBinding&& binding);

    std::size_t addNativeFunction(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t address,
        std::uint32_t signature_id = 0);

    std::size_t addHostService(
        const std::string& module_name,
        const std::string& symbol_name,
        std::uint64_t handle,
        std::uint32_t signature_id = 0);

    NativeBinding* findBinding(
        const std::string& module_name,
        const std::string& symbol_name) noexcept;

    const NativeBinding* findBinding(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    std::size_t findBindingIndex(
        const std::string& module_name,
        const std::string& symbol_name) const noexcept;

    NativeBridgeResult invoke(
        VMThread& thread,
        const std::string& module_name,
        const std::string& symbol_name,
        const std::vector<VMValue>& arguments) const;

    NativeBridgeResult invoke(
        VMThread& thread,
        const NativeBinding& binding,
        const std::vector<VMValue>& arguments) const;

    void clear() noexcept;

    const std::string& getLastError() const noexcept;
    void clearLastError() noexcept;
    bool hasLastError() const noexcept;

    bool isWellFormed() const noexcept;

private:
    NativeBridgeOptions options_;
    VMContext* context_;
    std::vector<NativeBinding> bindings_;
    std::string last_error_;

    static NativeBridgeResult makeError(
        NativeBridgeStatus status,
        const std::string& message) noexcept;
};

constexpr bool isValidNativeBridgeStatus(NativeBridgeStatus status) noexcept {
    switch (status) {
        case NativeBridgeStatus::Ok:
        case NativeBridgeStatus::InvalidArgument:
        case NativeBridgeStatus::InvalidState:
        case NativeBridgeStatus::NotInitialized:
        case NativeBridgeStatus::SymbolNotFound:
        case NativeBridgeStatus::DuplicateBinding:
        case NativeBridgeStatus::ABIError:
        case NativeBridgeStatus::CallFailed:
        case NativeBridgeStatus::Unsupported:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidNativeSymbolKind(NativeSymbolKind kind) noexcept {
    switch (kind) {
        case NativeSymbolKind::NativeFunction:
        case NativeSymbolKind::HostService:
        case NativeSymbolKind::IntrinsicThunk:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidNativeCallConvention(NativeCallConvention convention) noexcept {
    switch (convention) {
        case NativeCallConvention::CDecl:
        case NativeCallConvention::StdCall:
        case NativeCallConvention::FastCall:
        case NativeCallConvention::VeyraHost:
            return true;
        default:
            return false;
    }
}

const char* toString(NativeBridgeStatus status) noexcept;
const char* toString(NativeSymbolKind kind) noexcept;
const char* toString(NativeCallConvention convention) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_NATIVEBRIDGE_H */