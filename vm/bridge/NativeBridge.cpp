#include "veyravm/NativeBridge.h"

#include "veyravm/VMContext.h"
#include "veyravm/VMThread.h"

#include <utility>

namespace veyra {
namespace vm {

NativeBridge::NativeBridge() noexcept
    : options_(),
      context_(nullptr),
      bindings_(),
      last_error_() {}

NativeBridge::NativeBridge(NativeBridgeOptions options) noexcept
    : options_(std::move(options)),
      context_(nullptr),
      bindings_(),
      last_error_() {}

const NativeBridgeOptions& NativeBridge::getOptions() const noexcept {
    return options_;
}

void NativeBridge::setOptions(const NativeBridgeOptions& options) noexcept {
    options_ = options;
}

VMContext* NativeBridge::getContext() noexcept {
    return context_;
}

const VMContext* NativeBridge::getContext() const noexcept {
    return context_;
}

void NativeBridge::setContext(VMContext* context) noexcept {
    context_ = context;
}

std::vector<NativeBinding>& NativeBridge::bindings() noexcept {
    return bindings_;
}

const std::vector<NativeBinding>& NativeBridge::bindings() const noexcept {
    return bindings_;
}

std::size_t NativeBridge::bindingCount() const noexcept {
    return bindings_.size();
}

bool NativeBridge::empty() const noexcept {
    return bindings_.empty();
}

std::size_t NativeBridge::addBinding(const NativeBinding& binding) {
    if (!binding.module_name.empty() &&
        !binding.symbol_name.empty() &&
        findBinding(binding.module_name, binding.symbol_name) != nullptr) {
        return static_cast<std::size_t>(-1);
    }

    bindings_.push_back(binding);
    return bindings_.size() - 1u;
}

std::size_t NativeBridge::addBinding(NativeBinding&& binding) {
    if (!binding.module_name.empty() &&
        !binding.symbol_name.empty() &&
        findBinding(binding.module_name, binding.symbol_name) != nullptr) {
        return static_cast<std::size_t>(-1);
    }

    bindings_.push_back(std::move(binding));
    return bindings_.size() - 1u;
}

std::size_t NativeBridge::addNativeFunction(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t address,
    std::uint32_t signature_id) {
    NativeBinding binding;
    binding.kind = NativeSymbolKind::NativeFunction;
    binding.convention = NativeCallConvention::VeyraHost;
    binding.module_name = module_name;
    binding.symbol_name = symbol_name;
    binding.address_or_handle = address;
    binding.signature_id = signature_id;
    binding.required = true;
    binding.resolved = (address != 0u);
    return addBinding(std::move(binding));
}

std::size_t NativeBridge::addHostService(
    const std::string& module_name,
    const std::string& symbol_name,
    std::uint64_t handle,
    std::uint32_t signature_id) {
    NativeBinding binding;
    binding.kind = NativeSymbolKind::HostService;
    binding.convention = NativeCallConvention::VeyraHost;
    binding.module_name = module_name;
    binding.symbol_name = symbol_name;
    binding.address_or_handle = handle;
    binding.signature_id = signature_id;
    binding.required = false;
    binding.resolved = (handle != 0u);
    return addBinding(std::move(binding));
}

NativeBinding* NativeBridge::findBinding(
    const std::string& module_name,
    const std::string& symbol_name) noexcept {
    const std::size_t index = findBindingIndex(module_name, symbol_name);
    if (index == static_cast<std::size_t>(-1)) {
        return nullptr;
    }
    return &bindings_[index];
}

const NativeBinding* NativeBridge::findBinding(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    const std::size_t index = findBindingIndex(module_name, symbol_name);
    if (index == static_cast<std::size_t>(-1)) {
        return nullptr;
    }
    return &bindings_[index];
}

std::size_t NativeBridge::findBindingIndex(
    const std::string& module_name,
    const std::string& symbol_name) const noexcept {
    for (std::size_t i = 0; i < bindings_.size(); ++i) {
        if (bindings_[i].module_name == module_name &&
            bindings_[i].symbol_name == symbol_name) {
            return i;
        }
    }
    return static_cast<std::size_t>(-1);
}

NativeBridgeResult NativeBridge::invoke(
    VMThread& thread,
    const std::string& module_name,
    const std::string& symbol_name,
    const std::vector<VMValue>& arguments) const {
    const NativeBinding* binding = findBinding(module_name, symbol_name);
    if (binding == nullptr) {
        return makeError(
            NativeBridgeStatus::SymbolNotFound,
            "Native binding was not found.");
    }

    return invoke(thread, *binding, arguments);
}

NativeBridgeResult NativeBridge::invoke(
    VMThread& thread,
    const NativeBinding& binding,
    const std::vector<VMValue>& arguments) const {
    (void)arguments;

    if (context_ == nullptr) {
        return makeError(
            NativeBridgeStatus::NotInitialized,
            "Native bridge has no VM context.");
    }

    if (!options_.allow_native_calls &&
        binding.kind == NativeSymbolKind::NativeFunction) {
        return makeError(
            NativeBridgeStatus::Unsupported,
            "Native function calls are disabled.");
    }

    if (!options_.allow_host_services &&
        binding.kind == NativeSymbolKind::HostService) {
        return makeError(
            NativeBridgeStatus::Unsupported,
            "Host service calls are disabled.");
    }

    if (options_.require_resolved_symbols && !binding.resolved) {
        return makeError(
            NativeBridgeStatus::SymbolNotFound,
            "Native binding is not resolved.");
    }

    if (binding.address_or_handle == 0u) {
        return makeError(
            NativeBridgeStatus::InvalidState,
            "Native binding has no target address or handle.");
    }

    if (!isValidNativeSymbolKind(binding.kind)) {
        return makeError(
            NativeBridgeStatus::InvalidArgument,
            "Native binding kind is invalid.");
    }

    if (!isValidNativeCallConvention(binding.convention)) {
        return makeError(
            NativeBridgeStatus::InvalidArgument,
            "Native binding calling convention is invalid.");
    }

    /*
     * Current VeyraHost bridge contract:
     * address_or_handle stores a function pointer compatible with
     * NativeBridgeFunction.
     *
     * For other ABIs/conventions, this layer can later be extended with
     * ABI marshalling shims.
     */
    if (binding.convention != NativeCallConvention::VeyraHost) {
        return makeError(
            NativeBridgeStatus::Unsupported,
            "Only VeyraHost native call convention is currently supported.");
    }

    using Fn = NativeBridgeFunction;
    const Fn fn =
        reinterpret_cast<Fn>(static_cast<std::uintptr_t>(binding.address_or_handle));

    if (fn == nullptr) {
        return makeError(
            NativeBridgeStatus::InvalidState,
            "Native bridge target function pointer is null.");
    }

    VMValue out_result;
    const NativeBridgeStatus call_status =
        fn(*context_, thread, arguments, out_result);

    if (call_status != NativeBridgeStatus::Ok) {
        return makeError(
            call_status,
            "Native bridge target call failed.");
    }

    NativeBridgeResult result;
    result.status = NativeBridgeStatus::Ok;
    result.return_value = std::move(out_result);
    return result;
}

void NativeBridge::clear() noexcept {
    bindings_.clear();
    clearLastError();
}

const std::string& NativeBridge::getLastError() const noexcept {
    return last_error_;
}

void NativeBridge::clearLastError() noexcept {
    last_error_.clear();
}

bool NativeBridge::hasLastError() const noexcept {
    return !last_error_.empty();
}

bool NativeBridge::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < bindings_.size(); ++i) {
        const NativeBinding& binding = bindings_[i];

        if (!isValidNativeSymbolKind(binding.kind)) {
            return false;
        }

        if (!isValidNativeCallConvention(binding.convention)) {
            return false;
        }

        if (binding.module_name.empty() || binding.symbol_name.empty()) {
            return false;
        }

        for (std::size_t j = i + 1; j < bindings_.size(); ++j) {
            if (bindings_[j].module_name == binding.module_name &&
                bindings_[j].symbol_name == binding.symbol_name) {
                return false;
            }
        }
    }

