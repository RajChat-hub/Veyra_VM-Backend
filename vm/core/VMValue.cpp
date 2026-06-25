#include "veyravm/VMValue.h"

#include <sstream>
#include <utility>

namespace veyra {
namespace vm {

VMValue::VMValue() noexcept
    : kind_(VMValueKind::Invalid),
      storage_() {}

/* ========================================================================= */
/* Static factories                                                          */
/* ========================================================================= */

VMValue VMValue::makeVoid() noexcept {
    VMValue value;
    value.kind_ = VMValueKind::Void;
    return value;
}

VMValue VMValue::makeBool(bool value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::Bool;
    result.storage_.bool_value = value;
    return result;
}

VMValue VMValue::makeI8(std::int8_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::I8;
    result.storage_.i8_value = value;
    return result;
}

VMValue VMValue::makeI16(std::int16_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::I16;
    result.storage_.i16_value = value;
    return result;
}

VMValue VMValue::makeI32(std::int32_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::I32;
    result.storage_.i32_value = value;
    return result;
}

VMValue VMValue::makeI64(std::int64_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::I64;
    result.storage_.i64_value = value;
    return result;
}

VMValue VMValue::makeU8(std::uint8_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::U8;
    result.storage_.u8_value = value;
    return result;
}

VMValue VMValue::makeU16(std::uint16_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::U16;
    result.storage_.u16_value = value;
    return result;
}

VMValue VMValue::makeU32(std::uint32_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::U32;
    result.storage_.u32_value = value;
    return result;
}

VMValue VMValue::makeU64(std::uint64_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::U64;
    result.storage_.u64_value = value;
    return result;
}

VMValue VMValue::makeF32(float value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::F32;
    result.storage_.f32_value = value;
    return result;
}

VMValue VMValue::makeF64(double value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::F64;
    result.storage_.f64_value = value;
    return result;
}

VMValue VMValue::makeHandle(std::uint64_t value) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::Handle;
    result.storage_.u64_value = value;
    return result;
}

VMValue VMValue::makeObjectRef(runtime::Object* object) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::ObjectRef;
    result.storage_.object_value = object;
    return result;
}

VMValue VMValue::makeStringRef(runtime::Object* object) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::StringRef;
    result.storage_.object_value = object;
    return result;
}

VMValue VMValue::makeFunctionRef(runtime::Object* object) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::FunctionRef;
    result.storage_.object_value = object;
    return result;
}

VMValue VMValue::makeTypeRef(runtime::Object* object) noexcept {
    VMValue result;
    result.kind_ = VMValueKind::TypeRef;
    result.storage_.object_value = object;
    return result;
}

VMValue VMValue::makeNull() noexcept {
    VMValue result;
    result.kind_ = VMValueKind::Null;
    result.storage_.object_value = nullptr;
    return result;
}

/* ========================================================================= */
/* Kind / classification                                                     */
/* ========================================================================= */

VMValueKind VMValue::getKind() const noexcept {
    return kind_;
}

void VMValue::setKind(VMValueKind kind) noexcept {
    kind_ = kind;
}

bool VMValue::isValid() const noexcept {
    return isValidValueKind(kind_);
}

bool VMValue::isVoid() const noexcept {
    return kind_ == VMValueKind::Void;
}

bool VMValue::isNull() const noexcept {
    return kind_ == VMValueKind::Null;
}

