#include "veyra/Runtime/ABI.h"
#include "veyra/Runtime/FunctionObject.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* ABI                                                                       */
/* ========================================================================= */

ABI::ABI() noexcept = default;

ABIResult ABI::classifyValue(
    const Value& value,
    ABITypeInfo& out_type) const noexcept {
    return classifyRuntimeValue(value, out_type);
}

ABIResult ABI::validateArgument(
    const Value& value,
    const ABITypeInfo& expected_type) const noexcept {
    ABITypeInfo actual_type;
    ABIResult classify_result = classifyRuntimeValue(value, actual_type);
    if (!classify_result.ok()) {
        return classify_result;
    }

    if (!isCompatibleValueKind(actual_type.value_kind, expected_type.value_kind)) {
        return makeError(
            ABIStatus::TypeMismatch,
            "Argument value kind is not compatible with expected ABI type");
    }

    if (expected_type.value_class != ABIValueClass::Invalid &&
        actual_type.value_class != expected_type.value_class) {
        return makeError(
            ABIStatus::TypeMismatch,
            "Argument ABI value class is not compatible with expected ABI class");
    }

    if (expected_type.size != 0 && actual_type.size != expected_type.size) {
        return makeError(
            ABIStatus::TypeMismatch,
            "Argument ABI size does not match expected ABI size");
    }

    if (!expected_type.nullable && value.isNull()) {
        return makeError(
            ABIStatus::InvalidValue,
            "Null value is not allowed for this ABI argument");
    }

    return ABIResult{};
}

ABIResult ABI::prepareCallFrame(
    const FunctionObject& function,
    const std::vector<Value>& arguments,
    ABICallFrame& out_frame) const {
    if (!function.isWellFormed()) {
        return makeError(
            ABIStatus::InvalidSignature,
            "FunctionObject is not well formed");
    }

    if (!function.isNative() &&
        arguments.size() != static_cast<std::size_t>(function.getArity())) {
        return makeError(
            ABIStatus::InvalidArgument,
            "Argument count does not match function arity");
    }

    out_frame = ABICallFrame{};
    out_frame.call_kind = function.isNative()
        ? ABICallKind::Native
        : ABICallKind::Bytecode;
    out_frame.function_index = function.getFunctionIndex();
    out_frame.module_id = function.getModuleId();
    out_frame.type_id = function.getTypeId();
    out_frame.native_entry = function.getNativeEntry();
    out_frame.return_value = Value::makeVoid();

    out_frame.arguments.reserve(arguments.size());
    for (const Value& arg : arguments) {
        ABIArgument abi_arg;
        abi_arg.value = arg;

        ABIResult classify_result = classifyRuntimeValue(arg, abi_arg.type);
        if (!classify_result.ok()) {
            return classify_result;
        }

        out_frame.arguments.push_back(abi_arg);
    }

    out_frame.return_type.value_kind = ValueKind::Void;
    out_frame.return_type.value_class = ABIValueClass::Void;
    out_frame.return_type.size = 0;
    out_frame.return_type.alignment = 1;
    out_frame.return_type.nullable = false;
    out_frame.return_type.reference_like = false;

    return validateCallFrame(out_frame);
}

ABIResult ABI::prepareNativeCallFrame(
    std::uint64_t native_entry,
    std::uint32_t type_id,
    const std::vector<Value>& arguments,
    ABICallFrame& out_frame) const {
    if (native_entry == 0) {
        return makeError(
            ABIStatus::InvalidArgument,
            "Native entry address must not be zero");
    }

    out_frame = ABICallFrame{};
    out_frame.call_kind = ABICallKind::Native;
    out_frame.function_index = 0;
    out_frame.module_id = 0;
    out_frame.type_id = type_id;
    out_frame.native_entry = native_entry;
    out_frame.return_value = Value::makeVoid();

    out_frame.arguments.reserve(arguments.size());
    for (const Value& arg : arguments) {
        ABIArgument abi_arg;
        abi_arg.value = arg;

        ABIResult classify_result = classifyRuntimeValue(arg, abi_arg.type);
        if (!classify_result.ok()) {
            return classify_result;
        }

        out_frame.arguments.push_back(abi_arg);
    }

    out_frame.return_type.value_kind = ValueKind::Void;
    out_frame.return_type.value_class = ABIValueClass::Void;
    out_frame.return_type.size = 0;
    out_frame.return_type.alignment = 1;
    out_frame.return_type.nullable = false;
    out_frame.return_type.reference_like = false;

    return validateCallFrame(out_frame);
}

ABIResult ABI::marshalArguments(
    const ABICallFrame& frame,
    std::vector<Value>& out_marshaled) const {
    ABIResult validate_result = validateCallFrame(frame);
    if (!validate_result.ok()) {
        return validate_result;
    }

    out_marshaled.clear();
    out_marshaled.reserve(frame.arguments.size());

    for (const ABIArgument& arg : frame.arguments) {
        ABIResult arg_result = validateArgument(arg.value, arg.type);
        if (!arg_result.ok()) {
            return makeError(
                ABIStatus::MarshallingFailed,
                arg_result.message);
        }
        out_marshaled.push_back(arg.value);
    }

    return ABIResult{};
}

ABIResult ABI::unmarshalReturnValue(
    const Value& raw_value,
    const ABITypeInfo& expected_type,
    Value& out_value) const noexcept {
    ABIResult validate_result = validateArgument(raw_value, expected_type);
    if (!validate_result.ok()) {
        return makeError(
            ABIStatus::UnmarshallingFailed,
            validate_result.message);
    }

    out_value = raw_value;
    return ABIResult{};
}

ABIResult ABI::validateCallFrame(const ABICallFrame& frame) const noexcept {
    if (frame.call_kind == ABICallKind::Invalid) {
        return makeError(
            ABIStatus::InvalidCallFrame,
            "ABI call frame has invalid call kind");
    }

    if ((frame.call_kind == ABICallKind::Native ||
         frame.call_kind == ABICallKind::Extern ||
         frame.call_kind == ABICallKind::Intrinsic) &&
        frame.native_entry == 0) {
        return makeError(
            ABIStatus::InvalidCallFrame,
            "ABI call frame requires a valid native entry");
    }

    for (const ABIArgument& arg : frame.arguments) {
        ABIResult arg_result = validateArgument(arg.value, arg.type);
        if (!arg_result.ok()) {
            return makeError(
                ABIStatus::InvalidCallFrame,
                arg_result.message);
        }
    }

    if (frame.return_type.value_kind != ValueKind::Invalid &&
        frame.return_type.value_class == ABIValueClass::Invalid) {
        return makeError(
            ABIStatus::InvalidCallFrame,
            "ABI call frame return type is incomplete");
    }

    return ABIResult{};
}

ABIResult ABI::classifyRuntimeValue(
    const Value& value,
    ABITypeInfo& out_type) noexcept {
    out_type = ABITypeInfo{};
    out_type.value_kind = value.getKind();
    out_type.value_class = mapValueKindToClass(value.getKind());
    out_type.size = defaultSizeForValueKind(value.getKind());
    out_type.alignment = defaultAlignmentForValueKind(value.getKind());
    out_type.nullable = value.isNull();
    out_type.reference_like = value.isReferenceLike();

    if (out_type.value_class == ABIValueClass::Invalid) {
        return makeError(
            ABIStatus::InvalidValue,
            "Unable to classify runtime value for ABI");
    }

    return ABIResult{};
}

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

ABIResult ABI::makeError(
    ABIStatus status,
    const std::string& message) noexcept {
    ABIResult result;
    result.status = status;
    result.message = message;
    return result;
}

ABIValueClass ABI::mapValueKindToClass(ValueKind kind) noexcept {
    switch (kind) {
        case ValueKind::Void:
            return ABIValueClass::Void;

        case ValueKind::Bool:
        case ValueKind::I8:
        case ValueKind::I16:
        case ValueKind::I32:
        case ValueKind::I64:
        case ValueKind::U8:
        case ValueKind::U16:
        case ValueKind::U32:
        case ValueKind::U64:
            return ABIValueClass::Integer;

        case ValueKind::F32:
        case ValueKind::F64:
            return ABIValueClass::FloatingPoint;

        case ValueKind::ObjectRef:
        case ValueKind::StringRef:
        case ValueKind::FunctionRef:
        case ValueKind::TypeRef:
        case ValueKind::Null:
            return ABIValueClass::Reference;

        case ValueKind::Invalid:
        default:
            return ABIValueClass::Invalid;
    }
}

