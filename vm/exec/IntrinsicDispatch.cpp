/*
 * Veyra Virtual Machine
 * IntrinsicDispatch.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/VMContext.h"
#include "veyravm/VMThread.h"
#include "veyravm/VMValue.h"

#include "veyra_runtime/intrinsics.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal intrinsic dispatch status                                        */
/* ========================================================================= */

enum class IntrinsicDispatchStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    RuntimeUnavailable,
    UnknownIntrinsic,
    CallFailed,
    TypeMismatch,
    Unsupported
};

struct IntrinsicDispatchResult {
    IntrinsicDispatchStatus status;
    std::string message;
    VMValue return_value;

    IntrinsicDispatchResult() noexcept
        : status(IntrinsicDispatchStatus::Ok),
          message(),
          return_value() {}

    bool ok() const noexcept {
        return status == IntrinsicDispatchStatus::Ok;
    }
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

static IntrinsicDispatchResult makeError(
    IntrinsicDispatchStatus status,
    const std::string& message) noexcept {
    IntrinsicDispatchResult result;
    result.status = status;
    result.message = message;
    return result;
}

static veyra_value_kind mapToRuntimeValueKind(VMValueKind kind) noexcept {
    switch (kind) {
        case VMValueKind::Void:
            return VEYRA_VALUE_KIND_VOID;
        case VMValueKind::Bool:
            return VEYRA_VALUE_KIND_BOOL;
        case VMValueKind::I8:
            return VEYRA_VALUE_KIND_I8;
        case VMValueKind::I16:
            return VEYRA_VALUE_KIND_I16;
        case VMValueKind::I32:
            return VEYRA_VALUE_KIND_I32;
        case VMValueKind::I64:
            return VEYRA_VALUE_KIND_I64;
        case VMValueKind::U8:
            return VEYRA_VALUE_KIND_U8;
        case VMValueKind::U16:
            return VEYRA_VALUE_KIND_U16;
        case VMValueKind::U32:
            return VEYRA_VALUE_KIND_U32;
        case VMValueKind::U64:
            return VEYRA_VALUE_KIND_U64;
        case VMValueKind::F32:
            return VEYRA_VALUE_KIND_F32;
        case VMValueKind::F64:
            return VEYRA_VALUE_KIND_F64;
        case VMValueKind::Handle:
            return VEYRA_VALUE_KIND_HANDLE;
        case VMValueKind::ObjectRef:
            return VEYRA_VALUE_KIND_OBJECT;
        case VMValueKind::StringRef:
            return VEYRA_VALUE_KIND_STRING;
        case VMValueKind::FunctionRef:
            return VEYRA_VALUE_KIND_FUNCTION;
        case VMValueKind::TypeRef:
            return VEYRA_VALUE_KIND_TYPE;
        case VMValueKind::Null:
            return VEYRA_VALUE_KIND_NULL;
        default:
            return VEYRA_VALUE_KIND_INVALID;
    }
}

static VMValueKind mapFromRuntimeValueKind(veyra_value_kind kind) noexcept {
    switch (kind) {
        case VEYRA_VALUE_KIND_VOID:
            return VMValueKind::Void;
        case VEYRA_VALUE_KIND_BOOL:
            return VMValueKind::Bool;
        case VEYRA_VALUE_KIND_I8:
            return VMValueKind::I8;
        case VEYRA_VALUE_KIND_I16:
            return VMValueKind::I16;
        case VEYRA_VALUE_KIND_I32:
            return VMValueKind::I32;
        case VEYRA_VALUE_KIND_I64:
            return VMValueKind::I64;
        case VEYRA_VALUE_KIND_U8:
            return VMValueKind::U8;
        case VEYRA_VALUE_KIND_U16:
            return VMValueKind::U16;
        case VEYRA_VALUE_KIND_U32:
            return VMValueKind::U32;
        case VEYRA_VALUE_KIND_U64:
            return VMValueKind::U64;
        case VEYRA_VALUE_KIND_F32:
            return VMValueKind::F32;
        case VEYRA_VALUE_KIND_F64:
            return VMValueKind::F64;
        case VEYRA_VALUE_KIND_HANDLE:
            return VMValueKind::Handle;
        case VEYRA_VALUE_KIND_OBJECT:
            return VMValueKind::ObjectRef;
        case VEYRA_VALUE_KIND_STRING:
            return VMValueKind::StringRef;
        case VEYRA_VALUE_KIND_FUNCTION:
            return VMValueKind::FunctionRef;
        case VEYRA_VALUE_KIND_TYPE:
            return VMValueKind::TypeRef;
        case VEYRA_VALUE_KIND_NULL:
            return VMValueKind::Null;
        default:
            return VMValueKind::Invalid;
    }
}

static void storeVMValueIntoRuntimeValue(
    const VMValue& input,
    veyra_value& out_value) noexcept {
    veyra_value_init(&out_value, mapToRuntimeValueKind(input.getKind()));

    switch (input.getKind()) {
        case VMValueKind::Void:
            break;
        case VMValueKind::Bool:
            out_value.as_bool = input.asBool() ? 1 : 0;
            break;
        case VMValueKind::I8:
            out_value.as_i8 = input.asI8();
            break;
        case VMValueKind::I16:
            out_value.as_i16 = input.asI16();
            break;
        case VMValueKind::I32:
            out_value.as_i32 = input.asI32();
            break;
        case VMValueKind::I64:
            out_value.as_i64 = input.asI64();
            break;
        case VMValueKind::U8:
            out_value.as_u8 = input.asU8();
            break;
        case VMValueKind::U16:
            out_value.as_u16 = input.asU16();
            break;
        case VMValueKind::U32:
            out_value.as_u32 = input.asU32();
            break;
        case VMValueKind::U64:
        case VMValueKind::Handle:
            out_value.as_u64 = input.asU64();
            break;
        case VMValueKind::F32:
            out_value.as_f32 = input.asF32();
            break;
        case VMValueKind::F64:
            out_value.as_f64 = input.asF64();
            break;
        case VMValueKind::ObjectRef:
        case VMValueKind::StringRef:
        case VMValueKind::FunctionRef:
        case VMValueKind::TypeRef:
        case VMValueKind::Null:
            out_value.as_object = input.asObject();
            break;
        default:
            break;
    }
}

static VMValue loadVMValueFromRuntimeValue(
    const veyra_value& input) noexcept {
    switch (mapFromRuntimeValueKind(input.kind)) {
        case VMValueKind::Void:
            return VMValue::makeVoid();
        case VMValueKind::Bool:
            return VMValue::makeBool(input.as_bool != 0);
        case VMValueKind::I8:
            return VMValue::makeI8(input.as_i8);
        case VMValueKind::I16:
            return VMValue::makeI16(input.as_i16);
        case VMValueKind::I32:
            return VMValue::makeI32(input.as_i32);
        case VMValueKind::I64:
            return VMValue::makeI64(input.as_i64);
        case VMValueKind::U8:
            return VMValue::makeU8(input.as_u8);
        case VMValueKind::U16:
            return VMValue::makeU16(input.as_u16);
        case VMValueKind::U32:
            return VMValue::makeU32(input.as_u32);
        case VMValueKind::U64:
            return VMValue::makeU64(input.as_u64);
        case VMValueKind::Handle:
            return VMValue::makeHandle(input.as_u64);
        case VMValueKind::F32:
            return VMValue::makeF32(input.as_f32);
        case VMValueKind::F64:
            return VMValue::makeF64(input.as_f64);
        case VMValueKind::ObjectRef:
            return VMValue::makeObjectRef(input.as_object);
        case VMValueKind::StringRef:
            return VMValue::makeStringRef(input.as_object);
        case VMValueKind::FunctionRef:
            return VMValue::makeFunctionRef(input.as_object);
        case VMValueKind::TypeRef:
            return VMValue::makeTypeRef(input.as_object);
        case VMValueKind::Null:
            return VMValue::makeNull();
        default:
            return VMValue();
    }
}

static veyra_intrinsic_id parseIntrinsicId(const std::string& name) noexcept {
    if (name.empty()) {
        return VEYRA_INTRINSIC_INVALID;
    }

    return veyra_intrinsic_parse(name.c_str());
}

static IntrinsicDispatchStatus mapRuntimeIntrinsicStatus(
    veyra_intrinsic_status status) noexcept {
    switch (status) {
        case VEYRA_INTRINSIC_STATUS_OK:
            return IntrinsicDispatchStatus::Ok;
        case VEYRA_INTRINSIC_STATUS_INVALID_ARGUMENT:
            return IntrinsicDispatchStatus::InvalidArgument;
        case VEYRA_INTRINSIC_STATUS_INVALID_STATE:
            return IntrinsicDispatchStatus::InvalidState;
        case VEYRA_INTRINSIC_STATUS_TYPE_MISMATCH:
            return IntrinsicDispatchStatus::TypeMismatch;
        case VEYRA_INTRINSIC_STATUS_UNSUPPORTED:
            return IntrinsicDispatchStatus::Unsupported;
        case VEYRA_INTRINSIC_STATUS_OUT_OF_BOUNDS:
        case VEYRA_INTRINSIC_STATUS_DIVIDE_BY_ZERO:
        case VEYRA_INTRINSIC_STATUS_PANIC:
        default:
            return IntrinsicDispatchStatus::CallFailed;
    }
}

static veyra_runtime_context* getRuntimeContextHandle(
    VMContext& context) noexcept {
    runtime::RuntimeContext* runtime_context = context.getRuntimeContext();
    return reinterpret_cast<veyra_runtime_context*>(runtime_context);
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by exec pipeline                             */
/* ========================================================================= */

/*
 * No public IntrinsicDispatch.h exists yet in the current tree. These helpers
 * provide the bridge between VM execution and the C runtime intrinsic layer.
 */

IntrinsicDispatchResult vmDispatchIntrinsicById(
    VMContext& context,
    VMThread& thread,
    veyra_intrinsic_id intrinsic_id,
    const std::vector<VMValue>& arguments) {
    (void)thread;

    if (!context.isInitialized()) {
        return makeError(
            IntrinsicDispatchStatus::InvalidState,
            "VM context is not initialized.");
    }

    if (!veyra_intrinsic_is_valid(intrinsic_id)) {
        return makeError(
            IntrinsicDispatchStatus::UnknownIntrinsic,
            "Intrinsic id is invalid or unknown.");
    }

    veyra_runtime_context* runtime_context = getRuntimeContextHandle(context);
    if (runtime_context == nullptr) {
        return makeError(
            IntrinsicDispatchStatus::RuntimeUnavailable,
            "Runtime context is not available for intrinsic dispatch.");
    }

    std::vector<veyra_value> runtime_args(arguments.size());
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        storeVMValueIntoRuntimeValue(arguments[i], runtime_args[i]);
    }

    veyra_value runtime_result;
    veyra_value_init(&runtime_result, VEYRA_VALUE_KIND_INVALID);

    const veyra_intrinsic_status status =
        veyra_intrinsic_call(
            runtime_context,
            intrinsic_id,
            runtime_args.empty() ? nullptr : runtime_args.data(),
            runtime_args.size(),
            &runtime_result);

    const IntrinsicDispatchStatus mapped = mapRuntimeIntrinsicStatus(status);
    if (mapped != IntrinsicDispatchStatus::Ok) {
        return makeError(
            mapped,
            veyra_intrinsic_status_string(status));
    }

    IntrinsicDispatchResult result;
    result.status = IntrinsicDispatchStatus::Ok;
    result.return_value = loadVMValueFromRuntimeValue(runtime_result);
    return result;
}

IntrinsicDispatchResult vmDispatchIntrinsicByName(
    VMContext& context,
    VMThread& thread,
    const std::string& intrinsic_name,
    const std::vector<VMValue>& arguments) {
    const veyra_intrinsic_id intrinsic_id = parseIntrinsicId(intrinsic_name);
    if (!veyra_intrinsic_is_valid(intrinsic_id)) {
        return makeError(
            IntrinsicDispatchStatus::UnknownIntrinsic,
            "Intrinsic name could not be resolved.");
    }

    return vmDispatchIntrinsicById(
        context,
        thread,
        intrinsic_id,
        arguments);
}

bool vmIsKnownIntrinsicName(const std::string& intrinsic_name) noexcept {
    const veyra_intrinsic_id intrinsic_id = parseIntrinsicId(intrinsic_name);
    return veyra_intrinsic_is_valid(intrinsic_id) != 0;
}

const char* vmIntrinsicDispatchStatusString(
    IntrinsicDispatchStatus status) noexcept {
    switch (status) {
        case IntrinsicDispatchStatus::Ok:
            return "ok";
        case IntrinsicDispatchStatus::InvalidArgument:
            return "invalid-argument";
        case IntrinsicDispatchStatus::InvalidState:
            return "invalid-state";
        case IntrinsicDispatchStatus::RuntimeUnavailable:
            return "runtime-unavailable";
        case IntrinsicDispatchStatus::UnknownIntrinsic:
            return "unknown-intrinsic";
        case IntrinsicDispatchStatus::CallFailed:
            return "call-failed";
        case IntrinsicDispatchStatus::TypeMismatch:
            return "type-mismatch";
        case IntrinsicDispatchStatus::Unsupported:
            return "unsupported";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */