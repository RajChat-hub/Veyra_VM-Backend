#include "veyra/VVM/VVMType.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

VVMType::VVMType()
    : name_(),
      kind_(VVMTypeKind::Invalid),
      flags_(0),
      element_type_index_(0),
      return_type_index_(0),
      array_length_(0),
      sizeof_(0),
      alignment_(0),
      parameter_type_indices_(),
      fields_(),
      variants_() {}

VVMType::VVMType(VVMTypeKind kind)
    : VVMType() {
    kind_ = kind;
}

VVMType::VVMType(VVMTypeKind kind, std::string name)
    : VVMType(kind) {
    name_ = std::move(name);
}

/* ========================================================================= */
/* Name                                                                      */
/* ========================================================================= */

const std::string& VVMType::getName() const noexcept {
    return name_;
}

void VVMType::setName(const std::string& name) {
    name_ = name;
}

void VVMType::setName(std::string&& name) {
    name_ = std::move(name);
}

/* ========================================================================= */
/* Kind                                                                      */
/* ========================================================================= */

VVMTypeKind VVMType::getKind() const noexcept {
    return kind_;
}

void VVMType::setKind(VVMTypeKind kind) noexcept {
    kind_ = kind;
}

/* ========================================================================= */
/* Flags                                                                     */
/* ========================================================================= */

std::uint32_t VVMType::getFlagsRaw() const noexcept {
    return flags_;
}

bool VVMType::hasFlag(VVMTypeFlag flag) const noexcept {
    return (flags_ & static_cast<std::uint32_t>(flag)) != 0;
}

void VVMType::addFlag(VVMTypeFlag flag) noexcept {
    flags_ |= static_cast<std::uint32_t>(flag);
}

void VVMType::clearFlag(VVMTypeFlag flag) noexcept {
    flags_ &= ~static_cast<std::uint32_t>(flag);
}

void VVMType::setFlags(std::uint32_t flags) noexcept {
    flags_ = flags;
}

/* ========================================================================= */
/* Classification helpers                                                    */
/* ========================================================================= */

bool VVMType::isPrimitive() const noexcept {
    return hasFlag(VVMTypeFlag::Primitive);
}

bool VVMType::isAggregate() const noexcept {
    return hasFlag(VVMTypeFlag::Aggregate);
}

bool VVMType::isReferenceLike() const noexcept {
    return hasFlag(VVMTypeFlag::ReferenceLike);
}

bool VVMType::isCallable() const noexcept {
    return hasFlag(VVMTypeFlag::Callable);
}

bool VVMType::isSized() const noexcept {
    return hasFlag(VVMTypeFlag::Sized);
}

/* ========================================================================= */
/* Core properties                                                           */
/* ========================================================================= */

std::uint32_t VVMType::getElementTypeIndex() const noexcept {
    return element_type_index_;
}

void VVMType::setElementTypeIndex(std::uint32_t type_index) noexcept {
    element_type_index_ = type_index;
}

std::uint32_t VVMType::getReturnTypeIndex() const noexcept {
    return return_type_index_;
}

void VVMType::setReturnTypeIndex(std::uint32_t type_index) noexcept {
    return_type_index_ = type_index;
}

std::uint32_t VVMType::getArrayLength() const noexcept {
    return array_length_;
}

void VVMType::setArrayLength(std::uint32_t length) noexcept {
    array_length_ = length;
}

std::uint32_t VVMType::getSizeOf() const noexcept {
    return sizeof_;
}

void VVMType::setSizeOf(std::uint32_t size) noexcept {
    sizeof_ = size;
}

std::uint32_t VVMType::getAlignment() const noexcept {
    return alignment_;
}

void VVMType::setAlignment(std::uint32_t alignment) noexcept {
    alignment_ = alignment;
}

/* ========================================================================= */
/* Parameter types (function types)                                          */
/* ========================================================================= */

std::vector<std::uint32_t>& VVMType::parameterTypeIndices() noexcept {
    return parameter_type_indices_;
}