std::uint32_t ABI::defaultSizeForValueKind(ValueKind kind) noexcept {
    switch (kind) {
        case ValueKind::Void:
            return 0;

        case ValueKind::Bool:
        case ValueKind::I8:
        case ValueKind::U8:
            return 1;

        case ValueKind::I16:
        case ValueKind::U16:
            return 2;

        case ValueKind::I32:
        case ValueKind::U32:
        case ValueKind::F32:
            return 4;

        case ValueKind::I64:
        case ValueKind::U64:
        case ValueKind::F64:
            return 8;

        case ValueKind::ObjectRef:
        case ValueKind::StringRef:
        case ValueKind::FunctionRef:
        case ValueKind::TypeRef:
        case ValueKind::Null:
            return static_cast<std::uint32_t>(sizeof(void*));

        case ValueKind::Invalid:
        default:
            return 0;
    }
}

std::uint32_t ABI::defaultAlignmentForValueKind(ValueKind kind) noexcept {
    switch (kind) {
        case ValueKind::Void:
            return 1;

        case ValueKind::Bool:
        case ValueKind::I8:
        case ValueKind::U8:
            return 1;

        case ValueKind::I16:
        case ValueKind::U16:
            return 2;

        case ValueKind::I32:
        case ValueKind::U32:
        case ValueKind::F32:
            return 4;

        case ValueKind::I64:
        case ValueKind::U64:
        case ValueKind::F64:
            return 8;

        case ValueKind::ObjectRef:
        case ValueKind::StringRef:
        case ValueKind::FunctionRef:
        case ValueKind::TypeRef:
        case ValueKind::Null:
            return static_cast<std::uint32_t>(sizeof(void*));

        case ValueKind::Invalid:
        default:
            return 1;
    }
}

bool ABI::isCompatibleValueKind(ValueKind actual, ValueKind expected) noexcept {
    if (actual == expected) {
        return true;
    }

    if (expected == ValueKind::Null) {
        return actual == ValueKind::Null;
    }

    if (actual == ValueKind::Null) {
        switch (expected) {
            case ValueKind::ObjectRef:
            case ValueKind::StringRef:
            case ValueKind::FunctionRef:
            case ValueKind::TypeRef:
                return true;
            default:
                return false;
        }
    }

    if ((actual == ValueKind::ObjectRef ||
         actual == ValueKind::StringRef ||
         actual == ValueKind::FunctionRef ||
         actual == ValueKind::TypeRef) &&
        (expected == ValueKind::ObjectRef ||
         expected == ValueKind::StringRef ||
         expected == ValueKind::FunctionRef ||
         expected == ValueKind::TypeRef)) {
        return true;
    }

    return false;
}

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

const char* toString(ABIStatus status) noexcept {
    switch (status) {
        case ABIStatus::Ok:                   return "ok";
        case ABIStatus::InvalidArgument:      return "invalid-argument";
        case ABIStatus::InvalidValue:         return "invalid-value";
        case ABIStatus::InvalidSignature:     return "invalid-signature";
        case ABIStatus::InvalidCallFrame:     return "invalid-call-frame";
        case ABIStatus::TypeMismatch:         return "type-mismatch";
        case ABIStatus::MarshallingFailed:    return "marshalling-failed";
        case ABIStatus::UnmarshallingFailed:  return "unmarshalling-failed";
        case ABIStatus::UnsupportedOperation: return "unsupported-operation";
        default:                              return "unknown";
    }
}

const char* toString(ABICallKind kind) noexcept {
    switch (kind) {
        case ABICallKind::Invalid:   return "invalid";
        case ABICallKind::Bytecode:  return "bytecode";
        case ABICallKind::Native:    return "native";
        case ABICallKind::Extern:    return "extern";
        case ABICallKind::Intrinsic: return "intrinsic";
        default:                     return "unknown";
    }
}

const char* toString(ABIValueClass klass) noexcept {
    switch (klass) {
        case ABIValueClass::Invalid:       return "invalid";
        case ABIValueClass::Void:          return "void";
        case ABIValueClass::Integer:       return "integer";
        case ABIValueClass::FloatingPoint: return "floating-point";
        case ABIValueClass::Reference:     return "reference";
        case ABIValueClass::Aggregate:     return "aggregate";
        case ABIValueClass::Indirect:      return "indirect";
        default:                           return "unknown";
    }
}

} /* namespace runtime */
} /* namespace veyra */