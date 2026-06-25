#include "veyra/Backend/BackendContext.h"

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

BackendContext::BackendContext() noexcept
    : options_(),
      vir_module_(nullptr),
      vvm_module_(nullptr),
      owned_vvm_module_(),
      initialized_(false),
      last_error_() {}

BackendContext::BackendContext(BackendOptions options) noexcept
    : options_(options),
      vir_module_(nullptr),
      vvm_module_(nullptr),
      owned_vvm_module_(),
      initialized_(false),
      last_error_() {}

/* ========================================================================= */
/* Options                                                                   */
/* ========================================================================= */

const BackendOptions& BackendContext::getOptions() const noexcept {
    return options_;
}

void BackendContext::setOptions(const BackendOptions& options) noexcept {
    options_ = options;
}

BackendKind BackendContext::getBackendKind() const noexcept {
    return options_.kind;
}

/* ========================================================================= */
/* Lifecycle                                                                 */
/* ========================================================================= */

BackendContextStatus BackendContext::initialize() noexcept {
    if (initialized_) {
        return BackendContextStatus::AlreadyInitialized;
    }

    if (!isWellFormed(options_)) {
        last_error_ = "BackendOptions not well formed";
        return BackendContextStatus::InvalidArgument;
    }

    initialized_ = true;
    return BackendContextStatus::Ok;
}

void BackendContext::reset() noexcept {
    vir_module_ = nullptr;
    vvm_module_ = nullptr;
    owned_vvm_module_.reset();
    initialized_ = false;
    last_error_.clear();
}

bool BackendContext::isInitialized() const noexcept {
    return initialized_;
}

/* ========================================================================= */
/* Module binding                                                            */
/* ========================================================================= */

void BackendContext::attachVIRModule(const vir::VIRModule* module) noexcept {
    vir_module_ = module;
}

void BackendContext::attachVVMModule(const vvm::VVMModule* module) noexcept {
    vvm_module_ = module;
}

const vir::VIRModule* BackendContext::getVIRModule() const noexcept {
    return vir_module_;
}

const vvm::VVMModule* BackendContext::getVVMModule() const noexcept {
    return vvm_module_;
}

bool BackendContext::hasVIRModule() const noexcept {
    return vir_module_ != nullptr;
}

bool BackendContext::hasVVMModule() const noexcept {
    return vvm_module_ != nullptr;
}

/* ========================================================================= */
/* Working state                                                             */
/* ========================================================================= */

vvm::VVMModule& BackendContext::mutableVVMModule() noexcept {
    if (!owned_vvm_module_) {
        owned_vvm_module_ = std::make_unique<vvm::VVMModule>();
    }
    return *owned_vvm_module_;
}

const vvm::VVMModule& BackendContext::getMutableVVMModule() const noexcept {
    return *owned_vvm_module_;
}

bool BackendContext::hasMutableVVMModule() const noexcept {
    return static_cast<bool>(owned_vvm_module_);
}

void BackendContext::clearMutableVVMModule() noexcept {
    owned_vvm_module_.reset();
}

/* ========================================================================= */
/* Diagnostics                                                               */
/* ========================================================================= */

void BackendContext::setLastError(const std::string& message) {
    last_error_ = message;
}

const std::string& BackendContext::getLastError() const noexcept {
    return last_error_;
}

void BackendContext::clearError() noexcept {
    last_error_.clear();
}

bool BackendContext::hasError() const noexcept {
    return !last_error_.empty();
}

} /* namespace backend */
} /* namespace veyra */