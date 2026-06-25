#include "veyra/VVM/VVMValue.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <sstream>

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Constructor                                                               */
/* ========================================================================= */

VVMValue::VVMValue() noexcept
    : kind_(VVMValueKind::Invalid), storage_() {}

/* ========================================================================= */
/* Factory methods                                                           */
/* ========================================================================= */

VVMValue VVMValue::makeVoid() noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::Void;
    return v;
}

VVMValue VVMValue::makeBool(bool value) noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::Bool;
    v.storage_.bool_value = value;
    return v;
}

#define DEFINE_INT_FACTORY(name, field, kind_enum) \
VVMValue VVMValue::name(decltype(Storage::field) value) noexcept { \
    VVMValue v; \
    v.kind_ = VVMValueKind::kind_enum; \
    v.storage_.field = value; \
    return v; \
}

DEFINE_INT_FACTORY(makeI8, i8_value, I8)
DEFINE_INT_FACTORY(makeI16, i16_value, I16)
DEFINE_INT_FACTORY(makeI32, i32_value, I32)
DEFINE_INT_FACTORY(makeI64, i64_value, I64)
DEFINE_INT_FACTORY(makeU8, u8_value, U8)
DEFINE_INT_FACTORY(makeU16, u16_value, U16)
DEFINE_INT_FACTORY(makeU32, u32_value, U32)
DEFINE_INT_FACTORY(makeU64, u64_value, U64)

#undef DEFINE_INT_FACTORY

VVMValue VVMValue::makeF32(float value) noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::F32;
    v.storage_.f32_value = value;
    return v;
}

VVMValue VVMValue::makeF64(double value) noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::F64;
    v.storage_.f64_value = value;
    return v;
}

VVMValue VVMValue::makeStringRef(std::uint64_t handle) noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::StringRef;
    v.storage_.ref_handle = handle;
    return v;
}

VVMValue VVMValue::makeObjectRef(std::uint64_t handle) noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::ObjectRef;
    v.storage_.ref_handle = handle;
    return v;
}

VVMValue VVMValue::makeFunctionRef(std::uint64_t handle) noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::FunctionRef;
    v.storage_.ref_handle = handle;
    return v;
}

VVMValue VVMValue::makeTypeRef(std::uint64_t handle) noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::TypeRef;
    v.storage_.ref_handle = handle;
    return v;
}

VVMValue VVMValue::makeNullRef() noexcept {
    VVMValue v;
    v.kind_ = VVMValueKind::NullRef;
    v.storage_.ref_handle = 0;
    return v;
}

/* ========================================================================= */
/* Kind                                                                      */
/* ========================================================================= */

VVMValueKind VVMValue::getKind() const noexcept {
    return kind_;
}

void VVMValue::setKind(VVMValueKind kind) noexcept {
    kind_ = kind;
}

/* ========================================================================= */
/* Classification                                                            */
/* ========================================================================= */

bool VVMValue::isValid() const noexcept {
    return kind_ != VVMValueKind::Invalid;
}

bool VVMValue::isVoid() const noexcept {
    return kind_ == VVMValueKind::Void;
}

bool VVMValue::isNullRef() const noexcept {
    return kind_ == VVMValueKind::NullRef;
}

bool VVMValue::isReferenceLike() const noexcept {
    return kind_ == VVMValueKind::StringRef ||
           kind_ == VVMValueKind::ObjectRef ||
           kind_ == VVMValueKind::FunctionRef ||
           kind_ == VVMValueKind::TypeRef ||
           kind_ == VVMValueKind::NullRef;
}

bool VVMValue::isNumeric() const noexcept {
    return isSignedInteger() || isUnsignedInteger() || isFloatingPoint();
}

bool VVMValue::isSignedInteger() const noexcept {
    return kind_ == VVMValueKind::I8 ||
           kind_ == VVMValueKind::I16 ||
           kind_ == VVMValueKind::I32 ||
           kind_ == VVMValueKind::I64;
}

bool VVMValue::isUnsignedInteger() const noexcept {
    return kind_ == VVMValueKind::U8 ||
           kind_ == VVMValueKind::U16 ||
           kind_ == VVMValueKind::U32 ||
           kind_ == VVMValueKind::U64;
}

bool VVMValue::isFloatingPoint() const noexcept {
    return kind_ == VVMValueKind::F32 ||
           kind_ == VVMValueKind::F64;
}

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

