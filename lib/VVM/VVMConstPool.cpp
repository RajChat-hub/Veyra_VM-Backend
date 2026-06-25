#include "veyra/VVM/VVMConstPool.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <sstream>
#include <utility>

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* VVMConstant                                                               */
/* ========================================================================= */

VVMConstant::VVMConstant() noexcept
    : kind_(VVMConstantKind::Invalid),
      storage_(),
      string_value_() {}

VVMConstant VVMConstant::makeBool(bool value) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::Bool;
    c.storage_.bool_value = value;
    return c;
}

VVMConstant VVMConstant::makeI32(std::int32_t value) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::I32;
    c.storage_.i32_value = value;
    return c;
}

VVMConstant VVMConstant::makeI64(std::int64_t value) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::I64;
    c.storage_.i64_value = value;
    return c;
}

VVMConstant VVMConstant::makeU32(std::uint32_t value) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::U32;
    c.storage_.u32_value = value;
    return c;
}

VVMConstant VVMConstant::makeU64(std::uint64_t value) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::U64;
    c.storage_.u64_value = value;
    return c;
}

VVMConstant VVMConstant::makeF32(float value) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::F32;
    c.storage_.f32_value = value;
    return c;
}

VVMConstant VVMConstant::makeF64(double value) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::F64;
    c.storage_.f64_value = value;
    return c;
}

VVMConstant VVMConstant::makeString(const std::string& value) {
    VVMConstant c;
    c.kind_ = VVMConstantKind::String;
    c.string_value_ = value;
    return c;
}

VVMConstant VVMConstant::makeString(std::string&& value) {
    VVMConstant c;
    c.kind_ = VVMConstantKind::String;
    c.string_value_ = std::move(value);
    return c;
}

VVMConstant VVMConstant::makeTypeRef(std::uint32_t type_index) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::TypeRef;
    c.storage_.u32_value = type_index;
    return c;
}

VVMConstant VVMConstant::makeFunctionRef(std::uint32_t function_index) noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::FunctionRef;
    c.storage_.u32_value = function_index;
    return c;
}

VVMConstant VVMConstant::makeNull() noexcept {
    VVMConstant c;
    c.kind_ = VVMConstantKind::Null;
    c.storage_.u64_value = 0;
    return c;
}

VVMConstantKind VVMConstant::getKind() const noexcept {
    return kind_;
}

void VVMConstant::setKind(VVMConstantKind kind) noexcept {
    kind_ = kind;
}

bool VVMConstant::isValid() const noexcept {
    return kind_ != VVMConstantKind::Invalid;
}

bool VVMConstant::isString() const noexcept {
    return kind_ == VVMConstantKind::String;
}

bool VVMConstant::isNumeric() const noexcept {
    switch (kind_) {
        case VVMConstantKind::I32:
        case VVMConstantKind::I64:
        case VVMConstantKind::U32:
        case VVMConstantKind::U64:
        case VVMConstantKind::F32:
        case VVMConstantKind::F64:
            return true;
        default:
            return false;
    }
}

bool VVMConstant::asBool() const noexcept {
    return storage_.bool_value;
}

std::int32_t VVMConstant::asI32() const noexcept {
    return storage_.i32_value;
}

std::int64_t VVMConstant::asI64() const noexcept {
    return storage_.i64_value;
}

std::uint32_t VVMConstant::asU32() const noexcept {
    return storage_.u32_value;
}

std::uint64_t VVMConstant::asU64() const noexcept {
    return storage_.u64_value;
}

float VVMConstant::asF32() const noexcept {
    return storage_.f32_value;
}

double VVMConstant::asF64() const noexcept {
    return storage_.f64_value;
}

const std::string& VVMConstant::asString() const noexcept {
    return string_value_;
}

void VVMConstant::setBool(bool value) noexcept {
    kind_ = VVMConstantKind::Bool;
    storage_.bool_value = value;
    string_value_.clear();
}

void VVMConstant::setI32(std::int32_t value) noexcept {
    kind_ = VVMConstantKind::I32;
    storage_.i32_value = value;
    string_value_.clear();
}

void VVMConstant::setI64(std::int64_t value) noexcept {
    kind_ = VVMConstantKind::I64;
    storage_.i64_value = value;
    string_value_.clear();
}

void VVMConstant::setU32(std::uint32_t value) noexcept {
    kind_ = VVMConstantKind::U32;
    storage_.u32_value = value;
    string_value_.clear();
}

void VVMConstant::setU64(std::uint64_t value) noexcept {
    kind_ = VVMConstantKind::U64;
    storage_.u64_value = value;
    string_value_.clear();
}

void VVMConstant::setF32(float value) noexcept {
    kind_ = VVMConstantKind::F32;
    storage_.f32_value = value;
    string_value_.clear();
}

void VVMConstant::setF64(double value) noexcept {
    kind_ = VVMConstantKind::F64;
    storage_.f64_value = value;
    string_value_.clear();
}

void VVMConstant::setString(const std::string& value) {
    kind_ = VVMConstantKind::String;
    string_value_ = value;
    storage_.u64_value = 0;
}

void VVMConstant::setString(std::string&& value) {
    kind_ = VVMConstantKind::String;
    string_value_ = std::move(value);
    storage_.u64_value = 0;
}

