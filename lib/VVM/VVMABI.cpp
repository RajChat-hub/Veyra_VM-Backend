#include "veyra/VVM/VVMABI.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace vvm {

VVMABI::VVMABI()
    : options_() {}

VVMABI::VVMABI(VVMABIOptions options) noexcept
    : options_(options) {}

const VVMABIOptions& VVMABI::getOptions() const noexcept {
    return options_;
}

void VVMABI::setOptions(const VVMABIOptions& options) noexcept {
    options_ = options;
}

VVMABIResult VVMABI::classifyType(
    const VVMModule& module,
    std::uint32_t type_index,
    VVMABISignatureEntry& out_entry) const {
    return classifyModuleType(module, type_index, out_entry, options_);
}

VVMABIResult VVMABI::computeFunctionABI(
    const VVMModule& module,
    std::uint32_t function_index,
    VVMFunctionABIInfo& out_info) const {
    return computeModuleFunctionABI(module, function_index, out_info, options_);
}

VVMABIResult VVMABI::classifyModuleType(
    const VVMModule& module,
    std::uint32_t type_index,
    VVMABISignatureEntry& out_entry,
    const VVMABIOptions& options) {
    out_entry = VVMABISignatureEntry{};

    if (type_index >= module.types().size()) {
        return makeError(VVMABIStatus::InvalidArgument, "Type index is out of range");
    }

    VVMTypeLayout layout;
    VVMLayoutResult layout_result =
        VVMLayout::computeModuleTypeLayout(module, type_index, layout, options.layout_options);
    if (!layout_result.ok()) {
        return makeError(VVMABIStatus::LayoutFailure, layout_result.message);
    }

    const VVMType& type = module.types()[type_index];
    if (!classifyTypeLayout(type, layout, options, out_entry)) {
        return makeError(VVMABIStatus::UnsupportedType, "Failed to classify type for ABI");
    }

    out_entry.type_index = type_index;
    return VVMABIResult{};
}

VVMABIResult VVMABI::computeModuleFunctionABI(
    const VVMModule& module,
    std::uint32_t function_index,
    VVMFunctionABIInfo& out_info,
    const VVMABIOptions& options) {
    out_info = VVMFunctionABIInfo{};

    if (function_index >= module.functions().size()) {
        return makeError(VVMABIStatus::InvalidArgument, "Function index is out of range");
    }

    const VVMFunction& function = module.functions()[function_index];
    out_info.function_index = function_index;

    if (!computeReturnInfo(module, function, options, out_info)) {
        return makeError(VVMABIStatus::ABIFailure, "Failed to compute ABI return classification");
    }

    if (!computeParameterInfos(module, function, options, out_info)) {
        return makeError(VVMABIStatus::ABIFailure, "Failed to compute ABI parameter classification");
    }

    if (!computeFrameLayout(module, function, options, out_info)) {
        return makeError(VVMABIStatus::ABIFailure, "Failed to compute ABI frame layout");
    }

    return VVMABIResult{};
}

VVMABIResult VVMABI::makeError(
    VVMABIStatus status,
    const std::string& message) noexcept {
    VVMABIResult result;
    result.status = status;
    result.message = message;
    return result;
}

bool VVMABI::classifyTypeLayout(
    const VVMType& type,
    const VVMTypeLayout& layout,
    const VVMABIOptions& options,
    VVMABISignatureEntry& out_entry) {
    out_entry = VVMABISignatureEntry{};
    out_entry.size = layout.size;
    out_entry.alignment = layout.alignment == 0 ? 1 : layout.alignment;
    out_entry.indirect = false;

    switch (type.getKind()) {
        case VVMTypeKind::Void:
            out_entry.value_class = VVMABIValueClass::Void;
            return true;

        case VVMTypeKind::Bool:
        case VVMTypeKind::I8:
        case VVMTypeKind::I16:
        case VVMTypeKind::I32:
        case VVMTypeKind::I64:
        case VVMTypeKind::U8:
        case VVMTypeKind::U16:
        case VVMTypeKind::U32:
        case VVMTypeKind::U64:
            out_entry.value_class = VVMABIValueClass::Integer;
            return true;

        case VVMTypeKind::F32:
        case VVMTypeKind::F64:
            out_entry.value_class = VVMABIValueClass::FloatingPoint;
            return true;

        case VVMTypeKind::Str:
        case VVMTypeKind::Pointer:
        case VVMTypeKind::Function:
            out_entry.value_class = VVMABIValueClass::Reference;
            return true;

        case VVMTypeKind::Array:
        case VVMTypeKind::Struct:
        case VVMTypeKind::Enum:
            if (!layout.sized) {
                return false;
            }

            if (options.use_indirect_for_large_aggregates &&
                layout.size > options.indirect_threshold) {
                out_entry.value_class = VVMABIValueClass::Indirect;
                out_entry.indirect = true;
            } else {
                out_entry.value_class = VVMABIValueClass::Aggregate;
            }
            return true;

        case VVMTypeKind::Named:
            if (type.isReferenceLike()) {
                out_entry.value_class = VVMABIValueClass::Reference;
                return true;
            }

            if (!layout.sized) {
                return false;
            }

            if (options.use_indirect_for_large_aggregates &&
                layout.size > options.indirect_threshold) {
                out_entry.value_class = VVMABIValueClass::Indirect;
                out_entry.indirect = true;
            } else {
                out_entry.value_class = VVMABIValueClass::Aggregate;
            }
            return true;

        case VVMTypeKind::Invalid:
        default:
            return false;
    }
}

