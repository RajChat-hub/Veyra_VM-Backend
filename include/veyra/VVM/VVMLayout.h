#ifndef VEYRA_VVM_VVMLAYOUT_H
#define VEYRA_VVM_VVMLAYOUT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMType.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMLayoutStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidType,
    InvalidModule,
    LayoutFailed,
    UnsupportedType
};

struct VVMFieldLayout {
    std::string name;
    std::uint32_t field_index;
    std::uint32_t type_index;
    std::uint32_t offset;
    std::uint32_t size;
    std::uint32_t alignment;

    VVMFieldLayout() noexcept
        : name(),
          field_index(0),
          type_index(0),
          offset(0),
          size(0),
          alignment(1) {}
};

struct VVMVariantLayout {
    std::string name;
    std::uint32_t variant_index;
    std::uint32_t tag;
    std::uint32_t payload_size;
    std::uint32_t payload_alignment;

    VVMVariantLayout() noexcept
        : name(),
          variant_index(0),
          tag(0),
          payload_size(0),
          payload_alignment(1) {}
};

struct VVMTypeLayout {
    VVMTypeKind kind;
    std::uint32_t type_index;
    std::uint32_t size;
    std::uint32_t alignment;
    bool sized;
    bool reference_like;

    std::vector<VVMFieldLayout> fields;
    std::vector<VVMVariantLayout> variants;

    VVMTypeLayout() noexcept
        : kind(VVMTypeKind::Invalid),
          type_index(0),
          size(0),
          alignment(1),
          sized(false),
          reference_like(false),
          fields(),
          variants() {}
};

struct VVMLayoutOptions {
    std::uint32_t pointer_size;
    std::uint32_t pointer_alignment;
    std::uint32_t enum_tag_size;
    std::uint32_t enum_tag_alignment;
    bool pack_structs;
    bool preserve_decl_order;

    VVMLayoutOptions() noexcept
        : pointer_size(8),
          pointer_alignment(8),
          enum_tag_size(4),
          enum_tag_alignment(4),
          pack_structs(false),
          preserve_decl_order(true) {}
};

struct VVMLayoutResult {
    VVMLayoutStatus status;
    std::string message;

    VVMLayoutResult() noexcept
        : status(VVMLayoutStatus::Ok),
          message() {}

    bool ok() const noexcept {
        return status == VVMLayoutStatus::Ok;
    }
};

class VVMLayout {
public:
    VVMLayout();
    explicit VVMLayout(VVMLayoutOptions options) noexcept;

    const VVMLayoutOptions& getOptions() const noexcept;
    void setOptions(const VVMLayoutOptions& options) noexcept;

    VVMLayoutResult computeTypeLayout(
        const VVMModule& module,
        std::uint32_t type_index,
        VVMTypeLayout& out_layout) const;

    VVMLayoutResult computeTypeLayout(
        const VVMType& type,
        VVMTypeLayout& out_layout) const;

    static VVMLayoutResult computeModuleTypeLayout(
        const VVMModule& module,
        std::uint32_t type_index,
        VVMTypeLayout& out_layout,
        const VVMLayoutOptions& options = VVMLayoutOptions());

    static VVMLayoutResult computeStandaloneTypeLayout(
        const VVMType& type,
        VVMTypeLayout& out_layout,
        const VVMLayoutOptions& options = VVMLayoutOptions());

    static std::uint32_t alignTo(std::uint32_t value, std::uint32_t alignment) noexcept;

private:
    VVMLayoutOptions options_;

    static VVMLayoutResult makeError(
        VVMLayoutStatus status,
        const std::string& message) noexcept;

    static bool computePrimitiveLayout(
        const VVMType& type,
        const VVMLayoutOptions& options,
        VVMTypeLayout& out_layout);

    static bool computePointerLayout(
        const VVMType& type,
        const VVMLayoutOptions& options,
        VVMTypeLayout& out_layout);

    static bool computeArrayLayout(
        const VVMModule& module,
        const VVMType& type,
        std::uint32_t type_index,
        const VVMLayoutOptions& options,
        VVMTypeLayout& out_layout);

    static bool computeFunctionLayout(
        const VVMType& type,
        const VVMLayoutOptions& options,
        VVMTypeLayout& out_layout);

    static bool computeStructLayout(
        const VVMModule& module,
        const VVMType& type,
        std::uint32_t type_index,
        const VVMLayoutOptions& options,
        VVMTypeLayout& out_layout);

    static bool computeEnumLayout(
        const VVMModule& module,
        const VVMType& type,
        std::uint32_t type_index,
        const VVMLayoutOptions& options,
        VVMTypeLayout& out_layout);

    static bool computeNamedLayout(
        const VVMType& type,
        const VVMLayoutOptions& options,
        VVMTypeLayout& out_layout);

    static bool getReferencedTypeSizeAlign(
        const VVMModule& module,
        std::uint32_t type_index,
        const VVMLayoutOptions& options,
        std::uint32_t& out_size,
        std::uint32_t& out_alignment);

    static bool computeVariantPayloadLayout(
        const VVMModule& module,
        const VVMEnumVariant& variant,
        const VVMLayoutOptions& options,
        std::uint32_t& out_size,
        std::uint32_t& out_alignment);
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMLAYOUT_H */