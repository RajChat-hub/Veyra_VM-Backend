#include "veyra/Runtime/Object.h"

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors / Destructor                                                 */
/* ========================================================================= */

Object::Object() noexcept
    : kind_(ObjectKind::Invalid),
      flags_(static_cast<std::uint32_t>(ObjectFlag::None)),
      type_id_(0),
      size_in_bytes_(0),
      gc_next_(nullptr),
      owner_context_(nullptr) {}

Object::Object(ObjectKind kind) noexcept
    : kind_(kind),
      flags_(static_cast<std::uint32_t>(ObjectFlag::None)),
      type_id_(0),
      size_in_bytes_(0),
      gc_next_(nullptr),
      owner_context_(nullptr) {}

Object::~Object() = default;

/* ========================================================================= */
/* Kind                                                                      */
/* ========================================================================= */

ObjectKind Object::getKind() const noexcept {
    return kind_;
}

void Object::setKind(ObjectKind kind) noexcept {
    kind_ = kind;
}

/* ========================================================================= */
/* Flags                                                                     */
/* ========================================================================= */

std::uint32_t Object::getFlagsRaw() const noexcept {
    return flags_;
}

bool Object::hasFlag(ObjectFlag flag) const noexcept {
    return (flags_ & static_cast<std::uint32_t>(flag)) != 0;
}

void Object::addFlag(ObjectFlag flag) noexcept {
    flags_ |= static_cast<std::uint32_t>(flag);
}

void Object::clearFlag(ObjectFlag flag) noexcept {
    flags_ &= ~static_cast<std::uint32_t>(flag);
}

void Object::setFlags(std::uint32_t flags) noexcept {
    flags_ = flags;
}

/* ========================================================================= */
/* Type info                                                                 */
/* ========================================================================= */

std::uint32_t Object::getTypeId() const noexcept {
    return type_id_;
}

void Object::setTypeId(std::uint32_t type_id) noexcept {
    type_id_ = type_id;
}

/* ========================================================================= */
/* Size                                                                      */
/* ========================================================================= */

std::size_t Object::getSizeInBytes() const noexcept {
    return size_in_bytes_;
}

void Object::setSizeInBytes(std::size_t size_bytes) noexcept {
    size_in_bytes_ = size_bytes;
}

/* ========================================================================= */
/* GC linkage                                                                */
/* ========================================================================= */

Object* Object::getGCNext() const noexcept {
    return gc_next_;
}

void Object::setGCNext(Object* next) noexcept {
    gc_next_ = next;
}

/* ========================================================================= */
/* Context                                                                   */
/* ========================================================================= */

RuntimeContext* Object::getOwnerContext() const noexcept {
    return owner_context_;
}

void Object::setOwnerContext(RuntimeContext* context) noexcept {
    owner_context_ = context;
}

/* ========================================================================= */
/* State helpers                                                             */
/* ========================================================================= */

bool Object::isManaged() const noexcept {
    return hasFlag(ObjectFlag::Managed);
}

bool Object::isMarked() const noexcept {
    return hasFlag(ObjectFlag::Marked);
}

bool Object::isImmutable() const noexcept {
    return hasFlag(ObjectFlag::Immutable);
}

void Object::mark() noexcept {
    addFlag(ObjectFlag::Marked);
}

void Object::unmark() noexcept {
    clearFlag(ObjectFlag::Marked);
}

/* ========================================================================= */
/* Virtual hooks                                                             */
/* ========================================================================= */

void Object::clearReferences() noexcept {
    // Base object: nothing to clear
    // Derived classes override (Array, Struct, etc.)
}

std::string Object::describe() const {
    return "Object(kind=" + std::string(toString(kind_)) + ")";
}

/* ========================================================================= */
/* Validation                                                                */
/* ========================================================================= */

bool Object::isWellFormed() const noexcept {
    return kind_ != ObjectKind::Invalid;
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(ObjectKind kind) noexcept {
    switch (kind) {
        case ObjectKind::Invalid:   return "Invalid";
        case ObjectKind::String:    return "String";
        case ObjectKind::Array:     return "Array";
        case ObjectKind::Enum:      return "Enum";
        case ObjectKind::Function:  return "Function";
        case ObjectKind::Type:      return "Type";
        default:                    return "Unknown";
    }
}

} /* namespace runtime */
} /* namespace veyra */