bool VVMValue::asBool() const noexcept { return storage_.bool_value; }
std::int8_t VVMValue::asI8() const noexcept { return storage_.i8_value; }
std::int16_t VVMValue::asI16() const noexcept { return storage_.i16_value; }
std::int32_t VVMValue::asI32() const noexcept { return storage_.i32_value; }
std::int64_t VVMValue::asI64() const noexcept { return storage_.i64_value; }
std::uint8_t VVMValue::asU8() const noexcept { return storage_.u8_value; }
std::uint16_t VVMValue::asU16() const noexcept { return storage_.u16_value; }
std::uint32_t VVMValue::asU32() const noexcept { return storage_.u32_value; }
std::uint64_t VVMValue::asU64() const noexcept { return storage_.u64_value; }
float VVMValue::asF32() const noexcept { return storage_.f32_value; }
double VVMValue::asF64() const noexcept { return storage_.f64_value; }
std::uint64_t VVMValue::asHandle() const noexcept { return storage_.ref_handle; }

/* ========================================================================= */
/* Mutators                                                                  */
/* ========================================================================= */

void VVMValue::setBool(bool value) noexcept { storage_.bool_value = value; }
void VVMValue::setI8(std::int8_t value) noexcept { storage_.i8_value = value; }
void VVMValue::setI16(std::int16_t value) noexcept { storage_.i16_value = value; }
void VVMValue::setI32(std::int32_t value) noexcept { storage_.i32_value = value; }
void VVMValue::setI64(std::int64_t value) noexcept { storage_.i64_value = value; }
void VVMValue::setU8(std::uint8_t value) noexcept { storage_.u8_value = value; }
void VVMValue::setU16(std::uint16_t value) noexcept { storage_.u16_value = value; }
void VVMValue::setU32(std::uint32_t value) noexcept { storage_.u32_value = value; }
void VVMValue::setU64(std::uint64_t value) noexcept { storage_.u64_value = value; }
void VVMValue::setF32(float value) noexcept { storage_.f32_value = value; }
void VVMValue::setF64(double value) noexcept { storage_.f64_value = value; }
void VVMValue::setHandle(std::uint64_t handle) noexcept { storage_.ref_handle = handle; }

/* ========================================================================= */
/* Clear                                                                     */
/* ========================================================================= */

void VVMValue::clear() noexcept {
    kind_ = VVMValueKind::Invalid;
    storage_ = Storage{};
}

/* ========================================================================= */
/* Comparison                                                                */
/* ========================================================================= */

bool VVMValue::equals(const VVMValue& other) const noexcept {
    if (kind_ != other.kind_) return false;

    switch (kind_) {
        case VVMValueKind::Bool: return storage_.bool_value == other.storage_.bool_value;
        case VVMValueKind::I8: return storage_.i8_value == other.storage_.i8_value;
        case VVMValueKind::I16: return storage_.i16_value == other.storage_.i16_value;
        case VVMValueKind::I32: return storage_.i32_value == other.storage_.i32_value;
        case VVMValueKind::I64: return storage_.i64_value == other.storage_.i64_value;
        case VVMValueKind::U8: return storage_.u8_value == other.storage_.u8_value;
        case VVMValueKind::U16: return storage_.u16_value == other.storage_.u16_value;
        case VVMValueKind::U32: return storage_.u32_value == other.storage_.u32_value;
        case VVMValueKind::U64: return storage_.u64_value == other.storage_.u64_value;
        case VVMValueKind::F32: return storage_.f32_value == other.storage_.f32_value;
        case VVMValueKind::F64: return storage_.f64_value == other.storage_.f64_value;
        default: return storage_.ref_handle == other.storage_.ref_handle;
    }
}

/* ========================================================================= */
/* String conversion                                                         */
/* ========================================================================= */

std::string VVMValue::toString() const {
    std::ostringstream oss;

    switch (kind_) {
        case VVMValueKind::Void: return "void";
        case VVMValueKind::Bool: oss << (storage_.bool_value ? "true" : "false"); break;
        case VVMValueKind::I32: oss << storage_.i32_value; break;
        case VVMValueKind::I64: oss << storage_.i64_value; break;
        case VVMValueKind::U32: oss << storage_.u32_value; break;
        case VVMValueKind::U64: oss << storage_.u64_value; break;
        case VVMValueKind::F32: oss << storage_.f32_value; break;
        case VVMValueKind::F64: oss << storage_.f64_value; break;
        case VVMValueKind::NullRef: return "null";
        default:
            oss << "ref(" << storage_.ref_handle << ")";
            break;
    }

    return oss.str();
}

} /* namespace vvm */
} /* namespace veyra */