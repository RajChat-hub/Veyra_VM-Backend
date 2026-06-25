/*
 * Veyra Virtual Machine
 * ForeignCall.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/NativeBridge.h"
#include "veyravm/VMContext.h"
#include "veyravm/VMThread.h"
#include "veyravm/VMValue.h"

#include "veyra/Interop/ForeignFunction.h"
#include "veyra/Interop/HostBinding.h"
#include "veyra/Interop/ForeignTypes.h"
#include "veyra/Runtime/ABI.h"
#include "veyra/Runtime/Value.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal foreign-call status                                              */
/* ========================================================================= */

enum class ForeignCallStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    ContextUnavailable,
    BindingNotFound,
    SignatureMismatch,
    ABIError,
    MarshallingFailed,
    InvocationFailed,
    Unsupported
};

struct ForeignCallResult {
    ForeignCallStatus status;
    std::string message;
    VMValue return_value;

    ForeignCallResult() noexcept
        : status(ForeignCallStatus::Ok),
          message(),
          return_value() {}

    bool ok() const noexcept {
        return status == ForeignCallStatus::Ok;
    }
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

static ForeignCallResult makeError(
    ForeignCallStatus status,
    const std::string& message) noexcept {
    ForeignCallResult result;
    result.status = status;
    result.message = message;
    return result;
}

static runtime::ValueKind mapVMValueKindToRuntimeKind(
    VMValueKind kind) noexcept {
    switch (kind) {
        case VMValueKind::Void:
            return runtime::ValueKind::Void;
        case VMValueKind::Bool:
            return runtime::ValueKind::Bool;
        case VMValueKind::I8:
            return runtime::ValueKind::I8;
        case VMValueKind::I16:
            return runtime::ValueKind::I16;
        case VMValueKind::I32:
            return runtime::ValueKind::I32;
        case VMValueKind::I64:
            return runtime::ValueKind::I64;
        case VMValueKind::U8:
            return runtime::ValueKind::U8;
        case VMValueKind::U16:
            return runtime::ValueKind::U16;
        case VMValueKind::U32:
            return runtime::ValueKind::U32;
        case VMValueKind::U64:
            return runtime::ValueKind::U64;
        case VMValueKind::F32:
            return runtime::ValueKind::F32;
        case VMValueKind::F64:
            return runtime::ValueKind::F64;
        case VMValueKind::ObjectRef:
            return runtime::ValueKind::ObjectRef;
        case VMValueKind::StringRef:
            return runtime::ValueKind::StringRef;
        case VMValueKind::FunctionRef:
            return runtime::ValueKind::FunctionRef;
        case VMValueKind::TypeRef:
            return runtime::ValueKind::TypeRef;
        case VMValueKind::Null:
            return runtime::ValueKind::Null;
        case VMValueKind::Handle:
            return runtime::ValueKind::U64;
        default:
            return runtime::ValueKind::Invalid;
    }
}

static VMValueKind mapRuntimeValueKindToVMKind(
    runtime::ValueKind kind) noexcept {
    switch (kind) {
        case runtime::ValueKind::Void:
            return VMValueKind::Void;
        case runtime::ValueKind::Bool:
            return VMValueKind::Bool;
        case runtime::ValueKind::I8:
            return VMValueKind::I8;
        case runtime::ValueKind::I16:
            return VMValueKind::I16;
        case runtime::ValueKind::I32:
            return VMValueKind::I32;
        case runtime::ValueKind::I64:
            return VMValueKind::I64;
        case runtime::ValueKind::U8:
            return VMValueKind::U8;
        case runtime::ValueKind::U16:
            return VMValueKind::U16;
        case runtime::ValueKind::U32:
            return VMValueKind::U32;
        case runtime::ValueKind::U64:
            return VMValueKind::U64;
        case runtime::ValueKind::F32:
            return VMValueKind::F32;
        case runtime::ValueKind::F64:
            return VMValueKind::F64;
        case runtime::ValueKind::ObjectRef:
            return VMValueKind::ObjectRef;
        case runtime::ValueKind::StringRef:
            return VMValueKind::StringRef;
        case runtime::ValueKind::FunctionRef:
            return VMValueKind::FunctionRef;
        case runtime::ValueKind::TypeRef:
            return VMValueKind::TypeRef;
        case runtime::ValueKind::Null:
            return VMValueKind::Null;
        default:
            return VMValueKind::Invalid;
    }
}

static runtime::Value makeRuntimeValueFromVMValue(
    const VMValue& input) noexcept {
    switch (input.getKind()) {
        case VMValueKind::Void:
            return runtime::Value::makeVoid();
        case VMValueKind::Bool:
            return runtime::Value::makeBool(input.asBool());
        case VMValueKind::I8:
            return runtime::Value::makeI8(input.asI8());
        case VMValueKind::I16:
            return runtime::Value::makeI16(input.asI16());
        case VMValueKind::I32:
            return runtime::Value::makeI32(input.asI32());
        case VMValueKind::I64:
            return runtime::Value::makeI64(input.asI64());
        case VMValueKind::U8:
            return runtime::Value::makeU8(input.asU8());
        case VMValueKind::U16:
            return runtime::Value::makeU16(input.asU16());
        case VMValueKind::U32:
            return runtime::Value::makeU32(input.asU32());
        case VMValueKind::U64:
            return runtime::Value::makeU64(input.asU64());
        case VMValueKind::Handle:
            return runtime::Value::makeU64(input.asHandle());
        case VMValueKind::F32:
            return runtime::Value::makeF32(input.asF32());
        case VMValueKind::F64:
            return runtime::Value::makeF64(input.asF64());
        case VMValueKind::ObjectRef:
            return runtime::Value::makeObjectRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case VMValueKind::StringRef:
            return runtime::Value::makeStringRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case VMValueKind::FunctionRef:
            return runtime::Value::makeFunctionRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case VMValueKind::TypeRef:
            return runtime::Value::makeTypeRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case VMValueKind::Null:
            return runtime::Value::makeNull();
        default:
            return runtime::Value();
    }
}

static VMValue makeVMValueFromRuntimeValue(
    const runtime::Value& input) noexcept {
    switch (input.getKind()) {
        case runtime::ValueKind::Void:
            return VMValue::makeVoid();
        case runtime::ValueKind::Bool:
            return VMValue::makeBool(input.asBool());
        case runtime::ValueKind::I8:
            return VMValue::makeI8(input.asI8());
        case runtime::ValueKind::I16:
            return VMValue::makeI16(input.asI16());
        case runtime::ValueKind::I32:
            return VMValue::makeI32(input.asI32());
        case runtime::ValueKind::I64:
            return VMValue::makeI64(input.asI64());
        case runtime::ValueKind::U8:
            return VMValue::makeU8(input.asU8());
        case runtime::ValueKind::U16:
            return VMValue::makeU16(input.asU16());
        case runtime::ValueKind::U32:
            return VMValue::makeU32(input.asU32());
        case runtime::ValueKind::U64:
            return VMValue::makeU64(input.asU64());
        case runtime::ValueKind::F32:
            return VMValue::makeF32(input.asF32());
        case runtime::ValueKind::F64:
            return VMValue::makeF64(input.asF64());
        case runtime::ValueKind::ObjectRef:
            return VMValue::makeObjectRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case runtime::ValueKind::StringRef:
            return VMValue::makeStringRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case runtime::ValueKind::FunctionRef:
            return VMValue::makeFunctionRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case runtime::ValueKind::TypeRef:
            return VMValue::makeTypeRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
        case runtime::ValueKind::Null:
            return VMValue::makeNull();
        default:
            return VMValue();
    }
}

static bool isForeignFunctionCompatibleWithArguments(
    const interop::ForeignFunction& foreign_function,
    const std::vector<VMValue>& arguments) noexcept {
    if (foreign_function.param_type_indices.size() != arguments.size()) {
        return false;
    }

    return true;
}

static ForeignCallResult invokeThroughNativeBridge(
    VMContext& context,
    VMThread& thread,
    const std::string& module_name,
    const std::string& symbol_name,
    const std::vector<VMValue>& arguments) {
    NativeBridge* bridge = context.getNativeBridge();
    if (bridge == nullptr) {
        return makeError(
            ForeignCallStatus::ContextUnavailable,
            "Native bridge is not available.");
    }

    NativeBridgeResult bridge_result =
        bridge->invoke(thread, module_name, symbol_name, arguments);

    if (!bridge_result.ok()) {
        return makeError(
            bridge_result.status == NativeBridgeStatus::ABIError
                ? ForeignCallStatus::ABIError
                : ForeignCallStatus::InvocationFailed,
            bridge_result.message.empty()
                ? "Foreign/native bridge call failed."
                : bridge_result.message);
    }

    ForeignCallResult result;
    result.status = ForeignCallStatus::Ok;
    result.return_value = bridge_result.return_value;
    return result;
}

static ForeignCallResult invokeHostBindingDirect(
    VMContext& context,
    VMThread& thread,
    const interop::HostBindingEntry& binding,
    const std::vector<VMValue>& arguments) {
    (void)context;

    if (binding.address_or_handle == 0u) {
        return makeError(
            ForeignCallStatus::BindingNotFound,
            "Host binding does not contain a callable address.");
    }

    using DirectForeignEntry = NativeBridgeStatus (*)(
        VMContext&,
        VMThread&,
        const std::vector<VMValue>&,
        VMValue&);

    DirectForeignEntry fn =
        reinterpret_cast<DirectForeignEntry>(
            static_cast<std::uintptr_t>(binding.address_or_handle));

    if (fn == nullptr) {
        return makeError(
            ForeignCallStatus::InvocationFailed,
            "Resolved host binding address is null.");
    }

    VMValue out_value;
    NativeBridgeStatus call_status = fn(context, thread, arguments, out_value);

    if (call_status != NativeBridgeStatus::Ok) {
        return makeError(
            call_status == NativeBridgeStatus::ABIError
                ? ForeignCallStatus::ABIError
                : ForeignCallStatus::InvocationFailed,
            "Direct host binding invocation failed.");
    }

    ForeignCallResult result;
    result.status = ForeignCallStatus::Ok;
    result.return_value = std::move(out_value);
    return result;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by bridge pipeline                           */
/* ========================================================================= */

/*
 * No public ForeignCall.h is present in the current tree yet.
 * These helpers provide a focused foreign-call layer for future integration
 * by NativeBridge.cpp, HostServices.cpp, and VM dispatch/call paths.
 */

ForeignCallResult vmInvokeForeignFunction(
    VMContext& context,
    VMThread& thread,
    const interop::ForeignFunction& foreign_function,
    const std::vector<VMValue>& arguments) {
    if (!context.isInitialized()) {
        return makeError(
            ForeignCallStatus::InvalidState,
            "VM context is not initialized.");
    }

    if (!thread.isWellFormed()) {
        return makeError(
            ForeignCallStatus::InvalidArgument,
            "VM thread is not well formed.");
    }

    if (!foreign_function.isWellFormed()) {
        return makeError(
            ForeignCallStatus::InvalidArgument,
            "Foreign function descriptor is not well formed.");
    }

    if (!isForeignFunctionCompatibleWithArguments(foreign_function, arguments)) {
        return makeError(
            ForeignCallStatus::SignatureMismatch,
            "Foreign function arity does not match provided arguments.");
    }

    return invokeThroughNativeBridge(
        context,
        thread,
        foreign_function.module_name,
        foreign_function.symbol_name,
        arguments);
}

ForeignCallResult vmInvokeHostBinding(
    VMContext& context,
    VMThread& thread,
    const interop::HostBindingEntry& binding,
    const std::vector<VMValue>& arguments) {
    if (!context.isInitialized()) {
        return makeError(
            ForeignCallStatus::InvalidState,
            "VM context is not initialized.");
    }

    if (!binding.isWellFormed()) {
        return makeError(
            ForeignCallStatus::InvalidArgument,
            "Host binding entry is not well formed.");
    }

    if (binding.kind == interop::HostBindingKind::Function) {
        return invokeHostBindingDirect(context, thread, binding, arguments);
    }

    if (binding.kind == interop::HostBindingKind::Global ||
        binding.kind == interop::HostBindingKind::Type ||
        binding.kind == interop::HostBindingKind::Service) {
        return invokeThroughNativeBridge(
            context,
            thread,
            binding.module_name,
            binding.symbol_name,
            arguments);
    }

    return makeError(
        ForeignCallStatus::Unsupported,
        "Unsupported host binding kind for foreign invocation.");
}

ForeignCallResult vmInvokeForeignSymbol(
    VMContext& context,
    VMThread& thread,
    const std::string& module_name,
    const std::string& symbol_name,
    const std::vector<VMValue>& arguments) {
    if (module_name.empty() || symbol_name.empty()) {
        return makeError(
            ForeignCallStatus::InvalidArgument,
            "Foreign module name or symbol name is empty.");
    }

    return invokeThroughNativeBridge(
        context,
        thread,
        module_name,
        symbol_name,
        arguments);
}

const char* vmForeignCallStatusString(ForeignCallStatus status) noexcept {
    switch (status) {
        case ForeignCallStatus::Ok:
            return "ok";
        case ForeignCallStatus::InvalidArgument:
            return "invalid-argument";
        case ForeignCallStatus::InvalidState:
            return "invalid-state";
        case ForeignCallStatus::ContextUnavailable:
            return "context-unavailable";
        case ForeignCallStatus::BindingNotFound:
            return "binding-not-found";
        case ForeignCallStatus::SignatureMismatch:
            return "signature-mismatch";
        case ForeignCallStatus::ABIError:
            return "abi-error";
        case ForeignCallStatus::MarshallingFailed:
            return "marshalling-failed";
        case ForeignCallStatus::InvocationFailed:
            return "invocation-failed";
        case ForeignCallStatus::Unsupported:
            return "unsupported";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */