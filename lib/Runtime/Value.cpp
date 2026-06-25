#include "veyra/Runtime/Value.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <sstream>

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

Value::Value() noexcept
    : kind_(ValueKind::Invalid) {
         storage_.u64_value = 0;  
    }

/* ========================================================================= */
/* Factory methods                                                           */
/* ========================================================================= */

    
#define VMAKE(kind_enum, field_name, input_value) \
Value out; \
out.kind_ = kind_enum; \
out.storage_.field_name = input_value; \
return out;  

Value Value::makeVoid() noexcept {
Value out;
out.kind_ = ValueKind::Void;
return out;
}  

Value Value::makeBool(bool v) noexcept { VMAKE(ValueKind::Bool, bool_value, v); }
Value Value::makeI8(std::int8_t v) noexcept { VMAKE(ValueKind::I8, i8_value, v); }
Value Value::makeI16(std::int16_t v) noexcept { VMAKE(ValueKind::I16, i16_value, v); }
Value Value::makeI32(std::int32_t v) noexcept { VMAKE(ValueKind::I32, i32_value, v); }
Value Value::makeI64(std::int64_t v) noexcept { VMAKE(ValueKind::I64, i64_value, v); }
Value Value::makeU8(std::uint8_t v) noexcept { VMAKE(ValueKind::U8, u8_value, v); }
Value Value::makeU16(std::uint16_t v) noexcept { VMAKE(ValueKind::U16, u16_value, v); }
Value Value::makeU32(std::uint32_t v) noexcept { VMAKE(ValueKind::U32, u32_value, v); }
Value Value::makeU64(std::uint64_t v) noexcept { VMAKE(ValueKind::U64, u64_value, v); }
Value Value::makeF32(float v) noexcept { VMAKE(ValueKind::F32, f32_value, v); }
Value Value::makeF64(double v) noexcept { VMAKE(ValueKind::F64, f64_value, v); }

Value Value::makeObjectRef(Object* o) noexcept { VMAKE(ValueKind::ObjectRef, object_value, o); }
Value Value::makeStringRef(Object* o) noexcept { VMAKE(ValueKind::StringRef, object_value, o); }
Value Value::makeFunctionRef(Object* o) noexcept { VMAKE(ValueKind::FunctionRef, object_value, o); }
Value Value::makeTypeRef(Object* o) noexcept { VMAKE(ValueKind::TypeRef, object_value, o); }

Value Value::makeNull() noexcept {
    Value v;
    v.kind_ = ValueKind::Null;
    v.storage_.object_value = nullptr;
    return v;
}

#undef VMAKE

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

ValueKind Value::getKind() const noexcept { return kind_; }
void Value::setKind(ValueKind k) noexcept { kind_ = k; }

bool Value::isValid() const noexcept { return kind_ != ValueKind::Invalid; }
bool Value::isVoid() const noexcept { return kind_ == ValueKind::Void; }
bool Value::isNull() const noexcept { return kind_ == ValueKind::Null; }

bool Value::isReferenceLike() const noexcept {
    return kind_ == ValueKind::ObjectRef ||
           kind_ == ValueKind::StringRef ||
           kind_ == ValueKind::FunctionRef ||
           kind_ == ValueKind::TypeRef;
}

bool Value::isInteger() const noexcept {
    return isSignedInteger() || isUnsignedInteger();
}

bool Value::isSignedInteger() const noexcept {
    return kind_ == ValueKind::I8 ||
           kind_ == ValueKind::I16 ||
           kind_ == ValueKind::I32 ||
           kind_ == ValueKind::I64;
}

bool Value::isUnsignedInteger() const noexcept {
    return kind_ == ValueKind::U8 ||
           kind_ == ValueKind::U16 ||
           kind_ == ValueKind::U32 ||
           kind_ == ValueKind::U64;
}

bool Value::isFloatingPoint() const noexcept {
    return kind_ == ValueKind::F32 || kind_ == ValueKind::F64;
}

bool Value::isNumeric() const noexcept {
    return isInteger() || isFloatingPoint();
}

/* ========================================================================= */
/* Getters                                                                   */
/* ========================================================================= */

#define VGET(expected, field) return kind_ == expected ? storage_.field : decltype(storage_.field){}

bool Value::asBool() const noexcept { VGET(ValueKind::Bool, bool_value); }
std::int8_t Value::asI8() const noexcept { VGET(ValueKind::I8, i8_value); }
std::int16_t Value::asI16() const noexcept { VGET(ValueKind::I16, i16_value); }
std::int32_t Value::asI32() const noexcept { VGET(ValueKind::I32, i32_value); }
std::int64_t Value::asI64() const noexcept { VGET(ValueKind::I64, i64_value); }
std::uint8_t Value::asU8() const noexcept { VGET(ValueKind::U8, u8_value); }
std::uint16_t Value::asU16() const noexcept { VGET(ValueKind::U16, u16_value); }
std::uint32_t Value::asU32() const noexcept { VGET(ValueKind::U32, u32_value); }
std::uint64_t Value::asU64() const noexcept { VGET(ValueKind::U64, u64_value); }
float Value::asF32() const noexcept { VGET(ValueKind::F32, f32_value); }
double Value::asF64() const noexcept { VGET(ValueKind::F64, f64_value); }
Object* Value::asObject() const noexcept {
    return isReferenceLike() ? storage_.object_value : nullptr;
}

