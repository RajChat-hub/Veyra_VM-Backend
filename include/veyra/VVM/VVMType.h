#ifndef VEYRA_VVM_VVMTYPE_H
#define VEYRA_VVM_VVMTYPE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMTypeKind : std::uint8_t {
    Invalid = 0,
    Void,
    Bool,
    I8,
    I16,
    I32,
    I64,
    U8,
    U16,
    U32,
    U64,
    F32,
    F64,
    Str,
    Pointer,
    Array,
    Function,
    Struct,
    Enum,
    Named
};

enum class VVMTypeFlag : std::uint32_t {
    None            = 0,
    Primitive       = 1u << 0u,
    Aggregate       = 1u << 1u,
    ReferenceLike   = 1u << 2u,
    Callable        = 1u << 3u,
    Sized           = 1u << 4u,
    Exported        = 1u << 5u,
    Verified        = 1u << 6u
};

inline constexpr VVMTypeFlag operator|(VVMTypeFlag lhs, VVMTypeFlag rhs) noexcept {
    return static_cast<VVMTypeFlag>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMTypeFlag operator&(VVMTypeFlag lhs, VVMTypeFlag rhs) noexcept {
    return static_cast<VVMTypeFlag>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

inline constexpr VVMTypeFlag& operator|=(VVMTypeFlag& lhs, VVMTypeFlag rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

struct VVMStructField {
    std::string name;
    std::uint32_t type_index;
    std::uint32_t field_index;

    VVMStructField()
        : name(), type_index(0), field_index(0) {}

    VVMStructField(std::string field_name, std::uint32_t field_type_index, std::uint32_t index)
        : name(std::move(field_name)), type_index(field_type_index), field_index(index) {}
};

struct VVMEnumVariant {
    std::string name;
    std::vector<std::uint32_t> payload_type_indices;
    std::uint32_t tag;

    VVMEnumVariant()
        : name(), payload_type_indices(), tag(0) {}

    VVMEnumVariant(std::string variant_name, std::uint32_t variant_tag)
        : name(std::move(variant_name)), payload_type_indices(), tag(variant_tag) {}
};

class VVMType {
public:
    static constexpr std::size_t kInvalidIndex = static_cast<std::size_t>(-1);

    VVMType();
    explicit VVMType(VVMTypeKind kind);
    VVMType(VVMTypeKind kind, std::string name);

    const std::string& getName() const noexcept;
    void setName(const std::string& name);
    void setName(std::string&& name);

    VVMTypeKind getKind() const noexcept;
    void setKind(VVMTypeKind kind) noexcept;

    std::uint32_t getFlagsRaw() const noexcept;
    bool hasFlag(VVMTypeFlag flag) const noexcept;
    void addFlag(VVMTypeFlag flag) noexcept;
    void clearFlag(VVMTypeFlag flag) noexcept;
    void setFlags(std::uint32_t flags) noexcept;

    bool isPrimitive() const noexcept;
    bool isAggregate() const noexcept;
    bool isReferenceLike() const noexcept;
    bool isCallable() const noexcept;
    bool isSized() const noexcept;

    std::uint32_t getElementTypeIndex() const noexcept;
    void setElementTypeIndex(std::uint32_t type_index) noexcept;

    std::uint32_t getReturnTypeIndex() const noexcept;
    void setReturnTypeIndex(std::uint32_t type_index) noexcept;

    std::uint32_t getArrayLength() const noexcept;
    void setArrayLength(std::uint32_t length) noexcept;

    std::uint32_t getSizeOf() const noexcept;
    void setSizeOf(std::uint32_t size) noexcept;

    std::uint32_t getAlignment() const noexcept;
    void setAlignment(std::uint32_t alignment) noexcept;

    std::vector<std::uint32_t>& parameterTypeIndices() noexcept;
    const std::vector<std::uint32_t>& parameterTypeIndices() const noexcept;

    std::vector<VVMStructField>& fields() noexcept;
    const std::vector<VVMStructField>& fields() const noexcept;

    std::vector<VVMEnumVariant>& variants() noexcept;
    const std::vector<VVMEnumVariant>& variants() const noexcept;

    std::size_t addParameterTypeIndex(std::uint32_t type_index);
    std::size_t addField(const VVMStructField& field);
    std::size_t addField(VVMStructField&& field);
    std::size_t addVariant(const VVMEnumVariant& variant);
    std::size_t addVariant(VVMEnumVariant&& variant);

    std::size_t getParameterCount() const noexcept;
    std::size_t getFieldCount() const noexcept;
    std::size_t getVariantCount() const noexcept;

    VVMStructField* findFieldByName(const std::string& name) noexcept;
    const VVMStructField* findFieldByName(const std::string& name) const noexcept;

    VVMEnumVariant* findVariantByName(const std::string& name) noexcept;
    const VVMEnumVariant* findVariantByName(const std::string& name) const noexcept;

    std::size_t findFieldIndexByName(const std::string& name) const noexcept;
    std::size_t findVariantIndexByName(const std::string& name) const noexcept;

    void clearCompositeData() noexcept;
    void clear();

    bool isWellFormed() const noexcept;

private:
    std::string name_;
    VVMTypeKind kind_;
    std::uint32_t flags_;
    std::uint32_t element_type_index_;
    std::uint32_t return_type_index_;
    std::uint32_t array_length_;
    std::uint32_t sizeof_;
    std::uint32_t alignment_;
    std::vector<std::uint32_t> parameter_type_indices_;
    std::vector<VVMStructField> fields_;
    std::vector<VVMEnumVariant> variants_;
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMTYPE_H */