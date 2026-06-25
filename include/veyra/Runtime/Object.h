#ifndef VEYRA_RUNTIME_OBJECT_H
#define VEYRA_RUNTIME_OBJECT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace runtime {

class RuntimeContext;

enum class ObjectKind : std::uint8_t {
    Invalid = 0,
    String,
    Array,
    Enum,
    Function,
    Type
};

enum class ObjectFlag : std::uint32_t {
    None            = 0,
    Managed         = 1u << 0u,
    Marked          = 1u << 1u,
    Immutable       = 1u << 2u,
    HasFinalizer    = 1u << 3u,
    RuntimeOwned    = 1u << 4u
};

inline constexpr ObjectFlag operator|(
    ObjectFlag lhs,
    ObjectFlag rhs) noexcept {
    return static_cast<ObjectFlag>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ObjectFlag operator&(
    ObjectFlag lhs,
    ObjectFlag rhs) noexcept {
    return static_cast<ObjectFlag>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ObjectFlag& operator|=(
    ObjectFlag& lhs,
    ObjectFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

class Object {
public:
    Object() noexcept;
    explicit Object(ObjectKind kind) noexcept;
    virtual ~Object();

    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;

    Object(Object&&) = delete;
    Object& operator=(Object&&) = delete;

    ObjectKind getKind() const noexcept;
    void setKind(ObjectKind kind) noexcept;

    std::uint32_t getFlagsRaw() const noexcept;
    bool hasFlag(ObjectFlag flag) const noexcept;
    void addFlag(ObjectFlag flag) noexcept;
    void clearFlag(ObjectFlag flag) noexcept;
    void setFlags(std::uint32_t flags) noexcept;

    std::uint32_t getTypeId() const noexcept;
    void setTypeId(std::uint32_t type_id) noexcept;

    std::size_t getSizeInBytes() const noexcept;
    void setSizeInBytes(std::size_t size_bytes) noexcept;

    Object* getGCNext() const noexcept;
    void setGCNext(Object* next) noexcept;

    RuntimeContext* getOwnerContext() const noexcept;
    void setOwnerContext(RuntimeContext* context) noexcept;

    bool isManaged() const noexcept;
    bool isMarked() const noexcept;
    bool isImmutable() const noexcept;

    void mark() noexcept;
    void unmark() noexcept;

    virtual void clearReferences() noexcept;
    virtual std::string describe() const;

    bool isWellFormed() const noexcept;

private:
    ObjectKind kind_;
    std::uint32_t flags_;
    std::uint32_t type_id_;
    std::size_t size_in_bytes_;
    Object* gc_next_;
    RuntimeContext* owner_context_;
};

const char* toString(ObjectKind kind) noexcept;

} /* namespace runtime */
} /* namespace veyra */

#endif /* VEYRA_RUNTIME_OBJECT_H */