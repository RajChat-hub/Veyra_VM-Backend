#ifndef VEYRA_RUNTIME_VALUE_H
#define VEYRA_RUNTIME_VALUE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstdint>
#include <string>

namespace veyra {
namespace runtime {

class Object;

enum class ValueKind : std::uint8_t {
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
    ObjectRef,
    StringRef,
    FunctionRef,
    TypeRef,
    Null
};

class Value {
public:
    Value() noexcept;

    static Value makeVoid() noexcept;
    static Value makeBool(bool value) noexcept;
    static Value makeI8(std::int8_t value) noexcept;
    static Value makeI16(std::int16_t value) noexcept;
    static Value makeI32(std::int32_t value) noexcept;
    static Value makeI64(std::int64_t value) noexcept;
    static Value makeU8(std::uint8_t value) noexcept;
    static Value makeU16(std::uint16_t value) noexcept;
    static Value makeU32(std::uint32_t value) noexcept;
    static Value makeU64(std::uint64_t value) noexcept;
    static Value makeF32(float value) noexcept;
    static Value makeF64(double value) noexcept;
    static Value makeObjectRef(Object* object) noexcept;
    static Value makeStringRef(Object* object) noexcept;
    static Value makeFunctionRef(Object* object) noexcept;
    static Value makeTypeRef(Object* object) noexcept;
    static Value makeNull() noexcept;

    ValueKind getKind() const noexcept;
    void setKind(ValueKind kind) noexcept;

    bool isValid() const noexcept;
    bool isVoid() const noexcept;
    bool isNull() const noexcept;
    bool isReferenceLike() const noexcept;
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
    Object* asObject() const noexcept;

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
    void setObject(Object* object) noexcept;

    void clear() noexcept;

    bool equals(const Value& other) const noexcept;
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
        Object* object_value;

        constexpr Storage() noexcept
            : u64_value(0) {}
    };

    ValueKind kind_;
    Storage storage_;
};

const char* toString(ValueKind kind) noexcept;

} /* namespace runtime */
} /* namespace veyra */

#endif /* VEYRA_RUNTIME_VALUE_H */