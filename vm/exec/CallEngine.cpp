/*
 * Veyra Virtual Machine
 * CallEngine.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/VMContext.h"
#include "veyravm/VMThread.h"
#include "veyravm/VMStack.h"
#include "veyravm/VMFrame.h"
#include "veyravm/VMValue.h"
#include "veyravm/ModuleImage.h"
#include "veyravm/ModuleLoader.h"
#include "veyravm/NativeBridge.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMImportTable.h"
#include "veyra/VVM/VVMExportTable.h"
#include "veyra/VVM/VVMType.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal call status                                                      */
/* ========================================================================= */

enum class CallEngineStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    ThreadNotRunnable,
    StackMissing,
    FrameOverflow,
    ModuleNotFound,
    FunctionNotFound,
    ImportNotFound,
    NativeBridgeFailure,
    TypeMismatch,
    Unsupported
};

struct CallEngineResult {
    CallEngineStatus status;
    std::string message;
    std::size_t created_frame_index;

    CallEngineResult() noexcept
        : status(CallEngineStatus::Ok),
          message(),
          created_frame_index(VMFrame::kInvalidIndex) {}

    bool ok() const noexcept {
        return status == CallEngineStatus::Ok;
    }
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

static CallEngineResult makeError(
    CallEngineStatus status,
    const std::string& message) noexcept {
    CallEngineResult result;
    result.status = status;
    result.message = message;
    return result;
}

static bool isCallableFunctionIndex(
    const ModuleImage& module_image,
    std::uint32_t function_index) noexcept {
    return module_image.hasModule() &&
           function_index < module_image.module().functions().size();
}

static const ModuleImage* getCurrentModule(
    const VMContext& context,
    const VMThread& thread) noexcept {
    const ModuleLoader* loader = context.getModuleLoader();
    if (loader == nullptr) {
        return nullptr;
    }

    return loader->getModule(thread.getCurrentModuleId());
}

static VMFrame makeChildFrame(
    const VMThread& thread,
    const ModuleImage& module_image,
    const vvm::VVMFunction& function,
    std::uint32_t function_index,
    std::size_t parent_frame_index,
    std::size_t argument_count,
    std::size_t value_stack_base) {
    VMFrame frame;
    frame.kind = VMFrameKind::Bytecode;
    frame.parent_frame_index = parent_frame_index;
    frame.module_id = static_cast<std::uint32_t>(module_image.getModuleId());
    frame.function_index = function_index;
    frame.block_index = 0u;
    frame.instruction_offset = 0u;
    frame.return_instruction_offset = thread.getInstructionPointer() + 1u;
    frame.value_stack_base = value_stack_base;
    frame.value_stack_limit = value_stack_base + argument_count;
    frame.local_base = value_stack_base;
    frame.argument_count = argument_count;
    frame.native_target = 0u;
    frame.extern_handle = 0u;
    frame.function_name = function.name;
    frame.module_name = module_image.getName();
    return frame;
}

static bool valueMatchesTypeKind(
    const VMValue& value,
    const vvm::VVMType& type) noexcept {
    switch (type.kind) {
        case vvm::VVMTypeKind::Void:
            return value.getKind() == VMValueKind::Void;

        case vvm::VVMTypeKind::Bool:
            return value.getKind() == VMValueKind::Bool;

        case vvm::VVMTypeKind::I8:
            return value.getKind() == VMValueKind::I8;
        case vvm::VVMTypeKind::I16:
            return value.getKind() == VMValueKind::I16;
        case vvm::VVMTypeKind::I32:
            return value.getKind() == VMValueKind::I32;
        case vvm::VVMTypeKind::I64:
            return value.getKind() == VMValueKind::I64;

        case vvm::VVMTypeKind::U8:
            return value.getKind() == VMValueKind::U8;
        case vvm::VVMTypeKind::U16:
            return value.getKind() == VMValueKind::U16;
        case vvm::VVMTypeKind::U32:
            return value.getKind() == VMValueKind::U32;
        case vvm::VVMTypeKind::U64:
            return value.getKind() == VMValueKind::U64;

        case vvm::VVMTypeKind::F32:
            return value.getKind() == VMValueKind::F32;
        case vvm::VVMTypeKind::F64:
            return value.getKind() == VMValueKind::F64;

        case vvm::VVMTypeKind::Pointer:
        case vvm::VVMTypeKind::Array:
        case vvm::VVMTypeKind::Slice:
        case vvm::VVMTypeKind::Struct:
        case vvm::VVMTypeKind::Enum:
        case vvm::VVMTypeKind::String:
            return value.isReferenceLike();

        case vvm::VVMTypeKind::Function:
            return value.getKind() == VMValueKind::FunctionRef ||
                   value.getKind() == VMValueKind::Handle;

        default:
            return true;
    }
}

static bool validateArgumentsAgainstFunctionType(
    const ModuleImage& module_image,
    const vvm::VVMFunction& function,
    const std::vector<VMValue>& arguments) noexcept {
    if (!module_image.hasModule()) {
        return false;
    }

    const auto& types = module_image.module().types();
    if (function.type_index >= types.size()) {
        return false;
    }

    const auto& signature = types[function.type_index];
    if (signature.kind != vvm::VVMTypeKind::Function) {
        return false;
    }

    if (signature.param_type_indices.size() != arguments.size()) {
        return false;
    }

    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const std::uint32_t type_index = signature.param_type_indices[i];
        if (type_index >= types.size()) {
            return false;
        }

        if (!valueMatchesTypeKind(arguments[i], types[type_index])) {
            return false;
        }
    }

