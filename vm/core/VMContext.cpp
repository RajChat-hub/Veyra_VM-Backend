#include "veyravm/VMContext.h"

#include "veyravm/Dispatcher.h"
#include "veyravm/ModuleLoader.h"
#include "veyravm/NativeBridge.h"
#include "veyravm/VMStack.h"
#include "veyravm/VMThread.h"

#include "veyra_runtime/runtime.h"

#include <utility>

namespace veyra {
namespace vm {

void RuntimeContextDeleter::operator()(veyra_runtime_context* context) const noexcept {
    if (context != nullptr) {
        veyra_runtime_shutdown(context);
    }
}

VMContext::VMContext() noexcept
    : config_(),
      stats_(),
      owner_vm_(nullptr),
      runtime_context_(),
      stack_(),
      thread_(),
      module_loader_(),
      native_bridge_(),
      dispatcher_(),
      initialized_(false),
      last_error_() {}

VMContext::VMContext(VMConfig config) noexcept
    : config_(std::move(config)),
      stats_(),
      owner_vm_(nullptr),
      runtime_context_(),
      stack_(),
      thread_(),
      module_loader_(),
      native_bridge_(),
      dispatcher_(),
      initialized_(false),
      last_error_() {}

VMContext::~VMContext() = default;

const VMConfig& VMContext::getConfig() const noexcept {
    return config_;
}

void VMContext::setConfig(const VMConfig& config) noexcept {
    config_ = config;
}

const VMContextStats& VMContext::getStats() const noexcept {
    return stats_;
}

void VMContext::resetStats() noexcept {
    stats_ = VMContextStats();
}

VMContextStatus VMContext::initialize() {
    if (initialized_) {
        return VMContextStatus::AlreadyInitialized;
    }

    if (!isWellFormed(config_)) {
        last_error_ = "VM context configuration is not well formed.";
        return VMContextStatus::InvalidArgument;
    }

    initialized_ = true;
    clearLastError();
    return VMContextStatus::Ok;
}

void VMContext::reset() noexcept {
    dispatcher_.reset();
    native_bridge_.reset();
    module_loader_.reset();
    thread_.reset();
    stack_.reset();
    runtime_context_.reset();

    initialized_ = false;
    resetStats();
    clearLastError();
}

bool VMContext::isInitialized() const noexcept {
    return initialized_;
}

void VMContext::setOwnerVM(VM* owner) noexcept {
    owner_vm_ = owner;
}

VM* VMContext::getOwnerVM() noexcept {
    return owner_vm_;
}

const VM* VMContext::getOwnerVM() const noexcept {
    return owner_vm_;
}

veyra_runtime_context* VMContext::getRuntimeContext() noexcept {
    return runtime_context_.get();
}

const veyra_runtime_context* VMContext::getRuntimeContext() const noexcept {
    return runtime_context_.get();
}

void VMContext::setRuntimeContext(RuntimeContextPtr runtime_context) noexcept {
    runtime_context_ = std::move(runtime_context);
}

RuntimeContextPtr VMContext::releaseRuntimeContext() noexcept {
    return std::move(runtime_context_);
}

bool VMContext::hasRuntimeContext() const noexcept {
    return static_cast<bool>(runtime_context_);
}

VMStack* VMContext::getStack() noexcept {
    return stack_.get();
}

const VMStack* VMContext::getStack() const noexcept {
    return stack_.get();
}

void VMContext::setStack(std::unique_ptr<VMStack> stack) noexcept {
    stack_ = std::move(stack);
}

std::unique_ptr<VMStack> VMContext::releaseStack() noexcept {
    return std::move(stack_);
}

bool VMContext::hasStack() const noexcept {
    return static_cast<bool>(stack_);
}

VMThread* VMContext::getThread() noexcept {
    return thread_.get();
}

const VMThread* VMContext::getThread() const noexcept {
    return thread_.get();
}

void VMContext::setThread(std::unique_ptr<VMThread> thread) noexcept {
    thread_ = std::move(thread);
}

std::unique_ptr<VMThread> VMContext::releaseThread() noexcept {
    return std::move(thread_);
}

bool VMContext::hasThread() const noexcept {
    return static_cast<bool>(thread_);
}

ModuleLoader* VMContext::getModuleLoader() noexcept {
    return module_loader_.get();
}

const ModuleLoader* VMContext::getModuleLoader() const noexcept {
    return module_loader_.get();
}

void VMContext::setModuleLoader(std::unique_ptr<ModuleLoader> loader) noexcept {
    module_loader_ = std::move(loader);
}

std::unique_ptr<ModuleLoader> VMContext::releaseModuleLoader() noexcept {
    return std::move(module_loader_);
}

bool VMContext::hasModuleLoader() const noexcept {
    return static_cast<bool>(module_loader_);
}

NativeBridge* VMContext::getNativeBridge() noexcept {
    return native_bridge_.get();
}

const NativeBridge* VMContext::getNativeBridge() const noexcept {
    return native_bridge_.get();
}

void VMContext::setNativeBridge(std::unique_ptr<NativeBridge> bridge) noexcept {
    native_bridge_ = std::move(bridge);
}

std::unique_ptr<NativeBridge> VMContext::releaseNativeBridge() noexcept {
    return std::move(native_bridge_);
}

bool VMContext::hasNativeBridge() const noexcept {
    return static_cast<bool>(native_bridge_);
}

Dispatcher* VMContext::getDispatcher() noexcept {
    return dispatcher_.get();
}

const Dispatcher* VMContext::getDispatcher() const noexcept {
    return dispatcher_.get();
}

void VMContext::setDispatcher(std::unique_ptr<Dispatcher> dispatcher) noexcept {
    dispatcher_ = std::move(dispatcher);
}

std::unique_ptr<Dispatcher> VMContext::releaseDispatcher() noexcept {
    return std::move(dispatcher_);
}

bool VMContext::hasDispatcher() const noexcept {
    return static_cast<bool>(dispatcher_);
}

void VMContext::setLastError(const std::string& message) {
    last_error_ = message;
}

void VMContext::setLastError(std::string&& message) {
    last_error_ = std::move(message);
}

const std::string& VMContext::getLastError() const noexcept {
    return last_error_;
}

void VMContext::clearLastError() noexcept {
    last_error_.clear();
}

bool VMContext::hasLastError() const noexcept {
    return !last_error_.empty();
}

void VMContext::noteLoadedModule() noexcept {
    ++stats_.loaded_module_count;
}

void VMContext::noteUnloadedModule() noexcept {
    if (stats_.loaded_module_count > 0) {
        --stats_.loaded_module_count;
    }
}

void VMContext::noteThreadStarted() noexcept {
    ++stats_.active_thread_count;
}

void VMContext::noteThreadStopped() noexcept {
    if (stats_.active_thread_count > 0) {
        --stats_.active_thread_count;
    }
}

void VMContext::noteInstructionExecuted(std::size_t count) noexcept {
    stats_.executed_instruction_count += count;
}

void VMContext::noteTrap() noexcept {
    ++stats_.trap_count;
}

void VMContext::setLastExitCode(std::size_t exit_code) noexcept {
    stats_.last_exit_code = exit_code;
}

const char* toString(VMContextStatus status) noexcept {
    switch (status) {
        case VMContextStatus::Ok:
            return "ok";
        case VMContextStatus::InvalidArgument:
            return "invalid-argument";
        case VMContextStatus::InvalidState:
            return "invalid-state";
        case VMContextStatus::AlreadyInitialized:
            return "already-initialized";
        case VMContextStatus::NotInitialized:
            return "not-initialized";
        case VMContextStatus::RuntimeInitializationFailed:
            return "runtime-initialization-failed";
        case VMContextStatus::LoaderInitializationFailed:
            return "loader-initialization-failed";
        case VMContextStatus::StackInitializationFailed:
            return "stack-initialization-failed";
        case VMContextStatus::NativeBridgeInitializationFailed:
            return "native-bridge-initialization-failed";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */
