#ifndef VEYRA_INTEROP_FOREIGNTYPES_H
#define VEYRA_INTEROP_FOREIGNTYPES_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace interop {

/* ========================================================================= */
/* Foreign Type Kinds                                                        */
/* ========================================================================= */

enum class ForeignTypeKind : std::uint8_t {
    Invalid = 0,
    Void,
    Scalar,
    Pointer,
    Array,
    Struct,
    Function,
    Opaque,
    String
};

/* ========================================================================= */
/* Foreign Type Flags                                                        */
/* ========================================================================= */

enum class ForeignTypeFlag : std::uint32_t {
    None            = 0,
    Signed          = 1u << 0u,
    Unsigned        = 1u << 1u,
    FloatingPoint   = 1u << 2u,
    ReferenceLike   = 1u << 3u,
    ConstQualified  = 1u << 4u,
    Volatile        = 1u << 5u
};

inline constexpr ForeignTypeFlag operator|(
    ForeignTypeFlag lhs,
    ForeignTypeFlag rhs) noexcept {
    return static_cast<ForeignTypeFlag>(
        static_cast<std::uint32_t>(lhs) |
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ForeignTypeFlag operator&(
    ForeignTypeFlag lhs,
    ForeignTypeFlag rhs) noexcept {
    return static_cast<ForeignTypeFlag>(
        static_cast<std::uint32_t>(lhs) &
        static_cast<std::uint32_t>(rhs));
}

inline constexpr ForeignTypeFlag& operator|=(
    ForeignTypeFlag& lhs,
    ForeignTypeFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

/* ========================================================================= */
/* Foreign Field                                                             */
/* ========================================================================= */

struct ForeignField {
    std::string name;
    std::uint32_t type_index;
    std::uint32_t offset;

    ForeignField() noexcept
        : name(),
          type_index(0),
          offset(0) {}

    ForeignField(std::string field_name,
                 std::uint32_t field_type_index,
                 std::uint32_t field_offset = 0)
        : name(std::move(field_name)),
          type_index(field_type_index),
          offset(field_offset) {}
};

/* ========================================================================= */
/* Foreign Type                                                              */
/* ========================================================================= */

struct ForeignType {
    ForeignTypeKind kind;
    std::string name;

    std::uint32_t size;
    std::uint32_t alignment;
    std::uint32_t flags;

    std::uint32_t element_type_index;
    std::uint32_t element_count;

    std::vector<ForeignField> fields;

    std::vector<std::uint32_t> param_type_indices;
    std::uint32_t return_type_index;

    ForeignType() noexcept
        : kind(ForeignTypeKind::Invalid),
          name(),
          size(0),
          alignment(1),
          flags(static_cast<std::uint32_t>(ForeignTypeFlag::None)),
          element_type_index(0),
          element_count(0),
          fields(),
          param_type_indices(),
          return_type_index(0) {}

    bool hasFlag(ForeignTypeFlag flag) const noexcept {
        return (flags & static_cast<std::uint32_t>(flag)) != 0;
    }

    void addFlag(ForeignTypeFlag flag) noexcept {
        flags |= static_cast<std::uint32_t>(flag);
    }

    void clearFlag(ForeignTypeFlag flag) noexcept {
        flags &= ~static_cast<std::uint32_t>(flag);
    }
};

/* ========================================================================= */
/* Foreign Type Table                                                        */
/* ========================================================================= */

class ForeignTypeTable {
public:
    static constexpr std::size_t kInvalidIndex =
        static_cast<std::size_t>(-1);

    ForeignTypeTable();

    std::vector<ForeignType>& types() noexcept;
    const std::vector<ForeignType>& types() const noexcept;

    std::size_t add(const ForeignType& type);
    std::size_t add(ForeignType&& type);

    std::size_t findIndex(const std::string& name) const noexcept;
    ForeignType* find(const std::string& name) noexcept;
    const ForeignType* find(const std::string& name) const noexcept;

    ForeignType* get(std::size_t index) noexcept;
    const ForeignType* get(std::size_t index) const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    void clear() noexcept;

    bool isWellFormed() const noexcept;

private:
    std::vector<ForeignType> types_;
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(ForeignTypeKind kind) noexcept;
bool isWellFormed(const ForeignType& type) noexcept;

} /* namespace interop */
} /* namespace veyra */

#endif /* VEYRA_INTEROP_FOREIGNTYPES_H */