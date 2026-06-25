#include "veyra/VVM/VVMLayout.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace vvm {

VVMLayout::VVMLayout()
    : options_() {}

VVMLayout::VVMLayout(VVMLayoutOptions options) noexcept
    : options_(options) {}

const VVMLayoutOptions& VVMLayout::getOptions() const noexcept {
    return options_;
}

void VVMLayout::setOptions(const VVMLayoutOptions& options) noexcept {
    options_ = options;
}

VVMLayoutResult VVMLayout::computeTypeLayout(
    const VVMModule& module,
    std::uint32_t type_index,
    VVMTypeLayout& out_layout) const {
    return computeModuleTypeLayout(module, type_index, out_layout, options_);
}

VVMLayoutResult VVMLayout::computeTypeLayout(
    const VVMType& type,
    VVMTypeLayout& out_layout) const {
    return computeStandaloneTypeLayout(type, out_layout, options_);
}

VVMLayoutResult VVMLayout::computeModuleTypeLayout(
    const VVMModule& module,
    std::uint32_t type_index,
    VVMTypeLayout& out_layout,
    const VVMLayoutOptions& options) {
    out_layout = VVMTypeLayout{};

    if (type_index >= module.types().size()) {
        return makeError(VVMLayoutStatus::InvalidArgument, "Type index is out of range");
    }

    const VVMType& type = module.types()[type_index];
    out_layout.type_index = type_index;
    out_layout.kind = type.getKind();
    out_layout.reference_like = type.isReferenceLike();

    bool ok = false;

    switch (type.getKind()) {
        case VVMTypeKind::Void:
        case VVMTypeKind::Bool:
        case VVMTypeKind::I8:
        case VVMTypeKind::I16:
        case VVMTypeKind::I32:
        case VVMTypeKind::I64:
        case VVMTypeKind::U8:
        case VVMTypeKind::U16:
        case VVMTypeKind::U32:
        case VVMTypeKind::U64:
        case VVMTypeKind::F32:
        case VVMTypeKind::F64:
        case VVMTypeKind::Str:
            ok = computePrimitiveLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Pointer:
            ok = computePointerLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Array:
            ok = computeArrayLayout(module, type, type_index, options, out_layout);
            break;

        case VVMTypeKind::Function:
            ok = computeFunctionLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Struct:
            ok = computeStructLayout(module, type, type_index, options, out_layout);
            break;

        case VVMTypeKind::Enum:
            ok = computeEnumLayout(module, type, type_index, options, out_layout);
            break;

        case VVMTypeKind::Named:
            ok = computeNamedLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Invalid:
        default:
            return makeError(VVMLayoutStatus::UnsupportedType, "Unsupported or invalid type kind");
    }

    if (!ok) {
        return makeError(VVMLayoutStatus::LayoutFailed, "Failed to compute type layout");
    }

    return VVMLayoutResult{};
}

VVMLayoutResult VVMLayout::computeStandaloneTypeLayout(
    const VVMType& type,
    VVMTypeLayout& out_layout,
    const VVMLayoutOptions& options) {
    out_layout = VVMTypeLayout{};
    out_layout.type_index = 0;
    out_layout.kind = type.getKind();
    out_layout.reference_like = type.isReferenceLike();

    bool ok = false;

    switch (type.getKind()) {
        case VVMTypeKind::Void:
        case VVMTypeKind::Bool:
        case VVMTypeKind::I8:
        case VVMTypeKind::I16:
        case VVMTypeKind::I32:
        case VVMTypeKind::I64:
        case VVMTypeKind::U8:
        case VVMTypeKind::U16:
        case VVMTypeKind::U32:
        case VVMTypeKind::U64:
        case VVMTypeKind::F32:
        case VVMTypeKind::F64:
        case VVMTypeKind::Str:
            ok = computePrimitiveLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Pointer:
            ok = computePointerLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Function:
            ok = computeFunctionLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Named:
            ok = computeNamedLayout(type, options, out_layout);
            break;

        case VVMTypeKind::Array:
        case VVMTypeKind::Struct:
        case VVMTypeKind::Enum:
            return makeError(
                VVMLayoutStatus::InvalidArgument,
                "Standalone layout for composite types requires module context");

        case VVMTypeKind::Invalid:
        default:
            return makeError(VVMLayoutStatus::UnsupportedType, "Unsupported or invalid type kind");
    }

    if (!ok) {
        return makeError(VVMLayoutStatus::LayoutFailed, "Failed to compute standalone type layout");
    }

    return VVMLayoutResult{};
}

std::uint32_t VVMLayout::alignTo(std::uint32_t value, std::uint32_t alignment) noexcept {
    if (alignment == 0 || alignment == 1) {
        return value;
    }

    const std::uint32_t rem = value % alignment;
    return rem == 0 ? value : (value + (alignment - rem));
}

VVMLayoutResult VVMLayout::makeError(
    VVMLayoutStatus status,
    const std::string& message) noexcept {
    VVMLayoutResult result;
    result.status = status;
    result.message = message;
    return result;
}

bool VVMLayout::computePrimitiveLayout(
    const VVMType& type,
    const VVMLayoutOptions& options,
    VVMTypeLayout& out_layout) {
    out_layout.kind = type.getKind();
    out_layout.reference_like = type.isReferenceLike();

    switch (type.getKind()) {
        case VVMTypeKind::Void:
            out_layout.size = 0;
            out_layout.alignment = 1;
            out_layout.sized = true;
            return true;

        case VVMTypeKind::Bool:
        case VVMTypeKind::I8:
        case VVMTypeKind::U8:
            out_layout.size = 1;
            out_layout.alignment = 1;
            out_layout.sized = true;
            return true;

        case VVMTypeKind::I16:
        case VVMTypeKind::U16:
            out_layout.size = 2;
            out_layout.alignment = 2;
            out_layout.sized = true;
            return true;

        case VVMTypeKind::I32:
        case VVMTypeKind::U32:
        case VVMTypeKind::F32:
            out_layout.size = 4;
            out_layout.alignment = 4;
            out_layout.sized = true;
            return true;

        case VVMTypeKind::I64:
        case VVMTypeKind::U64:
        case VVMTypeKind::F64:
            out_layout.size = 8;
            out_layout.alignment = 8;
            out_layout.sized = true;
            return true;

        case VVMTypeKind::Str:
            out_layout.size = options.pointer_size;
            out_layout.alignment = options.pointer_alignment;
            out_layout.sized = true;
            out_layout.reference_like = true;
            return true;

        default:
            return false;
    }
}

bool VVMLayout::computePointerLayout(
    const VVMType&,
    const VVMLayoutOptions& options,
    VVMTypeLayout& out_layout) {
    out_layout.size = options.pointer_size;
    out_layout.alignment = options.pointer_alignment;
    out_layout.sized = true;
    out_layout.reference_like = true;
    return true;
}

bool VVMLayout::computeArrayLayout(
    const VVMModule& module,
    const VVMType& type,
    std::uint32_t,
    const VVMLayoutOptions& options,
    VVMTypeLayout& out_layout) {
    std::uint32_t element_size = 0;
    std::uint32_t element_alignment = 1;

    if (!getReferencedTypeSizeAlign(
            module,
            type.getElementTypeIndex(),
            options,
            element_size,
            element_alignment)) {
        return false;
    }

    out_layout.alignment = element_alignment;
    out_layout.size = element_size * type.getArrayLength();
    out_layout.sized = true;
    out_layout.size = alignTo(out_layout.size, out_layout.alignment);
    return true;
}

bool VVMLayout::computeFunctionLayout(
    const VVMType&,
    const VVMLayoutOptions& options,
    VVMTypeLayout& out_layout) {
    out_layout.size = options.pointer_size;
    out_layout.alignment = options.pointer_alignment;
    out_layout.sized = true;
    out_layout.reference_like = true;
    return true;
}

bool VVMLayout::computeStructLayout(
    const VVMModule& module,
    const VVMType& type,
    std::uint32_t,
    const VVMLayoutOptions& options,
    VVMTypeLayout& out_layout) {
    out_layout.fields.clear();
    out_layout.variants.clear();

    std::uint32_t offset = 0;
    std::uint32_t max_alignment = 1;

    const std::vector<VVMStructField>& fields = type.fields();
    for (std::size_t i = 0; i < fields.size(); ++i) {
        std::uint32_t field_size = 0;
        std::uint32_t field_alignment = 1;

        if (!getReferencedTypeSizeAlign(
                module,
                fields[i].type_index,
                options,
                field_size,
                field_alignment)) {
            return false;
        }

        if (!options.pack_structs) {
            offset = alignTo(offset, field_alignment);
        }

        VVMFieldLayout layout;
        layout.name = fields[i].name;
        layout.field_index = fields[i].field_index;
        layout.type_index = fields[i].type_index;
        layout.offset = offset;
        layout.size = field_size;
        layout.alignment = field_alignment;
        out_layout.fields.push_back(layout);

        offset += field_size;
        if (field_alignment > max_alignment) {
            max_alignment = field_alignment;
        }
    }

    out_layout.alignment = max_alignment;
    out_layout.size = options.pack_structs ? offset : alignTo(offset, max_alignment);
    out_layout.sized = true;
    return true;
}

bool VVMLayout::computeEnumLayout(
    const VVMModule& module,
    const VVMType& type,
    std::uint32_t,
    const VVMLayoutOptions& options,
    VVMTypeLayout& out_layout) {
    out_layout.fields.clear();
    out_layout.variants.clear();

    std::uint32_t max_payload_size = 0;
    std::uint32_t max_payload_alignment = 1;

    const std::vector<VVMEnumVariant>& variants = type.variants();
    for (std::size_t i = 0; i < variants.size(); ++i) {
        std::uint32_t payload_size = 0;
        std::uint32_t payload_alignment = 1;

        if (!computeVariantPayloadLayout(
                module,
                variants[i],
                options,
                payload_size,
                payload_alignment)) {
            return false;
        }

        VVMVariantLayout variant_layout;
        variant_layout.name = variants[i].name;
        variant_layout.variant_index = static_cast<std::uint32_t>(i);
        variant_layout.tag = variants[i].tag;
        variant_layout.payload_size = payload_size;
        variant_layout.payload_alignment = payload_alignment;
        out_layout.variants.push_back(variant_layout);

        if (payload_size > max_payload_size) {
            max_payload_size = payload_size;
        }
        if (payload_alignment > max_payload_alignment) {
            max_payload_alignment = payload_alignment;
        }
    }

    const std::uint32_t aggregate_alignment =
        options.enum_tag_alignment > max_payload_alignment
            ? options.enum_tag_alignment
            : max_payload_alignment;

    const std::uint32_t payload_offset = alignTo(options.enum_tag_size, max_payload_alignment);

    out_layout.alignment = aggregate_alignment;
    out_layout.size = alignTo(payload_offset + max_payload_size, aggregate_alignment);
    out_layout.sized = true;
    return true;
}

bool VVMLayout::computeNamedLayout(
    const VVMType& type,
    const VVMLayoutOptions& options,
    VVMTypeLayout& out_layout) {
    if (type.getSizeOf() != 0) {
        out_layout.size = type.getSizeOf();
        out_layout.alignment = type.getAlignment() == 0 ? 1 : type.getAlignment();
        out_layout.sized = true;
        out_layout.reference_like = type.isReferenceLike();
        return true;
    }

    out_layout.size = options.pointer_size;
    out_layout.alignment = options.pointer_alignment;
    out_layout.sized = true;
    out_layout.reference_like = type.isReferenceLike();
    return true;
}

bool VVMLayout::getReferencedTypeSizeAlign(
    const VVMModule& module,
    std::uint32_t type_index,
    const VVMLayoutOptions& options,
    std::uint32_t& out_size,
    std::uint32_t& out_alignment) {
    if (type_index >= module.types().size()) {
        return false;
    }

    VVMTypeLayout nested;
    VVMLayoutResult result = computeModuleTypeLayout(module, type_index, nested, options);
    if (!result.ok() || !nested.sized) {
        return false;
    }

    out_size = nested.size;
    out_alignment = nested.alignment == 0 ? 1 : nested.alignment;
    return true;
}

bool VVMLayout::computeVariantPayloadLayout(
    const VVMModule& module,
    const VVMEnumVariant& variant,
    const VVMLayoutOptions& options,
    std::uint32_t& out_size,
    std::uint32_t& out_alignment) {
    out_size = 0;
    out_alignment = 1;

    std::uint32_t offset = 0;
    std::uint32_t max_alignment = 1;

    for (std::size_t i = 0; i < variant.payload_type_indices.size(); ++i) {
        std::uint32_t field_size = 0;
        std::uint32_t field_alignment = 1;

        if (!getReferencedTypeSizeAlign(
                module,
                variant.payload_type_indices[i],
                options,
                field_size,
                field_alignment)) {
            return false;
        }

        offset = alignTo(offset, field_alignment);
        offset += field_size;

        if (field_alignment > max_alignment) {
            max_alignment = field_alignment;
        }
    }

    out_alignment = max_alignment;
    out_size = alignTo(offset, max_alignment);
    return true;
}

} /* namespace vvm */
} /* namespace veyra */