const std::vector<std::uint32_t>& VVMType::parameterTypeIndices() const noexcept {
    return parameter_type_indices_;
}

std::size_t VVMType::addParameterTypeIndex(std::uint32_t type_index) {
    parameter_type_indices_.push_back(type_index);
    return parameter_type_indices_.size() - 1;
}

std::size_t VVMType::getParameterCount() const noexcept {
    return parameter_type_indices_.size();
}

/* ========================================================================= */
/* Struct fields                                                             */
/* ========================================================================= */

std::vector<VVMStructField>& VVMType::fields() noexcept {
    return fields_;
}

const std::vector<VVMStructField>& VVMType::fields() const noexcept {
    return fields_;
}

std::size_t VVMType::addField(const VVMStructField& field) {
    fields_.push_back(field);
    return fields_.size() - 1;
}

std::size_t VVMType::addField(VVMStructField&& field) {
    fields_.push_back(std::move(field));
    return fields_.size() - 1;
}

std::size_t VVMType::getFieldCount() const noexcept {
    return fields_.size();
}

VVMStructField* VVMType::findFieldByName(const std::string& name) noexcept {
    for (auto& f : fields_) {
        if (f.name == name) return &f;
    }
    return nullptr;
}

const VVMStructField* VVMType::findFieldByName(const std::string& name) const noexcept {
    for (const auto& f : fields_) {
        if (f.name == name) return &f;
    }
    return nullptr;
}

std::size_t VVMType::findFieldIndexByName(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < fields_.size(); ++i) {
        if (fields_[i].name == name) return i;
    }
    return kInvalidIndex;
}

/* ========================================================================= */
/* Enum variants                                                             */
/* ========================================================================= */

std::vector<VVMEnumVariant>& VVMType::variants() noexcept {
    return variants_;
}

const std::vector<VVMEnumVariant>& VVMType::variants() const noexcept {
    return variants_;
}

std::size_t VVMType::addVariant(const VVMEnumVariant& variant) {
    variants_.push_back(variant);
    return variants_.size() - 1;
}

std::size_t VVMType::addVariant(VVMEnumVariant&& variant) {
    variants_.push_back(std::move(variant));
    return variants_.size() - 1;
}

std::size_t VVMType::getVariantCount() const noexcept {
    return variants_.size();
}

VVMEnumVariant* VVMType::findVariantByName(const std::string& name) noexcept {
    for (auto& v : variants_) {
        if (v.name == name) return &v;
    }
    return nullptr;
}

const VVMEnumVariant* VVMType::findVariantByName(const std::string& name) const noexcept {
    for (const auto& v : variants_) {
        if (v.name == name) return &v;
    }
    return nullptr;
}

std::size_t VVMType::findVariantIndexByName(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < variants_.size(); ++i) {
        if (variants_[i].name == name) return i;
    }
    return kInvalidIndex;
}

/* ========================================================================= */
/* Clear                                                                     */
/* ========================================================================= */

void VVMType::clearCompositeData() noexcept {
    parameter_type_indices_.clear();
    fields_.clear();
    variants_.clear();
}

void VVMType::clear() {
    name_.clear();
    kind_ = VVMTypeKind::Invalid;
    flags_ = 0;
    element_type_index_ = 0;
    return_type_index_ = 0;
    array_length_ = 0;
    sizeof_ = 0;
    alignment_ = 0;
    clearCompositeData();
}

/* ========================================================================= */
/* Validation                                                                */
/* ========================================================================= */

bool VVMType::isWellFormed() const noexcept {
    if (kind_ == VVMTypeKind::Invalid) return false;

    if (kind_ == VVMTypeKind::Function) {
        return return_type_index_ != 0;
    }

    if (kind_ == VVMTypeKind::Array) {
        return element_type_index_ != 0;
    }

    if (kind_ == VVMTypeKind::Struct) {
        return !fields_.empty();
    }

    if (kind_ == VVMTypeKind::Enum) {
        return !variants_.empty();
    }

    return true;
}

} /* namespace vvm */
} /* namespace veyra */