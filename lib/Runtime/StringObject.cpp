#include "veyra/Runtime/StringObject.h"

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

StringObject::StringObject() noexcept
    : Object(ObjectKind::String),
      value_() {
    setSizeInBytes(sizeof(StringObject));
}

StringObject::StringObject(const std::string& value)
    : Object(ObjectKind::String),
      value_(value) {
    setSizeInBytes(sizeof(StringObject) + value_.size());
}

StringObject::StringObject(std::string&& value)
    : Object(ObjectKind::String),
      value_(std::move(value)) {
    setSizeInBytes(sizeof(StringObject) + value_.size());
}

/* ========================================================================= */
/* Value access                                                              */
/* ========================================================================= */

const std::string& StringObject::getValue() const noexcept {
    return value_;
}

void StringObject::setValue(const std::string& value) {
    value_ = value;
    setSizeInBytes(sizeof(StringObject) + value_.size());
}

void StringObject::setValue(std::string&& value) {
    value_ = std::move(value);
    setSizeInBytes(sizeof(StringObject) + value_.size());
}

/* ========================================================================= */
/* Raw access                                                                */
/* ========================================================================= */

const char* StringObject::data() const noexcept {
    return value_.c_str();
}

std::size_t StringObject::length() const noexcept {
    return value_.size();
}

bool StringObject::empty() const noexcept {
    return value_.empty();
}

/* ========================================================================= */
/* Mutators                                                                  */
/* ========================================================================= */

void StringObject::clear() noexcept {
    value_.clear();
    setSizeInBytes(sizeof(StringObject));
}

/* ========================================================================= */
/* GC / Reference handling                                                   */
/* ========================================================================= */

void StringObject::clearReferences() noexcept {
    // No GC references inside std::string
}

/* ========================================================================= */
/* Debug / Description                                                       */
/* ========================================================================= */

std::string StringObject::describe() const {
    return "StringObject(\"" + value_ + "\")";
}

/* ========================================================================= */
/* Validation                                                                */
/* ========================================================================= */

bool StringObject::isWellFormed() const noexcept {
    return getKind() == ObjectKind::String;
}

} /* namespace runtime */
} /* namespace veyra */