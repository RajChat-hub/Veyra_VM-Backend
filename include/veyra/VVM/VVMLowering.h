#ifndef VEYRA_VVM_VVMLOWERING_H
#define VEYRA_VVM_VVMLOWERING_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VIR/VIRModule.h"
#include "veyra/VVM/VVMModule.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VIR/VIRFunction.h"
#include "veyra/VIR/VIRBlock.h"
#include "veyra/VIR/VIRInst.h"
#include "veyra/VIR/VIRType.h"
#include "veyra/VIR/VIRValue.h"  

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vvm {

enum class VVMLoweringStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    UnsupportedIR,
    TypeLoweringFailed,
    ConstLoweringFailed,
    FunctionLoweringFailed,
    BlockLoweringFailed,
    InstructionLoweringFailed,
    ModuleConstructionFailed
};

struct VVMLoweringOptions {
    bool include_debug_info;
    bool verify_after_lowering;
    bool preserve_symbol_names;
    bool deterministic_ids;
    bool lower_extern_as_imports;

    VVMLoweringOptions() noexcept
        : include_debug_info(true),
          verify_after_lowering(true),
          preserve_symbol_names(true),
          deterministic_ids(true),
          lower_extern_as_imports(true) {}
};

struct VVMLoweringResult {
    VVMLoweringStatus status;
    std::string message;
    std::size_t functions_lowered;
    std::size_t blocks_lowered;
    std::size_t instructions_lowered;

    VVMLoweringResult() noexcept
        : status(VVMLoweringStatus::Ok),
          message(),
          functions_lowered(0),
          blocks_lowered(0),
          instructions_lowered(0) {}

    bool ok() const noexcept {
        return status == VVMLoweringStatus::Ok;
    }
};

class VVMLowering {
public:
    VVMLowering();
    explicit VVMLowering(VVMLoweringOptions options) noexcept;

    const VVMLoweringOptions& getOptions() const noexcept;
    void setOptions(const VVMLoweringOptions& options) noexcept;

    VVMLoweringResult lowerModule(
        const vir::VIRModule& input_module,
        VVMModule& out_module) const;

    static VVMLoweringResult lowerVIRModule(
        const vir::VIRModule& input_module,
        VVMModule& out_module,
        const VVMLoweringOptions& options = VVMLoweringOptions());

private:
    VVMLoweringOptions options_;

    static VVMLoweringResult makeError(
        VVMLoweringStatus status,
        const std::string& message) noexcept;

    static void initializeModuleMetadata(
        const vir::VIRModule& input_module,
        const VVMLoweringOptions& options,
        VVMModule& out_module);

    static bool lowerTypes(
        const vir::VIRModule& input_module,
        const VVMLoweringOptions& options,
        VVMModule& out_module);

    static bool lowerConstants(
        const vir::VIRModule& input_module,
        const VVMLoweringOptions& options,
        VVMModule& out_module);

    static bool lowerGlobals(
        const vir::VIRModule& input_module,
        const VVMLoweringOptions& options,
        VVMModule& out_module);

    static bool lowerFunctions(
        const vir::VIRModule& input_module,
        const VVMLoweringOptions& options,
        VVMModule& out_module,
        VVMLoweringResult& io_result);

    static bool lowerSingleFunction(
        const vir::VIRModule& input_module,
        const vir::VIRFunction& input_function,
        const VVMLoweringOptions& options,
        VVMModule& out_module,
        VVMLoweringResult& io_result);

    static bool lowerBlocks(
        const vir::VIRModule& input_module,
        const vir::VIRFunction& input_function,
        const VVMLoweringOptions& options,
        VVMFunction& out_function,
        VVMLoweringResult& io_result);

    static bool lowerSingleBlock(
        const vir::VIRModule& input_module,
        const vir::VIRFunction& input_function,
        const vir::VIRBlock& input_block,
        const VVMLoweringOptions& options,
        VVMFunction& out_function,
        VVMLoweringResult& io_result);

    static bool lowerInstructions(
        const vir::VIRModule& input_module,
        const vir::VIRFunction& input_function,
        const vir::VIRBlock& input_block,
        const VVMLoweringOptions& options,
        VVMBlock& out_block,
        VVMLoweringResult& io_result);

    static bool lowerSingleInstruction(
        const vir::VIRModule& input_module,
        const vir::VIRFunction& input_function,
        const vir::VIRBlock& input_block,
        const vir::VIRInst& input_inst,
        const VVMLoweringOptions& options,
        VVMBlock& out_block,
        VVMLoweringResult& io_result);

    static bool mapVIRTypeToVVMType(
        const vir::VIRType& input_type,
        const VVMLoweringOptions& options,
        VVMType& out_type);

    static bool mapVIRFunctionSignature(
        const vir::VIRFunction& input_function,
        const VVMLoweringOptions& options,
        VVMFunction& out_function);

    static bool attachDebugMetadata(
        const vir::VIRModule& input_module,
        const VVMLoweringOptions& options,
        VVMModule& out_module);

    static bool finalizeModule(
        const VVMLoweringOptions& options,
        VVMModule& out_module);
};

} /* namespace vvm */
} /* namespace veyra */

#endif /* VEYRA_VVM_VVMLOWERING_H */