bool VMValue::isReferenceLike() const noexcept {
    switch (kind_) {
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

bool VMValue::isHandleLike() const noexcept {
    return kind_ == VMValueKind::Handle;
}

bool VMValue::isInteger() const noexcept {
    return isSignedInteger() || isUnsignedInteger();
}

bool VMValue::isSignedInteger() const noexcept {
    switch (kind_) {
        case VMValueKind::I8:
        case VMValueKind::I16:
        case VMValueKind::I32:
        case VMValueKind::I64:
            return true;
        default:
            return false;
    }
}

bool VMValue::isUnsignedInteger() const noexcept {
    switch (kind_) {
        case VMValueKind::U8:
        case VMValueKind::U16:
        case VMValueKind::U32:
        case VMValueKind::U64:
            return true;
        default:
            return false;
    }
}

bool VMValue::isFloatingPoint() const noexcept {
    return kind_ == VMValueKind::F32 || kind_ == VMValueKind::F64;
}

bool VMValue::isNumeric() const noexcept {
    return isInteger() || isFloatingPoint();
}

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

bool VMValue::asBool() const noexcept {
    return storage_.bool_value;
}

std::int8_t VMValue::asI8() const noexcept {
    return storage_.i8_value;
}

std::int16_t VMValue::asI16() const noexcept {
    return storage_.i16_value;
}

std::int32_t VMValue::asI32() const noexcept {
    return storage_.i32_value;
}

std::int64_t VMValue::asI64() const noexcept {
    return storage_.i64_value;
}

std::uint8_t VMValue::asU8() const noexcept {
    return storage_.u8_value;
}

std::uint16_t VMValue::asU16() const noexcept {
    return storage_.u16_value;
}

std::uint32_t VMValue::asU32() const noexcept {
    return storage_.u32_value;
}

std::uint64_t VMValue::asU64() const noexcept {
    return storage_.u64_value;
}

float VMValue::asF32() const noexcept {
    return storage_.f32_value;
}

double VMValue::asF64() const noexcept {
    return storage_.f64_value;
}

std::uint64_t VMValue::asHandle() const noexcept {
    return storage_.u64_value;
}

runtime::Object* VMValue::asObject() const noexcept {
    return storage_.object_value;
}

/* ========================================================================= */
/* Mutators                                                                  */
/* ========================================================================= */

void VMValue::setBool(bool value) noexcept {
    kind_ = VMValueKind::Bool;
    storage_.bool_value = value;
}

void VMValue::setI8(std::int8_t value) noexcept {
    kind_ = VMValueKind::I8;
    storage_.i8_value = value;
}

void VMValue::setI16(std::int16_t value) noexcept {
    kind_ = VMValueKind::I16;
    storage_.i16_value = value;
}

void VMValue::setI32(std::int32_t value) noexcept {
    kind_ = VMValueKind::I32;
    storage_.i32_value = value;
}

void VMValue::setI64(std::int64_t value) noexcept {
    kind_ = VMValueKind::I64;
    storage_.i64_value = value;
}

void VMValue::setU8(std::uint8_t value) noexcept {
    kind_ = VMValueKind::U8;
    storage_.u8_value = value;
}

void VMValue::setU16(std::uint16_t value) noexcept {
    kind_ = VMValueKind::U16;
    storage_.u16_value = value;
}

void VMValue::setU32(std::uint32_t value) noexcept {
    kind_ = VMValueKind::U32;
    storage_.u32_value = value;
}

void VMValue::setU64(std::uint64_t value) noexcept {
    kind_ = VMValueKind::U64;
    storage_.u64_value = value;
}

void VMValue::setF32(float value) noexcept {
    kind_ = VMValueKind::F32;
    storage_.f32_value = value;
}

void VMValue::setF64(double value) noexcept {
    kind_ = VMValueKind::F64;
    storage_.f64_value = value;
}

void VMValue::setHandle(std::uint64_t value) noexcept {
    kind_ = VMValueKind::Handle;
    storage_.u64_value = value;
}

void VMValue::setObject(runtime::Object* object) noexcept {
    if (kind_ != VMValueKind::ObjectRef &&
        kind_ != VMValueKind::StringRef &&
        kind_ != VMValueKind::FunctionRef &&
        kind_ != VMValueKind::TypeRef &&
        kind_ != VMValueKind::Null) {
        kind_ = VMValueKind::ObjectRef;
    }

    if (object == nullptr) {
        kind_ = VMValueKind::Null;
    }

    storage_.object_value = object;
}

void VMValue::clear() noexcept {
    kind_ = VMValueKind::Invalid;
    storage_ = Storage();
}

/* ========================================================================= */
/* Equality / formatting                                                     */
/* ========================================================================= */

bool VMValue::equals(const VMValue& other) const noexcept {
    if (kind_ != other.kind_) {
        return false;
    }

    switch (kind_) {
        case VMValueKind::Invalid:
        case VMValueKind::Void:
            return true;

        case VMValueKind::Bool:
            return asBool() == other.asBool();

        case VMValueKind::I8:
            return asI8() == other.asI8();
        case VMValueKind::I16:
            return asI16() == other.asI16();
        case VMValueKind::I32:
            return asI32() == other.asI32();
        case VMValueKind::I64:
            return asI64() == other.asI64();

        case VMValueKind::U8:
            return asU8() == other.asU8();
        case VMValueKind::U16:
            return asU16() == other.asU16();
        case VMValueKind::U32:
            return asU32() == other.asU32();
        case VMValueKind::U64:
            return asU64() == other.asU64();

        case VMValueKind::F32:
            return asF32() == other.asF32();
        case VMValueKind::F64:
            return asF64() == other.asF64();

        case VMValueKind::Handle:
            return asHandle() == other.asHandle();

        case VMValueKind::ObjectRef:
        case VMValueKind::StringRef:
        case VMValueKind::FunctionRef:
        case VMValueKind::TypeRef:
        case VMValueKind::Null:
            return asObject() == other.asObject();

        default:
            return false;
    }
}

std::string VMValue::toString() const {
    std::ostringstream out;

    switch (kind_) {
        case VMValueKind::Invalid:
            return "<invalid>";
        case VMValueKind::Void:
            return "void";
        case VMValueKind::Bool:
            return asBool() ? "true" : "false";
        case VMValueKind::I8:
            out << static_cast<int>(asI8());
            return out.str();
        case VMValueKind::I16:
            out << asI16();
            return out.str();
        case VMValueKind::I32:
            out << asI32();
            return out.str();
        case VMValueKind::I64:
            out << asI64();
            return out.str();
        case VMValueKind::U8:
            out << static_cast<unsigned int>(asU8());
            return out.str();
        case VMValueKind::U16:
            out << asU16();
            return out.str();
        case VMValueKind::U32:
            out << asU32();
            return out.str();
        case VMValueKind::U64:
            out << asU64();
            return out.str();
        case VMValueKind::F32:
            out << asF32();
            return out.str();
        case VMValueKind::F64:
            out << asF64();
            return out.str();
        case VMValueKind::Handle:
            out << "handle(" << asHandle() << ")";
            return out.str();
        case VMValueKind::ObjectRef:
            out << "object@" << static_cast<const void*>(asObject());
            return out.str();
        case VMValueKind::StringRef:
            out << "string@" << static_cast<const void*>(asObject());
            return out.str();
        case VMValueKind::FunctionRef:
            out << "function@" << static_cast<const void*>(asObject());
            return out.str();
        case VMValueKind::TypeRef:
            out << "type@" << static_cast<const void*>(asObject());
            return out.str();
        case VMValueKind::Null:
            return "null";
        default:
            return "<unknown>";
    }
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(VMValueKind kind) noexcept {
    switch (kind) {
        case VMValueKind::Invalid:
            return "invalid";
        case VMValueKind::Void:
            return "void";
        case VMValueKind::Bool:
            return "bool";
        case VMValueKind::I8:
            return "i8";
        case VMValueKind::I16:
            return "i16";
        case VMValueKind::I32:
            return "i32";
        case VMValueKind::I64:
            return "i64";
        case VMValueKind::U8:
            return "u8";
        case VMValueKind::U16:
            return "u16";
        case VMValueKind::U32:
            return "u32";
        case VMValueKind::U64:
            return "u64";
        case VMValueKind::F32:
            return "f32";
        case VMValueKind::F64:
            return "f64";
        case VMValueKind::Handle:
            return "handle";
        case VMValueKind::ObjectRef:
            return "object-ref";
        case VMValueKind::StringRef:
            return "string-ref";
        case VMValueKind::FunctionRef:
            return "function-ref";
        case VMValueKind::TypeRef:
            return "type-ref";
        case VMValueKind::Null:
            return "null";
        default:
            return "unknown";
    }
}

bool isWellFormed(const VMValue& value) noexcept {
    if (!value.isValid()) {
        return false;
    }

    if (value.isNull()) {
        return value.asObject() == nullptr;
    }

    return true;
}

} /* namespace vm */
} /* namespace veyra */