    return true;
}

static CallEngineResult invokeBytecodeFunction(
    VMContext& context,
    VMThread& thread,
    const ModuleImage& module_image,
    std::uint32_t function_index,
    const std::vector<VMValue>& arguments) {
    VMStack* stack = thread.getStack();
    if (stack == nullptr) {
        return makeError(
            CallEngineStatus::StackMissing,
            "VM thread does not have an attached stack.");
    }

    if (!isCallableFunctionIndex(module_image, function_index)) {
        return makeError(
            CallEngineStatus::FunctionNotFound,
            "Requested bytecode function index is out of range.");
    }

    const auto& function = module_image.module().functions()[function_index];

    if (!validateArgumentsAgainstFunctionType(module_image, function, arguments)) {
        return makeError(
            CallEngineStatus::TypeMismatch,
            "Call arguments do not match the target function signature.");
    }

    const VMFrame* current_frame = stack->topFrame();
    const std::size_t parent_index =
        current_frame != nullptr ? current_frame->frame_index
                                 : VMFrame::kInvalidIndex;

    const std::size_t value_stack_base = stack->valueCount();

    for (const VMValue& argument : arguments) {
        const VMStackStatus push_status = stack->pushValue(argument);
        if (push_status != VMStackStatus::Ok) {
            return makeError(
                CallEngineStatus::FrameOverflow,
                "Failed to push call arguments onto the VM value stack.");
        }
    }

    VMFrame new_frame = makeChildFrame(
        thread,
        module_image,
        function,
        function_index,
        parent_index,
        arguments.size(),
        value_stack_base);

    const VMStackStatus frame_status = stack->pushFrame(std::move(new_frame));
    if (frame_status != VMStackStatus::Ok) {
        stack->popValues(arguments.size());
        return makeError(
            CallEngineStatus::FrameOverflow,
            "Failed to push a new VM call frame.");
    }

    thread.setCurrentModuleId(static_cast<std::uint32_t>(module_image.getModuleId()));
    thread.setCurrentFunctionIndex(function_index);
    thread.setInstructionPointer(0u);
    thread.noteCall();
    context.pushCallFrame();

    CallEngineResult result;
    result.status = CallEngineStatus::Ok;
    result.created_frame_index = stack->frameCount() - 1u;
    return result;
}

static CallEngineResult invokeImportedFunction(
    VMContext& context,
    VMThread& thread,
    const ModuleImage& current_module,
    std::uint32_t import_index,
    const std::vector<VMValue>& arguments,
    VMValue* out_result) {
    if (!current_module.hasModule()) {
        return makeError(
            CallEngineStatus::InvalidState,
            "Current module has no decoded VVM module.");
    }

    const auto& imports = current_module.module().imports();
    if (import_index >= imports.size()) {
        return makeError(
            CallEngineStatus::ImportNotFound,
            "Import index is out of range.");
    }

    const auto& import_entry = imports[import_index];

    const ModuleLoader* loader = context.getModuleLoader();
    if (loader != nullptr) {
        const ModuleImage* imported_module =
            loader->findModuleByName(import_entry.module_name);

        if (imported_module != nullptr && imported_module->hasModule()) {
            const auto& exports = imported_module->module().exports();
            for (const auto& export_entry : exports) {
                if (export_entry.name == import_entry.symbol_name) {
                    return invokeBytecodeFunction(
                        context,
                        thread,
                        *imported_module,
                        export_entry.function_index,
                        arguments);
                }
            }
        }
    }

    NativeBridge* bridge = context.getNativeBridge();
    if (bridge == nullptr) {
        return makeError(
            CallEngineStatus::NativeBridgeFailure,
            "No native bridge is available for imported call resolution.");
    }

    NativeBridgeResult bridge_result =
        bridge->invoke(
            thread,
            import_entry.module_name,
            import_entry.symbol_name,
            arguments);

    if (!bridge_result.ok()) {
        return makeError(
            CallEngineStatus::NativeBridgeFailure,
            bridge_result.message.empty()
                ? "Native bridge call failed."
                : bridge_result.message);
    }

    if (out_result != nullptr) {
        *out_result = bridge_result.return_value;
    }

    CallEngineResult result;
    result.status = CallEngineStatus::Ok;
    return result;
}

static CallEngineResult returnFromCurrentFrame(
    VMContext& context,
    VMThread& thread,
    const VMValue* return_value) {
    VMStack* stack = thread.getStack();
    if (stack == nullptr) {
        return makeError(
            CallEngineStatus::StackMissing,
            "VM thread does not have an attached stack.");
    }

    VMFrame* current_frame = stack->topFrame();
    if (current_frame == nullptr) {
        return makeError(
            CallEngineStatus::InvalidState,
            "There is no active frame to return from.");
    }

    const std::size_t parent_frame_index = current_frame->parent_frame_index;
    const std::size_t stack_base = current_frame->value_stack_base;

    stack->popFrame();

    while (stack->valueCount() > stack_base) {
        if (stack->popValue() != VMStackStatus::Ok) {
            break;
        }
    }

    if (return_value != nullptr) {
        stack->pushValue(*return_value);
    }

    context.popCallFrame();

    VMFrame* parent_frame =
        parent_frame_index != VMFrame::kInvalidIndex
            ? stack->getFrame(parent_frame_index)
            : nullptr;

    if (parent_frame != nullptr) {
        thread.setCurrentModuleId(parent_frame->module_id);
        thread.setCurrentFunctionIndex(parent_frame->function_index);
        thread.setInstructionPointer(parent_frame->return_instruction_offset);
        thread.setStatus(VMThreadStatus::Running);
    } else {
        thread.setStatus(VMThreadStatus::Completed);
    }

    CallEngineResult result;
    result.status = CallEngineStatus::Ok;
    return result;
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by exec pipeline                             */
/* ========================================================================= */

/*
 * No public CallEngine.h is present in the current tree yet, so these
 * functions provide the call engine implementation surface for future
 * integration by Dispatcher.cpp / Interpreter.cpp / StackMachine.cpp.
 */

CallEngineResult vmCallBytecodeFunction(
    VMContext& context,
    VMThread& thread,
    const ModuleImage& module_image,
    std::uint32_t function_index,
    const std::vector<VMValue>& arguments) {
    if (!context.isInitialized()) {
        return makeError(
            CallEngineStatus::InvalidState,
            "VM context is not initialized.");
    }

    if (!thread.isRunnable() && thread.getStatus() != VMThreadStatus::New) {
        return makeError(
            CallEngineStatus::ThreadNotRunnable,
            "VM thread is not runnable.");
    }

    return invokeBytecodeFunction(
        context,
        thread,
        module_image,
        function_index,
        arguments);
}

CallEngineResult vmCallImportedFunction(
    VMContext& context,
    VMThread& thread,
    std::uint32_t import_index,
    const std::vector<VMValue>& arguments,
    VMValue* out_result) {
    const ModuleImage* current_module = getCurrentModule(context, thread);
    if (current_module == nullptr) {
        return makeError(
            CallEngineStatus::ModuleNotFound,
            "Current module could not be resolved for import dispatch.");
    }

    return invokeImportedFunction(
        context,
        thread,
        *current_module,
        import_index,
        arguments,
        out_result);
}

CallEngineResult vmReturnFromFunction(
    VMContext& context,
    VMThread& thread,
    const VMValue* return_value) {
    return returnFromCurrentFrame(context, thread, return_value);
}

const char* vmCallEngineStatusString(CallEngineStatus status) noexcept {
    switch (status) {
        case CallEngineStatus::Ok:
            return "ok";
        case CallEngineStatus::InvalidArgument:
            return "invalid-argument";
        case CallEngineStatus::InvalidState:
            return "invalid-state";
        case CallEngineStatus::ThreadNotRunnable:
            return "thread-not-runnable";
        case CallEngineStatus::StackMissing:
            return "stack-missing";
        case CallEngineStatus::FrameOverflow:
            return "frame-overflow";
        case CallEngineStatus::ModuleNotFound:
            return "module-not-found";
        case CallEngineStatus::FunctionNotFound:
            return "function-not-found";
        case CallEngineStatus::ImportNotFound:
            return "import-not-found";
        case CallEngineStatus::NativeBridgeFailure:
            return "native-bridge-failure";
        case CallEngineStatus::TypeMismatch:
            return "type-mismatch";
        case CallEngineStatus::Unsupported:
            return "unsupported";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */