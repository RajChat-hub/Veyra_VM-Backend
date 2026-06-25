#ifndef VEYRAVM_VM_H
#define VEYRAVM_VM_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/VMConfig.h"
#include "veyravm/VMContext.h"
#include "veyravm/VMFrame.h"
#include "veyravm/VMStack.h"
#include "veyravm/VMValue.h"
#include "veyravm/VMThread.h"
#include "veyravm/ModuleLoader.h"
#include "veyravm/ModuleImage.h"
#include "veyravm/BytecodeReader.h"
#include "veyravm/Verifier.h"
#include "veyravm/Dispatcher.h"
#include "veyravm/Interpreter.h"
#include "veyravm/NativeBridge.h"
#include "veyravm/VMError.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

/* ========================================================================= */
/* VM version contract                                                       */
/* ========================================================================= */

constexpr std::uint16_t VM_VERSION_MAJOR = 0;
constexpr std::uint16_t VM_VERSION_MINOR = 1;
constexpr std::uint16_t VM_VERSION_PATCH = 0;

constexpr const char* VM_VERSION_STRING = "0.1.0";
constexpr const char* VM_NAME = "Veyra Virtual Machine";
constexpr const char* VM_SHORT_NAME = "veyravm";

/* ========================================================================= */
/* VM status                                                                 */
/* ========================================================================= */

enum class VMStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    NotInitialized,
    AlreadyInitialized,
    RuntimeInitializationFailed,
    LoaderInitializationFailed,
    ExecutionFailed,
    VerificationFailed,
    ModuleLoadFailed,
    ThreadCreationFailed,
    NativeBridgeFailed,
    InternalError
};

/* ========================================================================= */
/* VM run result                                                             */
/* ========================================================================= */

struct VMRunResult {
    VMStatus status;
    std::string message;

    std::size_t exit_code;
    std::size_t executed_steps;

    InterpreterResult interpreter_result;

    VMRunResult() noexcept
        : status(VMStatus::Ok),
          message(),
          exit_code(0),
          executed_steps(0),
          interpreter_result() {}

    bool ok() const noexcept {
        return status == VMStatus::Ok;
    }
};

/* ========================================================================= */
/* Main VM                                                                   */
/* ========================================================================= */

class VM {
public:
    VM() noexcept;
    explicit VM(VMConfig config) noexcept;
    ~VM();

    VM(const VM&) = delete;
    VM& operator=(const VM&) = delete;

    VM(VM&&) = delete;
    VM& operator=(VM&&) = delete;

    /* --------------------------------------------------------------------- */
    /* Configuration                                                         */
    /* --------------------------------------------------------------------- */

    const VMConfig& getConfig() const noexcept;
    void setConfig(const VMConfig& config) noexcept;

    /* --------------------------------------------------------------------- */
    /* Context / subsystems                                                  */
    /* --------------------------------------------------------------------- */

    VMContext& context() noexcept;
    const VMContext& context() const noexcept;

    ModuleLoader* getModuleLoader() noexcept;
    const ModuleLoader* getModuleLoader() const noexcept;

    NativeBridge* getNativeBridge() noexcept;
    const NativeBridge* getNativeBridge() const noexcept;

    Interpreter* getInterpreter() noexcept;
    const Interpreter* getInterpreter() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Lifecycle                                                             */
    /* --------------------------------------------------------------------- */

    VMStatus initialize();
    void reset() noexcept;
    bool isInitialized() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Module management                                                     */
    /* --------------------------------------------------------------------- */

    ModuleLoaderResult loadModuleFromFile(const std::string& file_path);
    ModuleLoaderResult loadModuleFromBuffer(
        const std::vector<std::uint8_t>& buffer,
        const std::string& logical_name = std::string());

    ModuleImage* findModuleByName(const std::string& module_name) noexcept;
    const ModuleImage* findModuleByName(const std::string& module_name) const noexcept;

    ModuleImage* getModule(std::size_t index) noexcept;
    const ModuleImage* getModule(std::size_t index) const noexcept;

    std::size_t moduleCount() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Thread management                                                     */
    /* --------------------------------------------------------------------- */

    VMThread* createThread();
    VMThread* createThread(std::uint32_t thread_id);
    bool destroyThread(std::uint32_t thread_id) noexcept;

    VMThread* getThread(std::uint32_t thread_id) noexcept;
    const VMThread* getThread(std::uint32_t thread_id) const noexcept;

    VMThread* getMainThread() noexcept;
    const VMThread* getMainThread() const noexcept;

    std::size_t threadCount() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Execution                                                             */
    /* --------------------------------------------------------------------- */

    VMRunResult run();
    VMRunResult runMainThread();
    VMRunResult runThread(std::uint32_t thread_id);
    VMRunResult stepThread(std::uint32_t thread_id);

    /* --------------------------------------------------------------------- */
    /* Diagnostics                                                           */
    /* --------------------------------------------------------------------- */

    VMErrorState& errors() noexcept;
    const VMErrorState& errors() const noexcept;

    void clearErrors() noexcept;
    bool hasErrors() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Static helpers                                                        */
    /* --------------------------------------------------------------------- */

    static VMRunResult runModuleFromFile(
        const std::string& file_path,
        const VMConfig& config = makeDefaultVMConfig());

    static VMRunResult runModuleFromBuffer(
        const std::vector<std::uint8_t>& buffer,
        const std::string& logical_name = std::string(),
        const VMConfig& config = makeDefaultVMConfig());

private:
    VMConfig config_;
    VMContext context_;
    std::unique_ptr<Interpreter> interpreter_;
    std::vector<std::unique_ptr<VMThread>> threads_;
    std::uint32_t next_thread_id_;
    VMErrorState errors_;

    static VMRunResult makeError(
        VMStatus status,
        const std::string& message) noexcept;

    VMThread* createThreadInternal(std::uint32_t thread_id);
};

constexpr bool isValidVMStatus(VMStatus status) noexcept {
    switch (status) {
        case VMStatus::Ok:
        case VMStatus::InvalidArgument:
        case VMStatus::InvalidState:
        case VMStatus::NotInitialized:
        case VMStatus::AlreadyInitialized:
        case VMStatus::RuntimeInitializationFailed:
        case VMStatus::LoaderInitializationFailed:
        case VMStatus::ExecutionFailed:
        case VMStatus::VerificationFailed:
        case VMStatus::ModuleLoadFailed:
        case VMStatus::ThreadCreationFailed:
        case VMStatus::NativeBridgeFailed:
        case VMStatus::InternalError:
            return true;
        default:
            return false;
    }
}

/* ========================================================================= */
/* Top-level helpers                                                         */
/* ========================================================================= */

inline constexpr bool succeeded(VMStatus status) noexcept {
    return status == VMStatus::Ok;
}

inline VMConfig makeCanonicalVMConfig() noexcept {
    return makeDefaultVMConfig();
}

const char* toString(VMStatus status) noexcept;
const char* getVMVersionString() noexcept;
const char* getVMName() noexcept;
const char* getVMShortName() noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VM_H */