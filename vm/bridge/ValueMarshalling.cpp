/*
 * Veyra Virtual Machine
 * ValueMarshalling.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/VMValue.h"

#include "veyra/Runtime/ABI.h"
#include "veyra/Runtime/Value.h"
#include "veyra/Runtime/Object.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal marshalling status                                               */
/* ========================================================================= */

enum class ValueMarshallingStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    TypeMismatch,
    UnsupportedKind,
    MarshallingFailed,
    UnmarshallingFailed
};

struct ValueMarshallingResult {
    ValueMarshallingStatus status;
    std::string message;

    ValueMarshallingResult() noexcept
        : status(ValueMarshallingStatus::Ok),
          message() {}

    bool ok() const noexcept {
        return status == ValueMarshallingStatus::Ok;
    }
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

static ValueMarshallingResult makeError(
    ValueMarshallingStatus status,
    const std::string& message) noexcept {
    ValueMarshallingResult result;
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

static bool isReferenceCompatible(
    VMValueKind vm_kind,
    runtime::ValueKind runtime_kind) noexcept {
    if (vm_kind == VMValueKind::Null) {
        return runtime_kind == runtime::ValueKind::Null ||
               runtime_kind == runtime::ValueKind::ObjectRef ||
               runtime_kind == runtime::ValueKind::StringRef ||
               runtime_kind == runtime::ValueKind::FunctionRef ||
               runtime_kind == runtime::ValueKind::TypeRef;
    }

    if (runtime_kind == runtime::ValueKind::Null) {
        return vm_kind == VMValueKind::Null ||
               vm_kind == VMValueKind::ObjectRef ||
               vm_kind == VMValueKind::StringRef ||
               vm_kind == VMValueKind::FunctionRef ||
               vm_kind == VMValueKind::TypeRef;
    }

    return mapVMValueKindToRuntimeKind(vm_kind) == runtime_kind;
}

static ValueMarshallingResult marshalSingleValue(
    const VMValue& input,
    runtime::Value& out_value) noexcept {
    switch (input.getKind()) {
        case VMValueKind::Void:
            out_value = runtime::Value::makeVoid();
            return ValueMarshallingResult();

        case VMValueKind::Bool:
            out_value = runtime::Value::makeBool(input.asBool());
            return ValueMarshallingResult();

        case VMValueKind::I8:
            out_value = runtime::Value::makeI8(input.asI8());
            return ValueMarshallingResult();
        case VMValueKind::I16:
            out_value = runtime::Value::makeI16(input.asI16());
            return ValueMarshallingResult();
        case VMValueKind::I32:
            out_value = runtime::Value::makeI32(input.asI32());
            return ValueMarshallingResult();
        case VMValueKind::I64:
            out_value = runtime::Value::makeI64(input.asI64());
            return ValueMarshallingResult();

        case VMValueKind::U8:
            out_value = runtime::Value::makeU8(input.asU8());
            return ValueMarshallingResult();
        case VMValueKind::U16:
            out_value = runtime::Value::makeU16(input.asU16());
            return ValueMarshallingResult();
        case VMValueKind::U32:
            out_value = runtime::Value::makeU32(input.asU32());
            return ValueMarshallingResult();
        case VMValueKind::U64:
            out_value = runtime::Value::makeU64(input.asU64());
            return ValueMarshallingResult();

        case VMValueKind::Handle:
            out_value = runtime::Value::makeU64(input.asHandle());
            return ValueMarshallingResult();

        case VMValueKind::F32:
            out_value = runtime::Value::makeF32(input.asF32());
            return ValueMarshallingResult();
        case VMValueKind::F64:
            out_value = runtime::Value::makeF64(input.asF64());
            return ValueMarshallingResult();

        case VMValueKind::ObjectRef:
            out_value = runtime::Value::makeObjectRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case VMValueKind::StringRef:
            out_value = runtime::Value::makeStringRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case VMValueKind::FunctionRef:
            out_value = runtime::Value::makeFunctionRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case VMValueKind::TypeRef:
            out_value = runtime::Value::makeTypeRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case VMValueKind::Null:
            out_value = runtime::Value::makeNull();
            return ValueMarshallingResult();

        default:
            return makeError(
                ValueMarshallingStatus::UnsupportedKind,
                "Unsupported VM value kind for marshalling.");
    }
}

static ValueMarshallingResult unmarshalSingleValue(
    const runtime::Value& input,
    VMValue& out_value) noexcept {
    switch (input.getKind()) {
        case runtime::ValueKind::Void:
            out_value = VMValue::makeVoid();
            return ValueMarshallingResult();

        case runtime::ValueKind::Bool:
            out_value = VMValue::makeBool(input.asBool());
            return ValueMarshallingResult();

        case runtime::ValueKind::I8:
            out_value = VMValue::makeI8(input.asI8());
            return ValueMarshallingResult();
        case runtime::ValueKind::I16:
            out_value = VMValue::makeI16(input.asI16());
            return ValueMarshallingResult();
        case runtime::ValueKind::I32:
            out_value = VMValue::makeI32(input.asI32());
            return ValueMarshallingResult();
        case runtime::ValueKind::I64:
            out_value = VMValue::makeI64(input.asI64());
            return ValueMarshallingResult();

        case runtime::ValueKind::U8:
            out_value = VMValue::makeU8(input.asU8());
            return ValueMarshallingResult();
        case runtime::ValueKind::U16:
            out_value = VMValue::makeU16(input.asU16());
            return ValueMarshallingResult();
        case runtime::ValueKind::U32:
            out_value = VMValue::makeU32(input.asU32());
            return ValueMarshallingResult();
        case runtime::ValueKind::U64:
            out_value = VMValue::makeU64(input.asU64());
            return ValueMarshallingResult();

        case runtime::ValueKind::F32:
            out_value = VMValue::makeF32(input.asF32());
            return ValueMarshallingResult();
        case runtime::ValueKind::F64:
            out_value = VMValue::makeF64(input.asF64());
            return ValueMarshallingResult();

        case runtime::ValueKind::ObjectRef:
            out_value = VMValue::makeObjectRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case runtime::ValueKind::StringRef:
            out_value = VMValue::makeStringRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case runtime::ValueKind::FunctionRef:
            out_value = VMValue::makeFunctionRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case runtime::ValueKind::TypeRef:
            out_value = VMValue::makeTypeRef(
                reinterpret_cast<runtime::Object*>(input.asObject()));
            return ValueMarshallingResult();

        case runtime::ValueKind::Null:
            out_value = VMValue::makeNull();
            return ValueMarshallingResult();

        default:
            return makeError(
                ValueMarshallingStatus::UnsupportedKind,
                "Unsupported runtime value kind for unmarshalling.");
    }
}

static ValueMarshallingResult validateAgainstABIType(
    const VMValue& input,
    const runtime::ABITypeInfo& abi_type) noexcept {
    if (abi_type.value_kind == runtime::ValueKind::Invalid) {
        return makeError(
            ValueMarshallingStatus::InvalidArgument,
            "ABI type info contains invalid value kind.");
    }

    if (input.getKind() == VMValueKind::Invalid) {
        return makeError(
            ValueMarshallingStatus::InvalidArgument,
            "VM value is invalid.");
    }

    if (abi_type.reference_like) {
        if (!input.isReferenceLike()) {
            return makeError(
                ValueMarshallingStatus::TypeMismatch,
                "ABI expected a reference-like VM value.");
        }

        if (!isReferenceCompatible(input.getKind(), abi_type.value_kind)) {
            return makeError(
                ValueMarshallingStatus::TypeMismatch,
                "Reference-like VM value does not match ABI runtime kind.");
        }

        return ValueMarshallingResult();
    }

    const runtime::ValueKind runtime_kind =
        mapVMValueKindToRuntimeKind(input.getKind());

    if (runtime_kind == runtime::ValueKind::Invalid) {
        return makeError(
            ValueMarshallingStatus::UnsupportedKind,
            "VM value kind cannot be mapped to runtime ABI kind.");
    }

    if (runtime_kind != abi_type.value_kind) {
        return makeError(
            ValueMarshallingStatus::TypeMismatch,
            "VM value kind does not match ABI expected kind.");
    }

    return ValueMarshallingResult();
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by bridge/exec pipeline                      */
/* ========================================================================= */

/*
 * No public ValueMarshalling.h exists yet in the current tree.
 * These helpers provide the canonical conversion layer between VM values and
 * runtime ABI values for future integration by NativeBridge.cpp,
 * ForeignCall.cpp, CallEngine.cpp, and IntrinsicDispatch.cpp.
 */

ValueMarshallingResult vmMarshalValueToRuntime(
    const VMValue& input,
    runtime::Value& out_value) {
    return marshalSingleValue(input, out_value);
}

ValueMarshallingResult vmUnmarshalValueFromRuntime(
    const runtime::Value& input,
    VMValue& out_value) {
    return unmarshalSingleValue(input, out_value);
}

ValueMarshallingResult vmMarshalValuesToRuntime(
    const std::vector<VMValue>& inputs,
    std::vector<runtime::Value>& out_values) {
    out_values.clear();
    out_values.reserve(inputs.size());

    for (const VMValue& input : inputs) {
        runtime::Value marshalled;
        const ValueMarshallingResult status =
            marshalSingleValue(input, marshalled);

        if (!status.ok()) {
            out_values.clear();
            return makeError(
                ValueMarshallingStatus::MarshallingFailed,
                status.message);
        }

        out_values.push_back(std::move(marshalled));
    }

    return ValueMarshallingResult();
}

ValueMarshallingResult vmUnmarshalValuesFromRuntime(
    const std::vector<runtime::Value>& inputs,
    std::vector<VMValue>& out_values) {
    out_values.clear();
    out_values.reserve(inputs.size());

    for (const runtime::Value& input : inputs) {
        VMValue unmarshalled;
        const ValueMarshallingResult status =
            unmarshalSingleValue(input, unmarshalled);

        if (!status.ok()) {
            out_values.clear();
            return makeError(
                ValueMarshallingStatus::UnmarshallingFailed,
                status.message);
        }

        out_values.push_back(std::move(unmarshalled));
    }

    return ValueMarshallingResult();
}

ValueMarshallingResult vmMarshalValueToRuntimeWithABI(
    const VMValue& input,
    const runtime::ABITypeInfo& abi_type,
    runtime::Value& out_value) {
    const ValueMarshallingResult validation =
        validateAgainstABIType(input, abi_type);

    if (!validation.ok()) {
        return validation;
    }

    return marshalSingleValue(input, out_value);
}

ValueMarshallingResult vmUnmarshalValueFromRuntimeWithABI(
    const runtime::Value& input,
    const runtime::ABITypeInfo& abi_type,
    VMValue& out_value) {
    if (abi_type.value_kind == runtime::ValueKind::Invalid) {
        return makeError(
            ValueMarshallingStatus::InvalidArgument,
            "ABI type info contains invalid value kind.");
    }

    if (!abi_type.reference_like &&
        input.getKind() != abi_type.value_kind) {
        return makeError(
            ValueMarshallingStatus::TypeMismatch,
            "Runtime value kind does not match ABI expected kind.");
    }

    const ValueMarshallingResult status =
        unmarshalSingleValue(input, out_value);

    if (!status.ok()) {
        return status;
    }

    if (abi_type.reference_like && !out_value.isReferenceLike()) {
        return makeError(
            ValueMarshallingStatus::TypeMismatch,
            "Unmarshalled VM value is not reference-like as required by ABI.");
    }

    return ValueMarshallingResult();
}

const char* vmValueMarshallingStatusString(
    ValueMarshallingStatus status) noexcept {
    switch (status) {
        case ValueMarshallingStatus::Ok:
            return "ok";
        case ValueMarshallingStatus::InvalidArgument:
            return "invalid-argument";
        case ValueMarshallingStatus::InvalidState:
            return "invalid-state";
        case ValueMarshallingStatus::TypeMismatch:
            return "type-mismatch";
        case ValueMarshallingStatus::UnsupportedKind:
            return "unsupported-kind";
        case ValueMarshallingStatus::MarshallingFailed:
            return "marshalling-failed";
        case ValueMarshallingStatus::UnmarshallingFailed:
            return "unmarshalling-failed";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */