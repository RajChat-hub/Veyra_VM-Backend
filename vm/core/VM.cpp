#include "veyravm/VM.h"

#include <utility>

namespace veyra {
namespace vm {

namespace {

ModuleLoaderResult makeModuleLoaderError(
    ModuleLoaderStatus status,
    const std::string& message) noexcept {
    ModuleLoaderResult result;
    result.status = status;
    result.message = message;
    result.module_index = ModuleImage::kInvalidIndex;
    return result;
}

} /* namespace */

/* ========================================================================= */
/* Construction / destruction                                                */
/* ========================================================================= */

VM::VM() noexcept
    : config_(),
      context_(config_),
      interpreter_(),
      threads_(),
      next_thread_id_(1u),
      errors_() {
    context_.setOwnerVM(this);
}

VM::VM(VMConfig config) noexcept
    : config_(std::move(config)),
      context_(config_),
      interpreter_(),
      threads_(),
      next_thread_id_(1u),
      errors_() {
    context_.setOwnerVM(this);
}

VM::~VM() = default;

/* ========================================================================= */
/* Configuration                                                             */
/* ========================================================================= */

const VMConfig& VM::getConfig() const noexcept {
    return config_;
}

void VM::setConfig(const VMConfig& config) noexcept {
    config_ = config;
    context_.setConfig(config_);
}

/* ========================================================================= */
/* Context / subsystems                                                      */
/* ========================================================================= */

VMContext& VM::context() noexcept {
    return context_;
}

const VMContext& VM::context() const noexcept {
    return context_;
}

ModuleLoader* VM::getModuleLoader() noexcept {
    return context_.getModuleLoader();
}

const ModuleLoader* VM::getModuleLoader() const noexcept {
    return context_.getModuleLoader();
}

NativeBridge* VM::getNativeBridge() noexcept {
    return context_.getNativeBridge();
}

const NativeBridge* VM::getNativeBridge() const noexcept {
    return context_.getNativeBridge();
}

Interpreter* VM::getInterpreter() noexcept {
    return interpreter_.get();
}

const Interpreter* VM::getInterpreter() const noexcept {
    return interpreter_.get();
}

/* ========================================================================= */
/* Lifecycle                                                                 */
/* ========================================================================= */

VMStatus VM::initialize() {
    if (context_.isInitialized()) {
        return VMStatus::AlreadyInitialized;
    }

    if (!isWellFormed(config_)) {
        errors_.add(
            VMErrorCode::InvalidArgument,
            VMErrorSeverity::Error,
            "VM configuration is not well formed.");
        return VMStatus::InvalidArgument;
    }

    context_.setOwnerVM(this);
    context_.setConfig(config_);

    {
        const VMContextStatus status = context_.initialize();
        if (status != VMContextStatus::Ok) {
            errors_.add(
                VMErrorCode::InvalidState,
                VMErrorSeverity::Error,
                context_.hasLastError()
                    ? context_.getLastError()
                    : "VM context initialization failed.");
            return VMStatus::InvalidState;
        }
    }

    try {
        context_.setModuleLoader(std::make_unique<ModuleLoader>());
        if (context_.getModuleLoader() != nullptr) {
            context_.getModuleLoader()->setContext(&context_);
        }

        context_.setNativeBridge(std::make_unique<NativeBridge>());
        if (context_.getNativeBridge() != nullptr) {
            context_.getNativeBridge()->setContext(&context_);
        }

        context_.setDispatcher(std::make_unique<Dispatcher>());
        if (context_.getDispatcher() != nullptr) {
            context_.getDispatcher()->setContext(&context_);
        }

        interpreter_ = std::make_unique<Interpreter>();
        interpreter_->setContext(&context_);
        if (context_.getDispatcher() != nullptr) {
            interpreter_->dispatcher().setContext(&context_);
        }

        context_.setStack(std::make_unique<VMStack>());
        context_.setThread(std::unique_ptr<VMThread>());
    } catch (...) {
        errors_.add(
            VMErrorCode::OutOfMemory,
            VMErrorSeverity::Fatal,
            "Failed to allocate one or more VM subsystems.");
        reset();
        return VMStatus::InternalError;
    }

    next_thread_id_ = 1u;
    threads_.clear();
    clearErrors();

    if (createThreadInternal(0u) == nullptr) {
        errors_.add(
            VMErrorCode::ThreadNotFound,
            VMErrorSeverity::Fatal,
            "Failed to create main VM thread.");
        reset();
        return VMStatus::ThreadCreationFailed;
    }

    return VMStatus::Ok;
}

void VM::reset() noexcept {
    interpreter_.reset();
    threads_.clear();
    next_thread_id_ = 1u;
    context_.reset();
    context_.setOwnerVM(this);
}

bool VM::isInitialized() const noexcept {
    return context_.isInitialized();
}

/* ========================================================================= */
/* Module management                                                         */
/* ========================================================================= */

ModuleLoaderResult VM::loadModuleFromFile(const std::string& file_path) {
    ModuleLoader* loader = getModuleLoader();

    if (!isInitialized()) {
        return makeModuleLoaderError(
            ModuleLoaderStatus::NotInitialized,
            "VM is not initialized.");
    }

    if (loader == nullptr) {
        errors_.add(
            VMErrorCode::InvalidState,
            VMErrorSeverity::Error,
            "Module loader is not available.");
        return makeModuleLoaderError(
            ModuleLoaderStatus::InvalidState,
            "Module loader is not available.");
    }

    ModuleLoaderResult result = loader->loadFromFile(file_path);
    if (!result.ok()) {
        errors_.add(
            VMErrorCode::ModuleNotFound,
            VMErrorSeverity::Error,
            result.message.empty() ? "Failed to load module from file." : result.message);
    }

    return result;
}

ModuleLoaderResult VM::loadModuleFromBuffer(
    const std::vector<std::uint8_t>& buffer,
    const std::string& logical_name) {
    ModuleLoader* loader = getModuleLoader();

    if (!isInitialized()) {
        return makeModuleLoaderError(
            ModuleLoaderStatus::NotInitialized,
            "VM is not initialized.");
    }

    if (loader == nullptr) {
        errors_.add(
            VMErrorCode::InvalidState,
            VMErrorSeverity::Error,
            "Module loader is not available.");
        return makeModuleLoaderError(
            ModuleLoaderStatus::InvalidState,
            "Module loader is not available.");
    }

    ModuleLoaderResult result = loader->loadFromBuffer(buffer, logical_name);
    if (!result.ok()) {
        errors_.add(
            VMErrorCode::InvalidModuleImage,
            VMErrorSeverity::Error,
            result.message.empty() ? "Failed to load module from buffer." : result.message);
    }

    return result;
}

ModuleImage* VM::findModuleByName(const std::string& module_name) noexcept {
    ModuleLoader* loader = getModuleLoader();
    return loader != nullptr ? loader->findModuleByName(module_name) : nullptr;
}

const ModuleImage* VM::findModuleByName(const std::string& module_name) const noexcept {
    const ModuleLoader* loader = getModuleLoader();
    return loader != nullptr ? loader->findModuleByName(module_name) : nullptr;
}

ModuleImage* VM::getModule(std::size_t index) noexcept {
    ModuleLoader* loader = getModuleLoader();
    return loader != nullptr ? loader->getModule(index) : nullptr;
}

const ModuleImage* VM::getModule(std::size_t index) const noexcept {
    const ModuleLoader* loader = getModuleLoader();
    return loader != nullptr ? loader->getModule(index) : nullptr;
}

std::size_t VM::moduleCount() const noexcept {
    const ModuleLoader* loader = getModuleLoader();
    return loader != nullptr ? loader->moduleCount() : 0u;
}

/* ========================================================================= */
/* Thread management                                                         */
/* ========================================================================= */

VMThread* VM::createThread() {
    return createThread(next_thread_id_++);
}

VMThread* VM::createThread(std::uint32_t thread_id) {
    if (!isInitialized()) {
        errors_.add(
            VMErrorCode::NotInitialized,
            VMErrorSeverity::Error,
            "Cannot create thread before VM initialization.");
        return nullptr;
    }

    for (const auto& thread : threads_) {
        if (thread != nullptr && thread->getThreadId() == thread_id) {
            errors_.add(
                VMErrorCode::DuplicateModule,
                VMErrorSeverity::Error,
                "A VM thread with the requested id already exists.");
            return nullptr;
        }
    }

    return createThreadInternal(thread_id);
}

bool VM::destroyThread(std::uint32_t thread_id) noexcept {
    for (auto it = threads_.begin(); it != threads_.end(); ++it) {
        if (*it != nullptr && (*it)->getThreadId() == thread_id) {
            if (context_.getThread() == it->get()) {
                context_.setThread(std::unique_ptr<VMThread>());
            }
            threads_.erase(it);
            context_.noteThreadStopped();
            return true;
        }
    }

    return false;
}

VMThread* VM::getThread(std::uint32_t thread_id) noexcept {
    for (auto& thread : threads_) {
        if (thread != nullptr && thread->getThreadId() == thread_id) {
            return thread.get();
        }
    }
    return nullptr;
}

const VMThread* VM::getThread(std::uint32_t thread_id) const noexcept {
    for (const auto& thread : threads_) {
        if (thread != nullptr && thread->getThreadId() == thread_id) {
            return thread.get();
        }
    }
    return nullptr;
}

VMThread* VM::getMainThread() noexcept {
    return getThread(0u);
}

const VMThread* VM::getMainThread() const noexcept {
    return getThread(0u);
}

std::size_t VM::threadCount() const noexcept {
    return threads_.size();
}

/* ========================================================================= */
/* Execution                                                                 */
/* ========================================================================= */

VMRunResult VM::run() {
    return runMainThread();
}

VMRunResult VM::runMainThread() {
    return runThread(0u);
}

VMRunResult VM::runThread(std::uint32_t thread_id) {
    VMThread* thread = getThread(thread_id);

    if (!isInitialized()) {
        return makeError(VMStatus::NotInitialized, "VM is not initialized.");
    }

    if (thread == nullptr) {
        errors_.add(
            VMErrorCode::ThreadNotFound,
            VMErrorSeverity::Error,
            "Requested VM thread was not found.");
        return makeError(VMStatus::ThreadCreationFailed, "Thread not found.");
    }

    if (interpreter_ == nullptr) {
        errors_.add(
            VMErrorCode::InvalidState,
            VMErrorSeverity::Error,
            "Interpreter subsystem is not available.");
        return makeError(VMStatus::ExecutionFailed, "Interpreter is not available.");
    }

    InterpreterResult ir = interpreter_->run(*thread);

    VMRunResult result;
    result.interpreter_result = ir;
    result.executed_steps = ir.steps_executed;
    result.exit_code = thread->getExitCode();
    result.message = ir.message;

    if (ir.status == InterpreterStatus::Ok ||
        ir.status == InterpreterStatus::Halted ||
        ir.status == InterpreterStatus::Terminated) {
        result.status = VMStatus::Ok;
    } else {
        result.status = VMStatus::ExecutionFailed;
        errors_.add(
            VMErrorCode::RuntimeFailure,
            VMErrorSeverity::Error,
            ir.message.empty() ? "Interpreter execution failed." : ir.message);
    }

    context_.setLastExitCode(result.exit_code);
    return result;
}

VMRunResult VM::stepThread(std::uint32_t thread_id) {
    VMThread* thread = getThread(thread_id);

    if (!isInitialized()) {
        return makeError(VMStatus::NotInitialized, "VM is not initialized.");
    }

    if (thread == nullptr) {
        errors_.add(
            VMErrorCode::ThreadNotFound,
            VMErrorSeverity::Error,
            "Requested VM thread was not found.");
        return makeError(VMStatus::ThreadCreationFailed, "Thread not found.");
    }

    if (interpreter_ == nullptr) {
        errors_.add(
            VMErrorCode::InvalidState,
            VMErrorSeverity::Error,
            "Interpreter subsystem is not available.");
        return makeError(VMStatus::ExecutionFailed, "Interpreter is not available.");
    }

    InterpreterResult ir = interpreter_->step(*thread);

    VMRunResult result;
    result.interpreter_result = ir;
    result.executed_steps = ir.steps_executed;
    result.exit_code = thread->getExitCode();
    result.message = ir.message;

    if (ir.status == InterpreterStatus::Ok ||
        ir.status == InterpreterStatus::Halted ||
        ir.status == InterpreterStatus::Terminated) {
        result.status = VMStatus::Ok;
    } else {
        result.status = VMStatus::ExecutionFailed;
        errors_.add(
            VMErrorCode::RuntimeFailure,
            VMErrorSeverity::Error,
            ir.message.empty() ? "Interpreter step failed." : ir.message);
    }

    context_.setLastExitCode(result.exit_code);
    return result;
}

/* ========================================================================= */
/* Diagnostics                                                               */
/* ========================================================================= */

VMErrorState& VM::errors() noexcept {
    return errors_;
}

const VMErrorState& VM::errors() const noexcept {
    return errors_;
}

void VM::clearErrors() noexcept {
    errors_.clear();
}

bool VM::hasErrors() const noexcept {
    return errors_.hasErrors();
}

/* ========================================================================= */
/* Static helpers                                                            */
/* ========================================================================= */

VMRunResult VM::runModuleFromFile(
    const std::string& file_path,
    const VMConfig& config) {
    VM vm(config);

    VMStatus init_status = vm.initialize();
    if (init_status != VMStatus::Ok) {
        return makeError(init_status, "Failed to initialize VM.");
    }

    ModuleLoaderResult load_result = vm.loadModuleFromFile(file_path);
    if (!load_result.ok()) {
        return makeError(VMStatus::ModuleLoadFailed, load_result.message);
    }

    return vm.run();
}

VMRunResult VM::runModuleFromBuffer(
    const std::vector<std::uint8_t>& buffer,
    const std::string& logical_name,
    const VMConfig& config) {
    VM vm(config);

    VMStatus init_status = vm.initialize();
    if (init_status != VMStatus::Ok) {
        return makeError(init_status, "Failed to initialize VM.");
    }

    ModuleLoaderResult load_result = vm.loadModuleFromBuffer(buffer, logical_name);
    if (!load_result.ok()) {
        return makeError(VMStatus::ModuleLoadFailed, load_result.message);
    }

    return vm.run();
}

/* ========================================================================= */
/* Private helpers                                                           */
/* ========================================================================= */

VMRunResult VM::makeError(
    VMStatus status,
    const std::string& message) noexcept {
    VMRunResult result;
    result.status = status;
    result.message = message;
    result.exit_code = 0u;
    result.executed_steps = 0u;
    return result;
}

VMThread* VM::createThreadInternal(std::uint32_t thread_id) {
    try {
        auto thread = std::make_unique<VMThread>(thread_id);
        thread->setContext(&context_);
        if (context_.getStack() != nullptr) {
            thread->setStack(context_.getStack());
        }
        thread->setStatus(VMThreadStatus::Ready);

        VMThread* thread_ptr = thread.get();
        threads_.push_back(std::move(thread));

        if (thread_id == 0u && context_.getThread() == nullptr) {
            context_.setThread(std::make_unique<VMThread>(*thread_ptr));
        }

        context_.noteThreadStarted();
        return thread_ptr;
    } catch (...) {
        errors_.add(
            VMErrorCode::OutOfMemory,
            VMErrorSeverity::Fatal,
            "Failed to allocate VM thread.");
        return nullptr;
    }
}

/* ========================================================================= */
/* Top-level helpers                                                         */
/* ========================================================================= */

const char* toString(VMStatus status) noexcept {
    switch (status) {
        case VMStatus::Ok:
            return "ok";
        case VMStatus::InvalidArgument:
            return "invalid-argument";
        case VMStatus::InvalidState:
            return "invalid-state";
        case VMStatus::NotInitialized:
            return "not-initialized";
        case VMStatus::AlreadyInitialized:
            return "already-initialized";
        case VMStatus::RuntimeInitializationFailed:
            return "runtime-initialization-failed";
        case VMStatus::LoaderInitializationFailed:
            return "loader-initialization-failed";
        case VMStatus::ExecutionFailed:
            return "execution-failed";
        case VMStatus::VerificationFailed:
            return "verification-failed";
        case VMStatus::ModuleLoadFailed:
            return "module-load-failed";
        case VMStatus::ThreadCreationFailed:
            return "thread-creation-failed";
        case VMStatus::NativeBridgeFailed:
            return "native-bridge-failed";
        case VMStatus::InternalError:
            return "internal-error";
        default:
            return "unknown";
    }
}

const char* getVMVersionString() noexcept {
    return VM_VERSION_STRING;
}

const char* getVMName() noexcept {
    return VM_NAME;
}

const char* getVMShortName() noexcept {
    return VM_SHORT_NAME;
}

} /* namespace vm */
} /* namespace veyra */