bool VVMABI::computeReturnInfo(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMABIOptions& options,
    VVMFunctionABIInfo& out_info) {
    if (module.types().empty()) {
        out_info.return_info.type_index = 0;
        out_info.return_info.value_class = VVMABIValueClass::Void;
        out_info.return_info.size = 0;
        out_info.return_info.alignment = 1;
        out_info.return_info.indirect = false;
        out_info.has_sret = false;
        return true;
    }

    VVMABISignatureEntry entry;
    VVMABIResult result =
        classifyModuleType(module, function.getReturnTypeIndex(), entry, options);
    if (!result.ok()) {
        return false;
    }

    out_info.return_info = entry;
    out_info.has_sret = (entry.value_class == VVMABIValueClass::Indirect);
    return true;
}

bool VVMABI::computeParameterInfos(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMABIOptions& options,
    VVMFunctionABIInfo& out_info) {
    out_info.parameter_infos.clear();
    out_info.stack_arg_bytes = 0;

    const std::vector<VVMFunctionParameter>& params = function.parameters();
    for (std::size_t i = 0; i < params.size(); ++i) {
        VVMABISignatureEntry entry;
        VVMABIResult result =
            classifyModuleType(module, params[i].type_index, entry, options);
        if (!result.ok()) {
            return false;
        }

        out_info.parameter_infos.push_back(entry);

        std::uint32_t slot_size = entry.indirect
            ? options.layout_options.pointer_size
            : entry.size;
        std::uint32_t slot_alignment = entry.indirect
            ? options.layout_options.pointer_alignment
            : entry.alignment;

        if (options.align_stack_to_pointer &&
            slot_alignment < options.layout_options.pointer_alignment) {
            slot_alignment = options.layout_options.pointer_alignment;
        }

        out_info.stack_arg_bytes =
            VVMLayout::alignTo(out_info.stack_arg_bytes, slot_alignment);
        out_info.stack_arg_bytes += slot_size;
    }

    if (out_info.has_sret) {
        out_info.stack_arg_bytes =
            VVMLayout::alignTo(out_info.stack_arg_bytes, options.layout_options.pointer_alignment);
        out_info.stack_arg_bytes += options.layout_options.pointer_size;
    }

    return true;
}

bool VVMABI::computeFrameLayout(
    const VVMModule& module,
    const VVMFunction& function,
    const VVMABIOptions& options,
    VVMFunctionABIInfo& out_info) {
    (void)module;

    std::uint32_t frame_bytes = 0;
    const std::vector<VVMLocalSlot>& locals = function.locals();

    for (std::size_t i = 0; i < locals.size(); ++i) {
        if (locals[i].type_index >= module.types().size()) {
            return false;
        }

        VVMABISignatureEntry entry;
        VVMABIResult result =
            classifyModuleType(module, locals[i].type_index, entry, options);
        if (!result.ok()) {
            return false;
        }

        std::uint32_t slot_size = entry.indirect
            ? options.layout_options.pointer_size
            : entry.size;
        std::uint32_t slot_alignment = entry.indirect
            ? options.layout_options.pointer_alignment
            : entry.alignment;

        if (options.align_stack_to_pointer &&
            slot_alignment < options.layout_options.pointer_alignment) {
            slot_alignment = options.layout_options.pointer_alignment;
        }

        frame_bytes = VVMLayout::alignTo(frame_bytes, slot_alignment);
        frame_bytes += slot_size;
    }

    frame_bytes = VVMLayout::alignTo(frame_bytes, options.layout_options.pointer_alignment);
    out_info.local_frame_bytes = frame_bytes;
    return true;
}

} /* namespace vvm */
} /* namespace veyra */