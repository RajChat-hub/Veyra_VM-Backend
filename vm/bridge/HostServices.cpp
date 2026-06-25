/*
 * Veyra Virtual Machine
 * HostServices.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/NativeBridge.h"
#include "veyravm/VMContext.h"
#include "veyravm/VMThread.h"
#include "veyravm/VMValue.h"

#include "veyravm/ModuleLoader.h"
#include "veyravm/ModuleImage.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal host-service status                                              */
/* ========================================================================= */

enum class HostServiceStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    ContextUnavailable,
    RegistrationFailed,
    NotFound,
    CallFailed
};

struct HostServiceResult {
    HostServiceStatus status;
    std::string message;
    VMValue return_value;

    HostServiceResult() noexcept
        : status(HostServiceStatus::Ok),
          message(),
          return_value() {}

    bool ok() const noexcept {
        return status == HostServiceStatus::Ok;
    }
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

static HostServiceResult makeError(
    HostServiceStatus status,
    const std::string& message) noexcept {
    HostServiceResult result;
    result.status = status;
    result.message = message;
    return result;
}

static NativeBridgeStatus hostSvcPanic(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)thread;

    if (!arguments.empty()) {
        const VMValue& first = arguments.front();
        if (first.getKind() == VMValueKind::I32) {
            context.setLastExitCode(static_cast<std::size_t>(first.asI32()));
        } else if (first.getKind() == VMValueKind::U32) {
            context.setLastExitCode(static_cast<std::size_t>(first.asU32()));
        }
    }

    out_result = VMValue::makeVoid();
    return NativeBridgeStatus::CallFailed;
}

static NativeBridgeStatus hostSvcAbort(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)arguments;
    context.noteTrap();
    thread.setPendingSignal(VMThreadSignal::Terminate);
    thread.setStatus(VMThreadStatus::Failed);
    out_result = VMValue::makeVoid();
    return NativeBridgeStatus::CallFailed;
}

static NativeBridgeStatus hostSvcYield(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)context;
    (void)arguments;

    thread.setPendingSignal(VMThreadSignal::Yield);
    thread.noteYield();
    out_result = VMValue::makeVoid();
    return NativeBridgeStatus::Ok;
}

static NativeBridgeStatus hostSvcThreadId(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)context;
    (void)arguments;
    out_result = VMValue::makeU32(thread.getThreadId());
    return NativeBridgeStatus::Ok;
}

static NativeBridgeStatus hostSvcModuleCount(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)thread;
    (void)arguments;

    const ModuleLoader* loader = context.getModuleLoader();
    if (loader == nullptr) {
        return NativeBridgeStatus::InvalidState;
    }

    out_result = VMValue::makeU64(
        static_cast<std::uint64_t>(loader->moduleCount()));
    return NativeBridgeStatus::Ok;
}

static NativeBridgeStatus hostSvcHasModule(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)thread;

    if (arguments.empty()) {
        return NativeBridgeStatus::InvalidArgument;
    }

    const ModuleLoader* loader = context.getModuleLoader();
    if (loader == nullptr) {
        return NativeBridgeStatus::InvalidState;
    }

    bool found = false;

    if (arguments.front().getKind() == VMValueKind::U32) {
        const std::uint32_t module_id = arguments.front().asU32();
        found = loader->getModule(module_id) != nullptr;
    } else if (arguments.front().getKind() == VMValueKind::I32) {
        const std::int32_t module_id = arguments.front().asI32();
        found = module_id >= 0 &&
                loader->getModule(static_cast<std::size_t>(module_id)) != nullptr;
    } else {
        return NativeBridgeStatus::InvalidArgument;
    }

    out_result = VMValue::makeBool(found);
    return NativeBridgeStatus::Ok;
}

static NativeBridgeStatus hostSvcCurrentModuleId(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)context;
    (void)arguments;
    out_result = VMValue::makeU32(thread.getCurrentModuleId());
    return NativeBridgeStatus::Ok;
}

static NativeBridgeStatus hostSvcCurrentFunctionIndex(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)context;
    (void)arguments;
    out_result = VMValue::makeU32(thread.getCurrentFunctionIndex());
    return NativeBridgeStatus::Ok;
}

static NativeBridgeStatus hostSvcInstructionPointer(
    VMContext& context,
    VMThread& thread,
    const std::vector<VMValue>& arguments,
    VMValue& out_result) {
    (void)context;
    (void)arguments;
    out_result = VMValue::makeU64(
        static_cast<std::uint64_t>(thread.getInstructionPointer()));
    return NativeBridgeStatus::Ok;
}

static bool registerService(
    NativeBridge& bridge,
    const std::string& module_name,
    const std::string& symbol_name,
    NativeBridgeFunction function_ptr,
    std::uint32_t signature_id = 0u) {
    const std::size_t index = bridge.addHostService(
        module_name,
        symbol_name,
        static_cast<std::uint64_t>(
            reinterpret_cast<std::uintptr_t>(function_ptr)),
        signature_id);

    return index != static_cast<std::size_t>(-1);
}

static bool registerDefaultCoreServices(NativeBridge& bridge) {
    bool ok = true;

    ok = registerService(bridge, "sys.host", "panic", &hostSvcPanic) && ok;
    ok = registerService(bridge, "sys.host", "abort", &hostSvcAbort) && ok;
    ok = registerService(bridge, "sys.host", "yield", &hostSvcYield) && ok;
    ok = registerService(bridge, "sys.host", "thread_id", &hostSvcThreadId) && ok;

    ok = registerService(bridge, "sys.host", "module_count", &hostSvcModuleCount) && ok;
    ok = registerService(bridge, "sys.host", "has_module", &hostSvcHasModule) && ok;
    ok = registerService(bridge, "sys.host", "current_module_id", &hostSvcCurrentModuleId) && ok;
    ok = registerService(bridge, "sys.host", "current_function_index", &hostSvcCurrentFunctionIndex) && ok;
    ok = registerService(bridge, "sys.host", "instruction_pointer", &hostSvcInstructionPointer) && ok;

    return ok;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by bridge pipeline                           */
/* ========================================================================= */

/*
 * No public HostServices.h exists yet in the current tree.
 * These helpers provide registration and invocation glue for built-in VM host
 * services, ready for integration by VM.cpp / NativeBridge.cpp bootstrap code.
 */

HostServiceResult vmRegisterDefaultHostServices(
    VMContext& context) {
    NativeBridge* bridge = context.getNativeBridge();
    if (bridge == nullptr) {
        return makeError(
            HostServiceStatus::ContextUnavailable,
            "Native bridge is not available.");
    }

    if (!registerDefaultCoreServices(*bridge)) {
        return makeError(
            HostServiceStatus::RegistrationFailed,
            "Failed to register one or more default host services.");
    }

    HostServiceResult result;
    result.status = HostServiceStatus::Ok;
    return result;
}

HostServiceResult vmRegisterHostService(
    VMContext& context,
    const std::string& module_name,
    const std::string& symbol_name,
    NativeBridgeFunction function_ptr,
    std::uint32_t signature_id) {
    if (module_name.empty() || symbol_name.empty() || function_ptr == nullptr) {
        return makeError(
            HostServiceStatus::InvalidArgument,
            "Host service registration arguments are invalid.");
    }

    NativeBridge* bridge = context.getNativeBridge();
    if (bridge == nullptr) {
        return makeError(
            HostServiceStatus::ContextUnavailable,
            "Native bridge is not available.");
    }

    if (!registerService(
            *bridge,
            module_name,
            symbol_name,
            function_ptr,
            signature_id)) {
        return makeError(
            HostServiceStatus::RegistrationFailed,
            "Failed to register host service binding.");
    }

    HostServiceResult result;
    result.status = HostServiceStatus::Ok;
    return result;
}

HostServiceResult vmInvokeHostService(
    VMContext& context,
    VMThread& thread,
    const std::string& module_name,
    const std::string& symbol_name,
    const std::vector<VMValue>& arguments) {
    NativeBridge* bridge = context.getNativeBridge();
    if (bridge == nullptr) {
        return makeError(
            HostServiceStatus::ContextUnavailable,
            "Native bridge is not available.");
    }

    NativeBridgeResult bridge_result =
        bridge->invoke(thread, module_name, symbol_name, arguments);

    if (!bridge_result.ok()) {
        return makeError(
            HostServiceStatus::CallFailed,
            bridge_result.message.empty()
                ? "Host service invocation failed."
                : bridge_result.message);
    }

    HostServiceResult result;
    result.status = HostServiceStatus::Ok;
    result.return_value = bridge_result.return_value;
    return result;
}

bool vmHasHostService(
    const VMContext& context,
    const std::string& module_name,
    const std::string& symbol_name) noexcept {
    const NativeBridge* bridge = context.getNativeBridge();
    if (bridge == nullptr) {
        return false;
    }

    return bridge->findBinding(module_name, symbol_name) != nullptr;
}

const char* vmHostServiceStatusString(
    HostServiceStatus status) noexcept {
    switch (status) {
        case HostServiceStatus::Ok:
            return "ok";
        case HostServiceStatus::InvalidArgument:
            return "invalid-argument";
        case HostServiceStatus::InvalidState:
            return "invalid-state";
        case HostServiceStatus::ContextUnavailable:
            return "context-unavailable";
        case HostServiceStatus::RegistrationFailed:
            return "registration-failed";
        case HostServiceStatus::NotFound:
            return "not-found";
        case HostServiceStatus::CallFailed:
            return "call-failed";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */