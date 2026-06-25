#include "veyra/VVM/VVMLowering.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMConstPool.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMType.h"

namespace veyra {
namespace vvm {

/* ========================================================================= */
/* Constructors / options                                                    */
/* ========================================================================= */

VVMLowering::VVMLowering()
    : options_() {}

VVMLowering::VVMLowering(VVMLoweringOptions options) noexcept
    : options_(options) {}

const VVMLoweringOptions& VVMLowering::getOptions() const noexcept {
    return options_;
}

void VVMLowering::setOptions(const VVMLoweringOptions& options) noexcept {
    options_ = options;
}

/* ========================================================================= */
/* Result helpers                                                            */
/* ========================================================================= */

VVMLoweringResult VVMLowering::makeError(
    VVMLoweringStatus status,
    const std::string& message) noexcept {
    VVMLoweringResult result;
    result.status = status;
    result.message = message;
    return result;
}

/* ========================================================================= */
/* Public lowering API                                                       */
/* ========================================================================= */

VVMLoweringResult VVMLowering::lowerModule(
    const vir::VIRModule& input_module,
    VVMModule& out_module) const {
    return lowerVIRModule(input_module, out_module, options_);
}

VVMLoweringResult VVMLowering::lowerVIRModule(
    const vir::VIRModule& input_module,
    VVMModule& out_module,
    const VVMLoweringOptions& options) {
    out_module.clear();

    initializeModuleMetadata(input_module, options, out_module);

    if (!lowerTypes(input_module, options, out_module)) {
        return makeError(
            VVMLoweringStatus::TypeLoweringFailed,
            "Failed to lower VIR types to VVM types");
    }

    if (!lowerConstants(input_module, options, out_module)) {
        return makeError(
            VVMLoweringStatus::ConstLoweringFailed,
            "Failed to lower VIR constants to VVM constant pool");
    }

    if (!lowerGlobals(input_module, options, out_module)) {
        return makeError(
            VVMLoweringStatus::ModuleConstructionFailed,
            "Failed to lower VIR globals to VVM globals");
    }

    VVMLoweringResult result;
    if (!lowerFunctions(input_module, options, out_module, result)) {
        if (result.status == VVMLoweringStatus::Ok) {
            result.status = VVMLoweringStatus::FunctionLoweringFailed;
            result.message = "Failed to lower VIR functions to VVM functions";
        }
        return result;
    }

    if (options.include_debug_info) {
        if (!attachDebugMetadata(input_module, options, out_module)) {
            return makeError(
                VVMLoweringStatus::ModuleConstructionFailed,
                "Failed to attach VVM debug metadata");
        }
    }

    if (!finalizeModule(options, out_module)) {
        return makeError(
            VVMLoweringStatus::ModuleConstructionFailed,
            "Failed to finalize VVM module");
    }

    if (options.verify_after_lowering && !out_module.isWellFormed()) {
        return makeError(
            VVMLoweringStatus::ModuleConstructionFailed,
            "Lowered VVM module is not well formed");
    }

    result.status = VVMLoweringStatus::Ok;
    return result;
}

/* ========================================================================= */
/* Module metadata                                                           */
/* ========================================================================= */

void VVMLowering::initializeModuleMetadata(
    const vir::VIRModule&,
    const VVMLoweringOptions& options,
    VVMModule& out_module) {
    out_module.clear();
    out_module.setName("unnamed.module");
    out_module.setSourceModuleName("unnamed.module");
    out_module.setKind(VVMModuleKind::Library);
    out_module.setVersion(VVMModuleVersion{0, 1, 0});
    out_module.setFlags(static_cast<std::uint32_t>(VVMModuleFlag::IsPortable));

    if (options.include_debug_info) {
        out_module.addFlag(VVMModuleFlag::HasDebugInfo);
    }
}

/* ========================================================================= */
/* Type lowering                                                             */
/* ========================================================================= */

bool VVMLowering::lowerTypes(
    const vir::VIRModule&,
    const VVMLoweringOptions&,
    VVMModule& out_module) {
    out_module.types().clear();

    VVMType void_type(VVMTypeKind::Void, "void");
    void_type.addFlag(VVMTypeFlag::Primitive);
    void_type.addFlag(VVMTypeFlag::Sized);
    void_type.setSizeOf(0);
    void_type.setAlignment(1);
    out_module.addType(std::move(void_type));

    VVMType bool_type(VVMTypeKind::Bool, "bool");
    bool_type.addFlag(VVMTypeFlag::Primitive);
    bool_type.addFlag(VVMTypeFlag::Sized);
    bool_type.setSizeOf(1);
    bool_type.setAlignment(1);
    out_module.addType(std::move(bool_type));

    VVMType i32_type(VVMTypeKind::I32, "i32");
    i32_type.addFlag(VVMTypeFlag::Primitive);
    i32_type.addFlag(VVMTypeFlag::Sized);
    i32_type.setSizeOf(4);
    i32_type.setAlignment(4);
    out_module.addType(std::move(i32_type));

    VVMType i64_type(VVMTypeKind::I64, "i64");
    i64_type.addFlag(VVMTypeFlag::Primitive);
    i64_type.addFlag(VVMTypeFlag::Sized);
    i64_type.setSizeOf(8);
    i64_type.setAlignment(8);
    out_module.addType(std::move(i64_type));

    VVMType f32_type(VVMTypeKind::F32, "f32");
    f32_type.addFlag(VVMTypeFlag::Primitive);
    f32_type.addFlag(VVMTypeFlag::Sized);
    f32_type.setSizeOf(4);
    f32_type.setAlignment(4);
    out_module.addType(std::move(f32_type));

    VVMType f64_type(VVMTypeKind::F64, "f64");
    f64_type.addFlag(VVMTypeFlag::Primitive);
    f64_type.addFlag(VVMTypeFlag::Sized);
    f64_type.setSizeOf(8);
    f64_type.setAlignment(8);
    out_module.addType(std::move(f64_type));

    VVMType str_type(VVMTypeKind::Str, "str");
    str_type.addFlag(VVMTypeFlag::ReferenceLike);
    str_type.addFlag(VVMTypeFlag::Sized);
    str_type.setSizeOf(8);
    str_type.setAlignment(8);
    out_module.addType(std::move(str_type));

    return true;
}

/* ========================================================================= */
/* Constant / global lowering                                                */
/* ========================================================================= */

bool VVMLowering::lowerConstants(
    const vir::VIRModule&,
    const VVMLoweringOptions&,
    VVMModule& out_module) {
    out_module.constPool().clear();
    return true;
}

bool VVMLowering::lowerGlobals(
    const vir::VIRModule&,
    const VVMLoweringOptions&,
    VVMModule& out_module) {
    out_module.globals().clear();
    return true;
}

/* ========================================================================= */
/* Function lowering                                                         */
/* ========================================================================= */

bool VVMLowering::lowerFunctions(
    const vir::VIRModule&,
    const VVMLoweringOptions&,
    VVMModule&,
    VVMLoweringResult&) {
    /*
     * VIR traversal is intentionally left behind a narrow bridge point.
     * Once VIRModule/VIRFunction enumeration APIs are locked, this stage
     * should enumerate all VIR functions and call lowerSingleFunction().
     */
    return true;
}

bool VVMLowering::lowerSingleFunction(
    const vir::VIRModule&,
    const vir::VIRFunction& input_function,
    const VVMLoweringOptions& options,
    VVMModule& out_module,
    VVMLoweringResult& io_result) {
    VVMFunction out_function("lowered.function");
    out_function.setKind(VVMFunctionKind::User);
    out_function.setReturnTypeIndex(0);

    if (!mapVIRFunctionSignature(input_function, options, out_function)) {
        io_result.status = VVMLoweringStatus::FunctionLoweringFailed;
        io_result.message = "Failed to lower VIR function signature";
        return false;
    }

    if (!lowerBlocks(vir::VIRModule{}, input_function, options, out_function, io_result)) {
        if (io_result.status == VVMLoweringStatus::Ok) {
            io_result.status = VVMLoweringStatus::BlockLoweringFailed;
            io_result.message = "Failed to lower VIR function blocks";
        }
        return false;
    }

    if (!out_function.isWellFormed()) {
        io_result.status = VVMLoweringStatus::FunctionLoweringFailed;
        io_result.message = "Lowered VVM function is not well formed";
        return false;
    }

    out_module.addFunction(std::move(out_function));
    ++io_result.functions_lowered;
    return true;
}

bool VVMLowering::lowerBlocks(
    const vir::VIRModule&,
    const vir::VIRFunction&,
    const VVMLoweringOptions&,
    VVMFunction&,
    VVMLoweringResult&) {
    /*
     * This stage becomes active once VIR block enumeration is locked.
     */
    return true;
}

bool VVMLowering::lowerSingleBlock(
    const vir::VIRModule&,
    const vir::VIRFunction& input_function,
    const vir::VIRBlock& input_block,
    const VVMLoweringOptions& options,
    VVMFunction& out_function,
    VVMLoweringResult& io_result) {
    (void)input_function;

    VVMBlock out_block("lowered.block");

    if (!lowerInstructions(vir::VIRModule{}, input_function, input_block, options, out_block, io_result)) {
        if (io_result.status == VVMLoweringStatus::Ok) {
            io_result.status = VVMLoweringStatus::InstructionLoweringFailed;
            io_result.message = "Failed to lower VIR block instructions";
        }
        return false;
    }

    if (!out_block.hasTerminator()) {
        out_block.addInstruction(makeBareInstruction(VVMOpcode::RET_VOID));
    }

    if (!out_block.isWellFormed()) {
        io_result.status = VVMLoweringStatus::BlockLoweringFailed;
        io_result.message = "Lowered VVM block is not well formed";
        return false;
    }

    out_function.addBlock(std::move(out_block));
    ++io_result.blocks_lowered;
    return true;
}

bool VVMLowering::lowerInstructions(
    const vir::VIRModule&,
    const vir::VIRFunction&,
    const vir::VIRBlock&,
    const VVMLoweringOptions&,
    VVMBlock&,
    VVMLoweringResult&) {
    /*
     * This stage becomes active once VIR instruction enumeration is locked.
     */
    return true;
}

bool VVMLowering::lowerSingleInstruction(
    const vir::VIRModule&,
    const vir::VIRFunction&,
    const vir::VIRBlock&,
    const vir::VIRInst&,
    const VVMLoweringOptions&,
    VVMBlock& out_block,
    VVMLoweringResult& io_result) {
    out_block.addInstruction(makeBareInstruction(VVMOpcode::NOP));
    ++io_result.instructions_lowered;
    return true;
}

/* ========================================================================= */
/* Mapping helpers                                                           */
/* ========================================================================= */

bool VVMLowering::mapVIRTypeToVVMType(
    const vir::VIRType&,
    const VVMLoweringOptions&,
    VVMType& out_type) {
    out_type.clear();
    out_type.setKind(VVMTypeKind::Named);
    out_type.setName("vir.mapped.type");
    out_type.addFlag(VVMTypeFlag::Sized);
    out_type.setSizeOf(8);
    out_type.setAlignment(8);
    return true;
}

bool VVMLowering::mapVIRFunctionSignature(
    const vir::VIRFunction&,
    const VVMLoweringOptions&,
    VVMFunction& out_function) {
    if (out_function.getName().empty()) {
        out_function.setName("lowered.function");
    }

    if (out_function.getReturnTypeIndex() >= 0xFFFFFFFFu) {
        return false;
    }

    return true;
}

/* ========================================================================= */
/* Debug / finalize                                                          */
/* ========================================================================= */

bool VVMLowering::attachDebugMetadata(
    const vir::VIRModule&,
    const VVMLoweringOptions&,
    VVMModule& out_module) {
    out_module.addFlag(VVMModuleFlag::HasDebugInfo);
    return true;
}

bool VVMLowering::finalizeModule(
    const VVMLoweringOptions& options,
    VVMModule& out_module) {
    if (options.verify_after_lowering) {
        out_module.addFlag(VVMModuleFlag::Verified);
    }

    if (!out_module.hasEntryFunctionName()) {
        const std::vector<VVMFunction>& functions = out_module.functions();
        for (std::size_t i = 0; i < functions.size(); ++i) {
            if (functions[i].getKind() == VVMFunctionKind::EntryPoint ||
                functions[i].getName() == "main") {
                out_module.setEntryFunctionName(functions[i].getName());
                break;
            }
        }
    }

    return out_module.isWellFormed() || out_module.functions().empty();
}

} /* namespace vvm */
} /* namespace veyra */