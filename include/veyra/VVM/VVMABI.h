#ifndef VEYRA_VVM_VVMABI_H
#define VEYRA_VVM_VVMABI_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMLayout.h"
#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMType.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMABIKind : std::uint8_t {
    Invalid = 0,
    Native64,
    Portable64,
    Compact32
};

enum class VVMABIStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidModule,
    InvalidFunction,
    InvalidType,
    UnsupportedType,
    LayoutFailure,
    ABIFailure
};

enum class VVMABIValueClass : std::uint8_t {
    Invalid = 0,
    Void,
    Integer,
    FloatingPoint,
    Reference,
    Aggregate,
    Indirect
};

struct VVMABISignatureEntry {
    std::uint32_t type_index;
    VVMABIValueClass value_class;
    std::uint32_t size;
    std::uint32_t alignment;
    bool indirect;

    VVMABISignatureEntry() noexcept
        : type_index(0),
          value_class(VVMABIValueClass::Invalid),
          size(0),
          alignment(1),
          indirect(false) {}
};

struct VVMFunctionABIInfo {
    std::uint32_t function_index;
    VVMABISignatureEntry return_info;
    std::vector<VVMABISignatureEntry> parameter_infos;
    std::uint32_t stack_arg_bytes;
    std::uint32_t local_frame_bytes;
    bool has_sret;

    VVMFunctionABIInfo() noexcept
        : function_index(0),
          return_info(),
          parameter_infos(),
          stack_arg_bytes(0),
          local_frame_bytes(0),
          has_sret(false) {}
};

struct VVMABIOptions {
    VVMABIKind abi_kind;
    bool use_indirect_for_large_aggregates;
    std::uint32_t indirect_threshold;
    bool align_stack_to_pointer;
    VVMLayoutOptions layout_options;

    VVMABIOptions() noexcept
        : abi_kind(VVMABIKind::Portable64),
          use_indirect_for_large_aggregates(true),
          indirect_threshold(16),
          align_stack_to_pointer(true),
          layout_options() {}
};

struct VVMABIResult {
    VVMABIStatus status;
    std::string message;

    VVMABIResult() noexcept
        : status(VVMABIStatus::Ok),
          message() {}

    bool ok() const noexcept {
        return status == VVMABIStatus::Ok;
    }
};

class VVMABI {
public:
    VVMABI();
    explicit VVMABI(VVMABIOptions options) noexcept;

    const VVMABIOptions& getOptions() const noexcept;
    void setOptions(const VVMABIOptions& options) noexcept;

    VVMABIResult classifyType(
        const VVMModule& module,
        std::uint32_t type_index,
        VVMABISignatureEntry& out_entry) const;

    VVMABIResult computeFunctionABI(
        const VVMModule& module,
        std::uint32_t function_index,
        VVMFunctionABIInfo& out_info) const;

    static VVMABIResult classifyModuleType(
        const VVMModule& module,
        std::uint32_t type_index,
        VVMABISignatureEntry& out_entry,
        const VVMABIOptions& options = VVMABIOptions());

    static VVMABIResult computeModuleFunctionABI(
        const VVMModule& module,
        std::uint32_t function_index,
        VVMFunctionABIInfo& out_info,
        const VVMABIOptions& options = VVMABIOptions());

private:
    VVMABIOptions options_;

    static VVMABIResult makeError(
        VVMABIStatus status,
        const std::string& message) noexcept;

    static bool classifyTypeLayout(
        const VVMType& type,
        const VVMTypeLayout& layout,
        const VVMABIOptions& options,
        VVMABISignatureEntry& out_entry);

    static bool computeReturnInfo(
        const VVMModule& module,
        const VVMFunction& function,
        const VVMABIOptions& options,
        VVMFunctionABIInfo& out_info);

    static bool computeParameterInfos(
        const VVMModule& module,
        const VVMFunction& function,
        const VVMABIOptions& options,
        VVMFunctionABIInfo& out_info);

    static bool computeFrameLayout(
        const VVMModule& module,
        const VVMFunction& function,
        const VVMABIOptions& options,
        VVMFunctionABIInfo& out_info);
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMABI_H */