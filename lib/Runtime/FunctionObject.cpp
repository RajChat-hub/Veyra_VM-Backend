#include "veyra/Runtime/FunctionObject.h"

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

FunctionObject::FunctionObject() noexcept
    : Object(ObjectKind::Function),
      name_(),
      function_index_(0),
      module_id_(0),
      arity_(0),
      native_(false),
      native_entry_(0),
      captured_values_() {
    updateTrackedSize();
}

FunctionObject::FunctionObject(const std::string& name)
    : Object(ObjectKind::Function),
      name_(name),
      function_index_(0),
      module_id_(0),
      arity_(0),
      native_(false),
      native_entry_(0),
      captured_values_() {
    updateTrackedSize();
}

FunctionObject::FunctionObject(std::string&& name)
    : Object(ObjectKind::Function),
      name_(std::move(name)),
      function_index_(0),
      module_id_(0),
      arity_(0),
      native_(false),
      native_entry_(0),
      captured_values_() {
    updateTrackedSize();
}

/* ========================================================================= */
/* Name                                                                      */
/* ========================================================================= */

const std::string& FunctionObject::getName() const noexcept {
    return name_;
}

void FunctionObject::setName(const std::string& name) {
    name_ = name;
    updateTrackedSize();
}

void FunctionObject::setName(std::string&& name) {
    name_ = std::move(name);
    updateTrackedSize();
}

/* ========================================================================= */
/* Identifiers                                                               */
/* ========================================================================= */

std::uint32_t FunctionObject::getFunctionIndex() const noexcept {
    return function_index_;
}

void FunctionObject::setFunctionIndex(std::uint32_t function_index) noexcept {
    function_index_ = function_index;
}

std::uint32_t FunctionObject::getModuleId() const noexcept {
    return module_id_;
}

void FunctionObject::setModuleId(std::uint32_t module_id) noexcept {
    module_id_ = module_id;
}

std::uint32_t FunctionObject::getTypeId() const noexcept {
    return Object::getTypeId();
}

void FunctionObject::setTypeId(std::uint32_t type_id) noexcept {
    Object::setTypeId(type_id);
}

/* ========================================================================= */
/* Signature                                                                 */
/* ========================================================================= */

std::uint16_t FunctionObject::getArity() const noexcept {
    return arity_;
}

void FunctionObject::setArity(std::uint16_t arity) noexcept {
    arity_ = arity;
}

/* ========================================================================= */
/* Native binding                                                            */
/* ========================================================================= */

bool FunctionObject::isNative() const noexcept {
    return native_;
}

void FunctionObject::setNative(bool native) noexcept {
    native_ = native;
}

std::uint64_t FunctionObject::getNativeEntry() const noexcept {
    return native_entry_;
}

void FunctionObject::setNativeEntry(std::uint64_t entry) noexcept {
    native_entry_ = entry;
}

/* ========================================================================= */
/* Captures (closures)                                                       */
/* ========================================================================= */

std::vector<Value>& FunctionObject::capturedValues() noexcept {
    return captured_values_;
}

const std::vector<Value>& FunctionObject::capturedValues() const noexcept {
    return captured_values_;
}

std::size_t FunctionObject::getCaptureCount() const noexcept {
    return captured_values_.size();
}

bool FunctionObject::hasCaptures() const noexcept {
    return !captured_values_.empty();
}

Value* FunctionObject::getCapture(std::size_t index) noexcept {
    if (index >= captured_values_.size()) return nullptr;
    return &captured_values_[index];
}

const Value* FunctionObject::getCapture(std::size_t index) const noexcept {
    if (index >= captured_values_.size()) return nullptr;
    return &captured_values_[index];
}

void FunctionObject::addCapture(const Value& value) {
    captured_values_.push_back(value);
    updateTrackedSize();
}

void FunctionObject::addCapture(Value&& value) {
    captured_values_.push_back(std::move(value));
    updateTrackedSize();
}

bool FunctionObject::setCapture(std::size_t index, const Value& value) noexcept {
    if (index >= captured_values_.size()) return false;
    captured_values_[index] = value;
    return true;
}

bool FunctionObject::setCapture(std::size_t index, Value&& value) noexcept {
    if (index >= captured_values_.size()) return false;
    captured_values_[index] = std::move(value);
    return true;
}

void FunctionObject::clearCaptures() noexcept {
    captured_values_.clear();
    updateTrackedSize();
}

/* ========================================================================= */
/* GC traversal                                                              */
/* ========================================================================= */

void FunctionObject::clearReferences() noexcept {
    for (auto& v : captured_values_) {
        if (v.isReferenceLike()) {
            v.setObject(nullptr);
        }
    }
}

/* ========================================================================= */
/* Debug                                                                     */
/* ========================================================================= */

std::string FunctionObject::describe() const {
    return "FunctionObject(name=" + name_ +
           ", arity=" + std::to_string(arity_) +
           ", captures=" + std::to_string(captured_values_.size()) +
           (native_ ? ", native" : ", bytecode") +
           ")";
}

/* ========================================================================= */
/* Validation                                                                */
/* ========================================================================= */

bool FunctionObject::isWellFormed() const noexcept {
    return getKind() == ObjectKind::Function;
}

/* ========================================================================= */
/* Internal                                                                  */
/* ========================================================================= */

void FunctionObject::updateTrackedSize() noexcept {
    setSizeInBytes(
        sizeof(FunctionObject) +
        name_.size() +
        captured_values_.size() * sizeof(Value)
    );
}

} /* namespace runtime */
} /* namespace veyra */