    return true;
}

NativeBridgeResult NativeBridge::makeError(
    NativeBridgeStatus status,
    const std::string& message) noexcept {
    NativeBridgeResult result;
    result.status = status;
    result.message = message;
    return result;
}

const char* toString(NativeBridgeStatus status) noexcept {
    switch (status) {
        case NativeBridgeStatus::Ok:
            return "ok";
        case NativeBridgeStatus::InvalidArgument:
            return "invalid-argument";
        case NativeBridgeStatus::InvalidState:
            return "invalid-state";
        case NativeBridgeStatus::NotInitialized:
            return "not-initialized";
        case NativeBridgeStatus::SymbolNotFound:
            return "symbol-not-found";
        case NativeBridgeStatus::DuplicateBinding:
            return "duplicate-binding";
        case NativeBridgeStatus::ABIError:
            return "abi-error";
        case NativeBridgeStatus::CallFailed:
            return "call-failed";
        case NativeBridgeStatus::Unsupported:
            return "unsupported";
        default:
            return "unknown";
    }
}

const char* toString(NativeSymbolKind kind) noexcept {
    switch (kind) {
        case NativeSymbolKind::Invalid:
            return "invalid";
        case NativeSymbolKind::NativeFunction:
            return "native-function";
        case NativeSymbolKind::HostService:
            return "host-service";
        case NativeSymbolKind::IntrinsicThunk:
            return "intrinsic-thunk";
        default:
            return "unknown";
    }
}

const char* toString(NativeCallConvention convention) noexcept {
    switch (convention) {
        case NativeCallConvention::Invalid:
            return "invalid";
        case NativeCallConvention::CDecl:
            return "cdecl";
        case NativeCallConvention::StdCall:
            return "stdcall";
        case NativeCallConvention::FastCall:
            return "fastcall";
        case NativeCallConvention::VeyraHost:
            return "veyra-host";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */