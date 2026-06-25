#ifndef VEYRAVM_VMVALUE_H
#define VEYRAVM_VMVALUE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstdint>
#include <string>

namespace veyra {
namespace runtime {
class Object;
}

namespace vm {

enum class VMValueKind : std::uint8_t {
    Invalid = 0,
    Void,
    Bool,
    I8,
    I16,
    I32,
    I64,
    U8,
    U16,
    U32,
    U64,
    F32,
    F64,
    Handle,
    ObjectRef,
    StringRef,
    FunctionRef,
    TypeRef,
    Null
};

class VMValue {
public:
    VMValue() noexcept;

    static VMValue makeVoid() noexcept;
    static VMValue makeBool(bool value) noexcept;
    static VMValue makeI8(std::int8_t value) noexcept;
    static VMValue makeI16(std::int16_t value) noexcept;
    static VMValue makeI32(std::int32_t value) noexcept;
    static VMValue makeI64(std::int64_t value) noexcept;
    static VMValue makeU8(std::uint8_t value) noexcept;
    static VMValue makeU16(std::uint16_t value) noexcept;
    static VMValue makeU32(std::uint32_t value) noexcept;
    static VMValue makeU64(std::uint64_t value) noexcept;
    static VMValue makeF32(float value) noexcept;
    static VMValue makeF64(double value) noexcept;
    static VMValue makeHandle(std::uint64_t value) noexcept;
    static VMValue makeObjectRef(runtime::Object* object) noexcept;
    static VMValue makeStringRef(runtime::Object* object) noexcept;
    static VMValue makeFunctionRef(runtime::Object* object) noexcept;
    static VMValue makeTypeRef(runtime::Object* object) noexcept;
    static VMValue makeNull() noexcept;

    VMValueKind getKind() const noexcept;
    void setKind(VMValueKind kind) noexcept;

    bool isValid() const noexcept;
    bool isVoid() const noexcept;
    bool isNull() const noexcept;
    bool isReferenceLike() const noexcept;
    bool isHandleLike() const noexcept;
    bool isInteger() const noexcept;
    bool isSignedInteger() const noexcept;
    bool isUnsignedInteger() const noexcept;
    bool isFloatingPoint() const noexcept;
    bool isNumeric() const noexcept;

    bool asBool() const noexcept;
    std::int8_t asI8() const noexcept;
    std::int16_t asI16() const noexcept;
    std::int32_t asI32() const noexcept;
    std::int64_t asI64() const noexcept;
    std::uint8_t asU8() const noexcept;
    std::uint16_t asU16() const noexcept;
    std::uint32_t asU32() const noexcept;
    std::uint64_t asU64() const noexcept;
    float asF32() const noexcept;
    double asF64() const noexcept;
    std::uint64_t asHandle() const noexcept;
    runtime::Object* asObject() const noexcept;

    void setBool(bool value) noexcept;
    void setI8(std::int8_t value) noexcept;
    void setI16(std::int16_t value) noexcept;
    void setI32(std::int32_t value) noexcept;
    void setI64(std::int64_t value) noexcept;
    void setU8(std::uint8_t value) noexcept;
    void setU16(std::uint16_t value) noexcept;
    void setU32(std::uint32_t value) noexcept;
    void setU64(std::uint64_t value) noexcept;
    void setF32(float value) noexcept;
    void setF64(double value) noexcept;
    void setHandle(std::uint64_t value) noexcept;
    void setObject(runtime::Object* object) noexcept;

    void clear() noexcept;

    bool equals(const VMValue& other) const noexcept;
    std::string toString() const;

private:
    union Storage {
        bool bool_value;
        std::int8_t i8_value;
        std::int16_t i16_value;
        std::int32_t i32_value;
        std::int64_t i64_value;
        std::uint8_t u8_value;
        std::uint16_t u16_value;
        std::uint32_t u32_value;
        std::uint64_t u64_value;
        float f32_value;
        double f64_value;
        runtime::Object* object_value;

        constexpr Storage() noexcept
            : u64_value(0) {}
    };

    VMValueKind kind_;
    Storage storage_;
};

constexpr bool isValidValueKind(VMValueKind kind) noexcept {
    switch (kind) {
        case VMValueKind::Void:
        case VMValueKind::Bool:
        case VMValueKind::I8:
        case VMValueKind::I16:
        case VMValueKind::I32:
        case VMValueKind::I64:
        case VMValueKind::U8:
        case VMValueKind::U16:
        case VMValueKind::U32:
        case VMValueKind::U64:
        case VMValueKind::F32:
        case VMValueKind::F64:
        case VMValueKind::Handle:
        case VMValueKind::ObjectRef:
        case VMValueKind::StringRef:
        case VMValueKind::FunctionRef:
        case VMValueKind::TypeRef:
        case VMValueKind::Null:
            return true;
        default:
            return false;
    }
}

const char* toString(VMValueKind kind) noexcept;
bool isWellFormed(const VMValue& value) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VMVALUE_H */