bool VVMConstant::equals(const VVMConstant& other) const noexcept {
    if (kind_ != other.kind_) {
        return false;
    }

    switch (kind_) {
        case VVMConstantKind::Invalid:
        case VVMConstantKind::Null:
            return true;
        case VVMConstantKind::Bool:
            return storage_.bool_value == other.storage_.bool_value;
        case VVMConstantKind::I32:
            return storage_.i32_value == other.storage_.i32_value;
        case VVMConstantKind::I64:
            return storage_.i64_value == other.storage_.i64_value;
        case VVMConstantKind::U32:
        case VVMConstantKind::TypeRef:
        case VVMConstantKind::FunctionRef:
            return storage_.u32_value == other.storage_.u32_value;
        case VVMConstantKind::U64:
            return storage_.u64_value == other.storage_.u64_value;
        case VVMConstantKind::F32:
            return storage_.f32_value == other.storage_.f32_value;
        case VVMConstantKind::F64:
            return storage_.f64_value == other.storage_.f64_value;
        case VVMConstantKind::String:
            return string_value_ == other.string_value_;
        default:
            return false;
    }
}

std::string VVMConstant::toString() const {
    std::ostringstream out;

    switch (kind_) {
        case VVMConstantKind::Invalid:
            return "<invalid>";
        case VVMConstantKind::Bool:
            return storage_.bool_value ? "true" : "false";
        case VVMConstantKind::I32:
            out << storage_.i32_value;
            return out.str();
        case VVMConstantKind::I64:
            out << storage_.i64_value;
            return out.str();
        case VVMConstantKind::U32:
            out << storage_.u32_value;
            return out.str();
        case VVMConstantKind::U64:
            out << storage_.u64_value;
            return out.str();
        case VVMConstantKind::F32:
            out << storage_.f32_value;
            return out.str();
        case VVMConstantKind::F64:
            out << storage_.f64_value;
            return out.str();
        case VVMConstantKind::String:
            return string_value_;
        case VVMConstantKind::TypeRef:
            out << "type#" << storage_.u32_value;
            return out.str();
        case VVMConstantKind::FunctionRef:
            out << "func#" << storage_.u32_value;
            return out.str();
        case VVMConstantKind::Null:
            return "null";
        default:
            return "<unknown>";
    }
}

/* ========================================================================= */
/* VVMConstPool                                                              */
/* ========================================================================= */

VVMConstPool::VVMConstPool()
    : entries_() {}

std::vector<VVMConstant>& VVMConstPool::entries() noexcept {
    return entries_;
}

const std::vector<VVMConstant>& VVMConstPool::entries() const noexcept {
    return entries_;
}

std::size_t VVMConstPool::add(const VVMConstant& constant) {
    entries_.push_back(constant);
    return entries_.size() - 1u;
}

std::size_t VVMConstPool::add(VVMConstant&& constant) {
    entries_.push_back(std::move(constant));
    return entries_.size() - 1u;
}

std::size_t VVMConstPool::addBool(bool value) {
    return add(VVMConstant::makeBool(value));
}

std::size_t VVMConstPool::addI32(std::int32_t value) {
    return add(VVMConstant::makeI32(value));
}

std::size_t VVMConstPool::addI64(std::int64_t value) {
    return add(VVMConstant::makeI64(value));
}

std::size_t VVMConstPool::addU32(std::uint32_t value) {
    return add(VVMConstant::makeU32(value));
}

std::size_t VVMConstPool::addU64(std::uint64_t value) {
    return add(VVMConstant::makeU64(value));
}

std::size_t VVMConstPool::addF32(float value) {
    return add(VVMConstant::makeF32(value));
}

std::size_t VVMConstPool::addF64(double value) {
    return add(VVMConstant::makeF64(value));
}

std::size_t VVMConstPool::addString(const std::string& value) {
    return add(VVMConstant::makeString(value));
}

std::size_t VVMConstPool::addString(std::string&& value) {
    return add(VVMConstant::makeString(std::move(value)));
}

std::size_t VVMConstPool::addTypeRef(std::uint32_t type_index) {
    return add(VVMConstant::makeTypeRef(type_index));
}

std::size_t VVMConstPool::addFunctionRef(std::uint32_t function_index) {
    return add(VVMConstant::makeFunctionRef(function_index));
}

std::size_t VVMConstPool::addNull() {
    return add(VVMConstant::makeNull());
}

const VVMConstant* VVMConstPool::get(std::size_t index) const noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

VVMConstant* VVMConstPool::get(std::size_t index) noexcept {
    if (index >= entries_.size()) {
        return nullptr;
    }
    return &entries_[index];
}

const VVMConstant* VVMConstPool::findFirstEqual(const VVMConstant& constant) const noexcept {
    const std::size_t index = findFirstEqualIndex(constant);
    if (index == kInvalidIndex) {
        return nullptr;
    }
    return &entries_[index];
}

std::size_t VVMConstPool::findFirstEqualIndex(const VVMConstant& constant) const noexcept {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].equals(constant)) {
            return i;
        }
    }
    return kInvalidIndex;
}

std::size_t VVMConstPool::size() const noexcept {
    return entries_.size();
}

bool VVMConstPool::empty() const noexcept {
    return entries_.empty();
}

void VVMConstPool::clear() noexcept {
    entries_.clear();
}

bool VVMConstPool::isWellFormed() const noexcept {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (!entries_[i].isValid()) {
            return false;
        }
    }
    return true;
}

} /* namespace vvm */
} /* namespace veyra */