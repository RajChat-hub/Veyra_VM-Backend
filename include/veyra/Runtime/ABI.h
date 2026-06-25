#ifndef VEYRA_RUNTIME_ABI_H
#define VEYRA_RUNTIME_ABI_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Runtime/Value.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace runtime {

class Object;
class FunctionObject;
class RuntimeContext;

enum class ABIStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidValue,
    InvalidSignature,
    InvalidCallFrame,
    TypeMismatch,
    MarshallingFailed,
    UnmarshallingFailed,
    UnsupportedOperation
};

enum class ABICallKind : std::uint8_t {
    Invalid = 0,
    Bytecode,
    Native,
    Extern,
    Intrinsic
};

enum class ABIValueClass : std::uint8_t {
    Invalid = 0,
    Void,
    Integer,
    FloatingPoint,
    Reference,
    Aggregate,
    Indirect
};

struct ABITypeInfo {
    ValueKind value_kind;
    ABIValueClass value_class;
    std::uint32_t size;
    std::uint32_t alignment;
    bool nullable;
    bool reference_like;

    ABITypeInfo() noexcept
        : value_kind(ValueKind::Invalid),
          value_class(ABIValueClass::Invalid),
          size(0),
          alignment(1),
          nullable(false),
          reference_like(false) {}
};

struct ABIArgument {
    Value value;
    ABITypeInfo type;

    ABIArgument() noexcept
        : value(),
          type() {}
};

struct ABICallFrame {
    ABICallKind call_kind;
    std::uint32_t function_index;
    std::uint32_t module_id;
    std::uint32_t type_id;
    std::uint64_t native_entry;

    std::vector<ABIArgument> arguments;
    Value return_value;
    ABITypeInfo return_type;

    ABICallFrame() noexcept
        : call_kind(ABICallKind::Invalid),
          function_index(0),
          module_id(0),
          type_id(0),
          native_entry(0),
          arguments(),
          return_value(),
          return_type() {}
};

struct ABIResult {
    ABIStatus status;
    std::string message;

    ABIResult() noexcept
        : status(ABIStatus::Ok),
          message() {}

    bool ok() const noexcept {
        return status == ABIStatus::Ok;
    }
};

class ABI {
public:
    ABI() noexcept;

    ABIResult classifyValue(
        const Value& value,
        ABITypeInfo& out_type) const noexcept;

    ABIResult validateArgument(
        const Value& value,
        const ABITypeInfo& expected_type) const noexcept;

    ABIResult prepareCallFrame(
        const FunctionObject& function,
        const std::vector<Value>& arguments,
        ABICallFrame& out_frame) const;

    ABIResult prepareNativeCallFrame(
        std::uint64_t native_entry,
        std::uint32_t type_id,
        const std::vector<Value>& arguments,
        ABICallFrame& out_frame) const;

    ABIResult marshalArguments(
        const ABICallFrame& frame,
        std::vector<Value>& out_marshaled) const;

    ABIResult unmarshalReturnValue(
        const Value& raw_value,
        const ABITypeInfo& expected_type,
        Value& out_value) const noexcept;

    ABIResult validateCallFrame(const ABICallFrame& frame) const noexcept;

    static ABIResult classifyRuntimeValue(
        const Value& value,
        ABITypeInfo& out_type) noexcept;

private:
    static ABIResult makeError(
        ABIStatus status,
        const std::string& message) noexcept;

    static ABIValueClass mapValueKindToClass(ValueKind kind) noexcept;
    static std::uint32_t defaultSizeForValueKind(ValueKind kind) noexcept;
    static std::uint32_t defaultAlignmentForValueKind(ValueKind kind) noexcept;
    static bool isCompatibleValueKind(ValueKind actual, ValueKind expected) noexcept;
};

const char* toString(ABIStatus status) noexcept;
const char* toString(ABICallKind kind) noexcept;
const char* toString(ABIValueClass klass) noexcept;

} /* namespace runtime */
} /* namespace veyra */

#endif /* VEYRA_RUNTIME_ABI_H */