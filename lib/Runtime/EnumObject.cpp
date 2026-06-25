#include "veyra/Runtime/EnumObject.h"

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

EnumObject::EnumObject() noexcept
    : Object(ObjectKind::Enum),
      enum_type_id_(0),
      variant_tag_(0),
      payload_() {
    updateTrackedSize();
}

EnumObject::EnumObject(std::uint32_t enum_type_id) noexcept
    : Object(ObjectKind::Enum),
      enum_type_id_(enum_type_id),
      variant_tag_(0),
      payload_() {
    updateTrackedSize();
}

EnumObject::EnumObject(
    std::uint32_t enum_type_id,
    std::uint32_t variant_tag,
    std::size_t payload_size)
    : Object(ObjectKind::Enum),
      enum_type_id_(enum_type_id),
      variant_tag_(variant_tag),
      payload_(payload_size) {
    updateTrackedSize();
}

/* ========================================================================= */
/* Type / Tag                                                                */
/* ========================================================================= */

std::uint32_t EnumObject::getEnumTypeId() const noexcept {
    return enum_type_id_;
}

void EnumObject::setEnumTypeId(std::uint32_t type_id) noexcept {
    enum_type_id_ = type_id;
}

std::uint32_t EnumObject::getVariantTag() const noexcept {
    return variant_tag_;
}

void EnumObject::setVariantTag(std::uint32_t tag) noexcept {
    variant_tag_ = tag;
}

/* ========================================================================= */
/* Payload access                                                            */
/* ========================================================================= */

std::vector<Value>& EnumObject::payload() noexcept {
    return payload_;
}

const std::vector<Value>& EnumObject::payload() const noexcept {
    return payload_;
}

std::size_t EnumObject::payloadSize() const noexcept {
    return payload_.size();
}

bool EnumObject::hasPayload() const noexcept {
    return !payload_.empty();
}

Value* EnumObject::getPayloadValue(std::size_t index) noexcept {
    if (index >= payload_.size()) return nullptr;
    return &payload_[index];
}

const Value* EnumObject::getPayloadValue(std::size_t index) const noexcept {
    if (index >= payload_.size()) return nullptr;
    return &payload_[index];
}

bool EnumObject::setPayloadValue(std::size_t index, const Value& value) noexcept {
    if (index >= payload_.size()) return false;
    payload_[index] = value;
    return true;
}

bool EnumObject::setPayloadValue(std::size_t index, Value&& value) noexcept {
    if (index >= payload_.size()) return false;
    payload_[index] = std::move(value);
    return true;
}

/* ========================================================================= */
/* Mutators                                                                  */
/* ========================================================================= */

void EnumObject::resizePayload(std::size_t new_size) {
    payload_.resize(new_size);
    updateTrackedSize();
}

void EnumObject::clearPayload() noexcept {
    payload_.clear();
    updateTrackedSize();
}

/* ========================================================================= */
/* GC traversal                                                              */
/* ========================================================================= */

void EnumObject::clearReferences() noexcept {
    for (auto& v : payload_) {
        if (v.isReferenceLike()) {
            v.setObject(nullptr);
        }
    }
}

/* ========================================================================= */
/* Debug                                                                     */
/* ========================================================================= */

std::string EnumObject::describe() const {
    return "EnumObject(tag=" +
           std::to_string(variant_tag_) +
           ", payload=" +
           std::to_string(payload_.size()) +
           ")";
}

/* ========================================================================= */
/* Validation                                                                */
/* ========================================================================= */

bool EnumObject::isWellFormed() const noexcept {
    return getKind() == ObjectKind::Enum;
}

/* ========================================================================= */
/* Internal                                                                  */
/* ========================================================================= */

void EnumObject::updateTrackedSize() noexcept {
    setSizeInBytes(sizeof(EnumObject) + payload_.size() * sizeof(Value));
}

} /* namespace runtime */
} /* namespace veyra */