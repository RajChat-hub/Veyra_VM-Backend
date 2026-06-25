#ifndef VEYRAVM_VMCONTEXT_H
#define VEYRAVM_VMCONTEXT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/VMConfig.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

struct veyra_runtime_context;

namespace veyra {
namespace vm {

class VM;
class VMStack;
class VMThread;
class ModuleLoader;
class NativeBridge;
class Dispatcher;
class VMError;

struct RuntimeContextDeleter {
    void operator()(veyra_runtime_context* context) const noexcept;
};

using RuntimeContextPtr =
    std::unique_ptr<veyra_runtime_context, RuntimeContextDeleter>;

enum class VMContextStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    AlreadyInitialized,
    NotInitialized,
    RuntimeInitializationFailed,
    LoaderInitializationFailed,
    StackInitializationFailed,
    NativeBridgeInitializationFailed
};

struct VMContextStats {
    std::size_t loaded_module_count;
    std::size_t active_thread_count;
    std::size_t executed_instruction_count;
    std::size_t trap_count;
    std::size_t last_exit_code;

    VMContextStats() noexcept
        : loaded_module_count(0),
          active_thread_count(0),
          executed_instruction_count(0),
          trap_count(0),
          last_exit_code(0) {}
};

class VMContext {
public:
    VMContext() noexcept;
    explicit VMContext(VMConfig config) noexcept;
    ~VMContext();

    VMContext(const VMContext&) = delete;
    VMContext& operator=(const VMContext&) = delete;

    VMContext(VMContext&&) = delete;
    VMContext& operator=(VMContext&&) = delete;

    const VMConfig& getConfig() const noexcept;
    void setConfig(const VMConfig& config) noexcept;

    const VMContextStats& getStats() const noexcept;
    void resetStats() noexcept;

    VMContextStatus initialize();
    void reset() noexcept;
    bool isInitialized() const noexcept;

    void setOwnerVM(VM* owner) noexcept;
    VM* getOwnerVM() noexcept;
    const VM* getOwnerVM() const noexcept;

    veyra_runtime_context* getRuntimeContext() noexcept;
    const veyra_runtime_context* getRuntimeContext() const noexcept;

    void setRuntimeContext(RuntimeContextPtr runtime_context) noexcept;
    RuntimeContextPtr releaseRuntimeContext() noexcept;
    bool hasRuntimeContext() const noexcept;

    VMStack* getStack() noexcept;
    const VMStack* getStack() const noexcept;

    void setStack(std::unique_ptr<VMStack> stack) noexcept;
    std::unique_ptr<VMStack> releaseStack() noexcept;
    bool hasStack() const noexcept;

    VMThread* getThread() noexcept;
    const VMThread* getThread() const noexcept;

    void setThread(std::unique_ptr<VMThread> thread) noexcept;
    std::unique_ptr<VMThread> releaseThread() noexcept;
    bool hasThread() const noexcept;

    ModuleLoader* getModuleLoader() noexcept;
    const ModuleLoader* getModuleLoader() const noexcept;

    void setModuleLoader(std::unique_ptr<ModuleLoader> loader) noexcept;
    std::unique_ptr<ModuleLoader> releaseModuleLoader() noexcept;
    bool hasModuleLoader() const noexcept;

    NativeBridge* getNativeBridge() noexcept;
    const NativeBridge* getNativeBridge() const noexcept;

    void setNativeBridge(std::unique_ptr<NativeBridge> bridge) noexcept;
    std::unique_ptr<NativeBridge> releaseNativeBridge() noexcept;
    bool hasNativeBridge() const noexcept;

    Dispatcher* getDispatcher() noexcept;
    const Dispatcher* getDispatcher() const noexcept;

    void setDispatcher(std::unique_ptr<Dispatcher> dispatcher) noexcept;
    std::unique_ptr<Dispatcher> releaseDispatcher() noexcept;
    bool hasDispatcher() const noexcept;

    void setLastError(const std::string& message);
    void setLastError(std::string&& message);
    const std::string& getLastError() const noexcept;
    void clearLastError() noexcept;
    bool hasLastError() const noexcept;

    void noteLoadedModule() noexcept;
    void noteUnloadedModule() noexcept;
    void noteThreadStarted() noexcept;
    void noteThreadStopped() noexcept;
    void noteInstructionExecuted(std::size_t count = 1u) noexcept;
    void noteTrap() noexcept;
    void setLastExitCode(std::size_t exit_code) noexcept;

private:
    VMConfig config_;
    VMContextStats stats_;

    VM* owner_vm_;

    RuntimeContextPtr runtime_context_;
    std::unique_ptr<VMStack> stack_;
    std::unique_ptr<VMThread> thread_;
    std::unique_ptr<ModuleLoader> module_loader_;
    std::unique_ptr<NativeBridge> native_bridge_;
    std::unique_ptr<Dispatcher> dispatcher_;

    bool initialized_;
    std::string last_error_;
};

const char* toString(VMContextStatus status) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VMCONTEXT_H */