#undef VGET

/* ========================================================================= */
/* Setters                                                                   */
/* ========================================================================= */

#define VSET(kind_enum, field, val) kind_ = kind_enum; storage_.field = val;

void Value::setBool(bool v) noexcept { VSET(ValueKind::Bool, bool_value, v); }
void Value::setI8(std::int8_t v) noexcept { VSET(ValueKind::I8, i8_value, v); }
void Value::setI16(std::int16_t v) noexcept { VSET(ValueKind::I16, i16_value, v); }
void Value::setI32(std::int32_t v) noexcept { VSET(ValueKind::I32, i32_value, v); }
void Value::setI64(std::int64_t v) noexcept { VSET(ValueKind::I64, i64_value, v); }
void Value::setU8(std::uint8_t v) noexcept { VSET(ValueKind::U8, u8_value, v); }
void Value::setU16(std::uint16_t v) noexcept { VSET(ValueKind::U16, u16_value, v); }
void Value::setU32(std::uint32_t v) noexcept { VSET(ValueKind::U32, u32_value, v); }
void Value::setU64(std::uint64_t v) noexcept { VSET(ValueKind::U64, u64_value, v); }
void Value::setF32(float v) noexcept { VSET(ValueKind::F32, f32_value, v); }
void Value::setF64(double v) noexcept { VSET(ValueKind::F64, f64_value, v); }
void Value::setObject(Object* o) noexcept { VSET(ValueKind::ObjectRef, object_value, o); }

#undef VSET

/* ========================================================================= */
/* Utilities                                                                 */
/* ========================================================================= */

void Value::clear() noexcept {
    kind_ = ValueKind::Invalid;
    storage_ = Storage{};
}

bool Value::equals(const Value& other) const noexcept {
    if (kind_ != other.kind_) return false;

    switch (kind_) {
        case ValueKind::Bool: return storage_.bool_value == other.storage_.bool_value;
        case ValueKind::I8: return storage_.i8_value == other.storage_.i8_value;
        case ValueKind::I16: return storage_.i16_value == other.storage_.i16_value;
        case ValueKind::I32: return storage_.i32_value == other.storage_.i32_value;
        case ValueKind::I64: return storage_.i64_value == other.storage_.i64_value;
        case ValueKind::U8: return storage_.u8_value == other.storage_.u8_value;
        case ValueKind::U16: return storage_.u16_value == other.storage_.u16_value;
        case ValueKind::U32: return storage_.u32_value == other.storage_.u32_value;
        case ValueKind::U64: return storage_.u64_value == other.storage_.u64_value;
        case ValueKind::F32: return storage_.f32_value == other.storage_.f32_value;
        case ValueKind::F64: return storage_.f64_value == other.storage_.f64_value;
        case ValueKind::ObjectRef:
        case ValueKind::StringRef:
        case ValueKind::FunctionRef:
        case ValueKind::TypeRef:
            return storage_.object_value == other.storage_.object_value;
        case ValueKind::Null: return true;
        default: return false;
    }
}

std::string Value::toString() const {
    std::ostringstream oss;

    switch (kind_) {
        case ValueKind::Void: return "void";
        case ValueKind::Bool: oss << (storage_.bool_value ? "true" : "false"); break;
        case ValueKind::I32: oss << storage_.i32_value; break;
        case ValueKind::I64: oss << storage_.i64_value; break;
        case ValueKind::U32: oss << storage_.u32_value; break;
        case ValueKind::U64: oss << storage_.u64_value; break;
        case ValueKind::F32: oss << storage_.f32_value; break;
        case ValueKind::F64: oss << storage_.f64_value; break;
        case ValueKind::Null: return "null";
        case ValueKind::ObjectRef: return "<object>";
        case ValueKind::StringRef: return "<string>";
        case ValueKind::FunctionRef: return "<function>";
        case ValueKind::TypeRef: return "<type>";
        default: return "<invalid>";
    }

    return oss.str();
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(ValueKind kind) noexcept {
    switch (kind) {
        case ValueKind::Invalid: return "invalid";
        case ValueKind::Void: return "void";
        case ValueKind::Bool: return "bool";
        case ValueKind::I8: return "i8";
        case ValueKind::I16: return "i16";
        case ValueKind::I32: return "i32";
        case ValueKind::I64: return "i64";
        case ValueKind::U8: return "u8";
        case ValueKind::U16: return "u16";
        case ValueKind::U32: return "u32";
        case ValueKind::U64: return "u64";
        case ValueKind::F32: return "f32";
        case ValueKind::F64: return "f64";
        case ValueKind::ObjectRef: return "object";
        case ValueKind::StringRef: return "string";
        case ValueKind::FunctionRef: return "function";
        case ValueKind::TypeRef: return "type";
        case ValueKind::Null: return "null";
        default: return "unknown";
    }
}

} /* namespace runtime */
} /* namespace veyra */