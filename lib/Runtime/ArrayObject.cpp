#include "veyra/Runtime/ArrayObject.h"

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

ArrayObject::ArrayObject() noexcept
    : Object(ObjectKind::Array),
      element_type_id_(0),
      elements_() {
    updateTrackedSize();
}

ArrayObject::ArrayObject(std::uint32_t element_type_id) noexcept
    : Object(ObjectKind::Array),
      element_type_id_(element_type_id),
      elements_() {
    updateTrackedSize();
}

ArrayObject::ArrayObject(std::uint32_t element_type_id, std::size_t initial_size)
    : Object(ObjectKind::Array),
      element_type_id_(element_type_id),
      elements_(initial_size) {
    updateTrackedSize();
}

/* ========================================================================= */
/* Element type                                                              */
/* ========================================================================= */

std::uint32_t ArrayObject::getElementTypeId() const noexcept {
    return element_type_id_;
}

void ArrayObject::setElementTypeId(std::uint32_t type_id) noexcept {
    element_type_id_ = type_id;
}

/* ========================================================================= */
/* Elements access                                                           */
/* ========================================================================= */

std::vector<Value>& ArrayObject::elements() noexcept {
    return elements_;
}

const std::vector<Value>& ArrayObject::elements() const noexcept {
    return elements_;
}

std::size_t ArrayObject::size() const noexcept {
    return elements_.size();
}

bool ArrayObject::empty() const noexcept {
    return elements_.empty();
}

Value* ArrayObject::data() noexcept {
    return elements_.empty() ? nullptr : elements_.data();
}

const Value* ArrayObject::data() const noexcept {
    return elements_.empty() ? nullptr : elements_.data();
}

/* ========================================================================= */
/* Element access                                                            */
/* ========================================================================= */

Value* ArrayObject::get(std::size_t index) noexcept {
    if (index >= elements_.size()) return nullptr;
    return &elements_[index];
}

const Value* ArrayObject::get(std::size_t index) const noexcept {
    if (index >= elements_.size()) return nullptr;
    return &elements_[index];
}

bool ArrayObject::set(std::size_t index, const Value& value) noexcept {
    if (index >= elements_.size()) return false;
    elements_[index] = value;
    return true;
}

bool ArrayObject::set(std::size_t index, Value&& value) noexcept {
    if (index >= elements_.size()) return false;
    elements_[index] = std::move(value);
    return true;
}

/* ========================================================================= */
/* Mutators                                                                  */
/* ========================================================================= */

void ArrayObject::pushBack(const Value& value) {
    elements_.push_back(value);
    updateTrackedSize();
}

void ArrayObject::pushBack(Value&& value) {
    elements_.push_back(std::move(value));
    updateTrackedSize();
}

bool ArrayObject::popBack() noexcept {
    if (elements_.empty()) return false;
    elements_.pop_back();
    updateTrackedSize();
    return true;
}

void ArrayObject::resize(std::size_t new_size) {
    elements_.resize(new_size);
    updateTrackedSize();
}

void ArrayObject::reserve(std::size_t capacity) {
    elements_.reserve(capacity);
    updateTrackedSize();
}

std::size_t ArrayObject::capacity() const noexcept {
    return elements_.capacity();
}

void ArrayObject::clear() noexcept {
    elements_.clear();
    updateTrackedSize();
}

/* ========================================================================= */
/* GC traversal                                                              */
/* ========================================================================= */

void ArrayObject::clearReferences() noexcept {
    // If Value contains references → clear them
    for (auto& v : elements_) {
        if (v.isReferenceLike()) {
            v.setObject(nullptr);
        }
    }
}

/* ========================================================================= */
/* Debug                                                                     */
/* ========================================================================= */

std::string ArrayObject::describe() const {
    return "ArrayObject(size=" + std::to_string(elements_.size()) + ")";
}

/* ========================================================================= */
/* Validation                                                                */
/* ========================================================================= */

bool ArrayObject::isWellFormed() const noexcept {
    return getKind() == ObjectKind::Array;
}

/* ========================================================================= */
/* Internal                                                                  */
/* ========================================================================= */

void ArrayObject::updateTrackedSize() noexcept {
    setSizeInBytes(sizeof(ArrayObject) + elements_.size() * sizeof(Value));
}

} /* namespace runtime */
} /* namespace veyra */