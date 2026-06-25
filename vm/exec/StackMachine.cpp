/*
 * Veyra Virtual Machine
 * StackMachine.cpp
 *
 * Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026
 */

#include "veyravm/VMContext.h"
#include "veyravm/VMThread.h"
#include "veyravm/VMStack.h"
#include "veyravm/VMValue.h"
#include "veyravm/VMFrame.h"
#include "veyravm/ModuleImage.h"
#include "veyravm/ModuleLoader.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMConstPool.h"
#include "veyra/VVM/VVMValue.h"

#include <cstddef>
#include <cstdint>
#include <limits>

namespace veyra {
namespace vm {
namespace {

/* ========================================================================= */
/* Internal stack machine status                                             */
/* ========================================================================= */

enum class StackMachineStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    StackMissing,
    StackUnderflow,
    StackOverflow,
    InvalidInstruction,
    InvalidConstantIndex,
    TypeMismatch,
    DivideByZero,
    Unsupported
};

struct StackMachineResult {
    StackMachineStatus status;
    std::string message;

    StackMachineResult() noexcept
        : status(StackMachineStatus::Ok),
          message() {}

    bool ok() const noexcept {
        return status == StackMachineStatus::Ok;
    }
};

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

static StackMachineResult makeError(
    StackMachineStatus status,
    const std::string& message) noexcept {
    StackMachineResult result;
    result.status = status;
    result.message = message;
    return result;
}

static VMStack* requireStack(VMThread& thread) noexcept {
    return thread.getStack();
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

static bool popValue(VMStack& stack, VMValue& out_value) noexcept {
    VMValue* top = stack.topValue();
    if (top == nullptr) {
        return false;
    }

    out_value = *top;
    return stack.popValue() == VMStackStatus::Ok;
}

static bool pushValue(VMStack& stack, const VMValue& value) noexcept {
    return stack.pushValue(value) == VMStackStatus::Ok;
}

static bool binaryOperandsAvailable(const VMStack& stack) noexcept {
    return stack.valueCount() >= 2u;
}

static bool unaryOperandAvailable(const VMStack& stack) noexcept {
    return stack.valueCount() >= 1u;
}

static bool isI32Binary(const VMValue& lhs, const VMValue& rhs) noexcept {
    return lhs.getKind() == VMValueKind::I32 &&
           rhs.getKind() == VMValueKind::I32;
}

static bool isI64Binary(const VMValue& lhs, const VMValue& rhs) noexcept {
    return lhs.getKind() == VMValueKind::I64 &&
           rhs.getKind() == VMValueKind::I64;
}

static bool isF32Binary(const VMValue& lhs, const VMValue& rhs) noexcept {
    return lhs.getKind() == VMValueKind::F32 &&
           rhs.getKind() == VMValueKind::F32;
}

static bool isF64Binary(const VMValue& lhs, const VMValue& rhs) noexcept {
    return lhs.getKind() == VMValueKind::F64 &&
           rhs.getKind() == VMValueKind::F64;
}

static StackMachineResult evalI32Add(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i32.add requires two stack operands.");
    }

    if (!isI32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i32.add requires two i32 operands.");
    }

    return pushValue(stack, VMValue::makeI32(lhs.asI32() + rhs.asI32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i32.add result.");
}

static StackMachineResult evalI32Sub(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i32.sub requires two stack operands.");
    }

    if (!isI32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i32.sub requires two i32 operands.");
    }

    return pushValue(stack, VMValue::makeI32(lhs.asI32() - rhs.asI32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i32.sub result.");
}

static StackMachineResult evalI32Mul(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i32.mul requires two stack operands.");
    }

    if (!isI32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i32.mul requires two i32 operands.");
    }

    return pushValue(stack, VMValue::makeI32(lhs.asI32() * rhs.asI32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i32.mul result.");
}

static StackMachineResult evalI32Div(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i32.div requires two stack operands.");
    }

    if (!isI32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i32.div requires two i32 operands.");
    }

    if (rhs.asI32() == 0) {
        return makeError(
            StackMachineStatus::DivideByZero,
            "i32.div attempted division by zero.");
    }

    return pushValue(stack, VMValue::makeI32(lhs.asI32() / rhs.asI32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i32.div result.");
}

static StackMachineResult evalI64Add(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i64.add requires two stack operands.");
    }

    if (!isI64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i64.add requires two i64 operands.");
    }

    return pushValue(stack, VMValue::makeI64(lhs.asI64() + rhs.asI64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i64.add result.");
}

static StackMachineResult evalI64Sub(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i64.sub requires two stack operands.");
    }

    if (!isI64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i64.sub requires two i64 operands.");
    }

    return pushValue(stack, VMValue::makeI64(lhs.asI64() - rhs.asI64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i64.sub result.");
}

static StackMachineResult evalI64Mul(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i64.mul requires two stack operands.");
    }

    if (!isI64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i64.mul requires two i64 operands.");
    }

    return pushValue(stack, VMValue::makeI64(lhs.asI64() * rhs.asI64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i64.mul result.");
}

static StackMachineResult evalI64Div(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "i64.div requires two stack operands.");
    }

    if (!isI64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "i64.div requires two i64 operands.");
    }

    if (rhs.asI64() == 0) {
        return makeError(
            StackMachineStatus::DivideByZero,
            "i64.div attempted division by zero.");
    }

    return pushValue(stack, VMValue::makeI64(lhs.asI64() / rhs.asI64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push i64.div result.");
}

static StackMachineResult evalF32Add(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f32.add requires two stack operands.");
    }

    if (!isF32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f32.add requires two f32 operands.");
    }

    return pushValue(stack, VMValue::makeF32(lhs.asF32() + rhs.asF32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f32.add result.");
}

static StackMachineResult evalF32Sub(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f32.sub requires two stack operands.");
    }

    if (!isF32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f32.sub requires two f32 operands.");
    }

    return pushValue(stack, VMValue::makeF32(lhs.asF32() - rhs.asF32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f32.sub result.");
}

static StackMachineResult evalF32Mul(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f32.mul requires two stack operands.");
    }

    if (!isF32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f32.mul requires two f32 operands.");
    }

    return pushValue(stack, VMValue::makeF32(lhs.asF32() * rhs.asF32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f32.mul result.");
}

static StackMachineResult evalF32Div(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f32.div requires two stack operands.");
    }

    if (!isF32Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f32.div requires two f32 operands.");
    }

    if (rhs.asF32() == 0.0f) {
        return makeError(
            StackMachineStatus::DivideByZero,
            "f32.div attempted division by zero.");
    }

    return pushValue(stack, VMValue::makeF32(lhs.asF32() / rhs.asF32()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f32.div result.");
}

static StackMachineResult evalF64Add(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f64.add requires two stack operands.");
    }

    if (!isF64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f64.add requires two f64 operands.");
    }

    return pushValue(stack, VMValue::makeF64(lhs.asF64() + rhs.asF64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f64.add result.");
}

static StackMachineResult evalF64Sub(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f64.sub requires two stack operands.");
    }

    if (!isF64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f64.sub requires two f64 operands.");
    }

    return pushValue(stack, VMValue::makeF64(lhs.asF64() - rhs.asF64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f64.sub result.");
}

static StackMachineResult evalF64Mul(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f64.mul requires two stack operands.");
    }

    if (!isF64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f64.mul requires two f64 operands.");
    }

    return pushValue(stack, VMValue::makeF64(lhs.asF64() * rhs.asF64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f64.mul result.");
}

static StackMachineResult evalF64Div(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "f64.div requires two stack operands.");
    }

    if (!isF64Binary(lhs, rhs)) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "f64.div requires two f64 operands.");
    }

    if (rhs.asF64() == 0.0) {
        return makeError(
            StackMachineStatus::DivideByZero,
            "f64.div attempted division by zero.");
    }

    return pushValue(stack, VMValue::makeF64(lhs.asF64() / rhs.asF64()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push f64.div result.");
}

static StackMachineResult evalEq(VMStack& stack) {
    VMValue rhs;
    VMValue lhs;

    if (!popValue(stack, rhs) || !popValue(stack, lhs)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "eq requires two stack operands.");
    }

    return pushValue(stack, VMValue::makeBool(lhs.equals(rhs)))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push eq result.");
}

static StackMachineResult evalNot(VMStack& stack) {
    VMValue value;

    if (!popValue(stack, value)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "not requires one stack operand.");
    }

    if (value.getKind() != VMValueKind::Bool) {
        return makeError(
            StackMachineStatus::TypeMismatch,
            "not requires a bool operand.");
    }

    return pushValue(stack, VMValue::makeBool(!value.asBool()))
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push not result.");
}

static StackMachineResult loadConstant(
    const ModuleImage& module_image,
    VMStack& stack,
    std::uint32_t constant_index) {
    if (!module_image.hasModule()) {
        return makeError(
            StackMachineStatus::InvalidState,
            "Current module is not decoded.");
    }

    const auto& entries = module_image.module().constPool().entries();
    if (constant_index >= entries.size()) {
        return makeError(
            StackMachineStatus::InvalidConstantIndex,
            "Constant index is out of range.");
    }

    const auto& entry = entries[constant_index];

    if (!entry.isValid()) {
        return makeError(
            StackMachineStatus::InvalidConstantIndex,
            "Constant pool entry is invalid.");
    }

    VMValue value;

    switch (entry.kind) {
        case vvm::VVMConstantKind::Bool:
            value = VMValue::makeBool(entry.bool_value);
            break;
        case vvm::VVMConstantKind::I8:
            value = VMValue::makeI8(entry.i8_value);
            break;
        case vvm::VVMConstantKind::I16:
            value = VMValue::makeI16(entry.i16_value);
            break;
        case vvm::VVMConstantKind::I32:
            value = VMValue::makeI32(entry.i32_value);
            break;
        case vvm::VVMConstantKind::I64:
            value = VMValue::makeI64(entry.i64_value);
            break;
        case vvm::VVMConstantKind::U8:
            value = VMValue::makeU8(entry.u8_value);
            break;
        case vvm::VVMConstantKind::U16:
            value = VMValue::makeU16(entry.u16_value);
            break;
        case vvm::VVMConstantKind::U32:
            value = VMValue::makeU32(entry.u32_value);
            break;
        case vvm::VVMConstantKind::U64:
            value = VMValue::makeU64(entry.u64_value);
            break;
        case vvm::VVMConstantKind::F32:
            value = VMValue::makeF32(entry.f32_value);
            break;
        case vvm::VVMConstantKind::F64:
            value = VMValue::makeF64(entry.f64_value);
            break;
        case vvm::VVMConstantKind::Null:
            value = VMValue::makeNull();
            break;
        default:
            return makeError(
                StackMachineStatus::Unsupported,
                "Unsupported constant kind for stack-machine load.");
    }

    return pushValue(stack, value)
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push constant value.");
}

static StackMachineResult dupTop(VMStack& stack) {
    VMValue* top = stack.topValue();
    if (top == nullptr) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "dup requires one stack operand.");
    }

    return pushValue(stack, *top)
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to duplicate top stack value.");
}

static StackMachineResult dropTop(VMStack& stack) {
    return stack.popValue() == VMStackStatus::Ok
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackUnderflow, "drop requires one stack operand.");
}

static StackMachineResult dispatchPureStackInstruction(
    const ModuleImage& module_image,
    const vvm::VVMInstruction& instruction,
    VMStack& stack) {
    switch (instruction.opcode) {
        case vvm::VVMOpcode::Const:
            if (!instruction.hasConstantIndex()) {
                return makeError(
                    StackMachineStatus::InvalidInstruction,
                    "const instruction is missing a constant index.");
            }
            return loadConstant(module_image, stack, instruction.constant_index);

        case vvm::VVMOpcode::Dup:
            return dupTop(stack);

        case vvm::VVMOpcode::Drop:
            return dropTop(stack);

        case vvm::VVMOpcode::Eq:
            return evalEq(stack);

        case vvm::VVMOpcode::Not:
            return evalNot(stack);

        case vvm::VVMOpcode::I32Add:
            return evalI32Add(stack);
        case vvm::VVMOpcode::I32Sub:
            return evalI32Sub(stack);
        case vvm::VVMOpcode::I32Mul:
            return evalI32Mul(stack);
        case vvm::VVMOpcode::I32Div:
            return evalI32Div(stack);

        case vvm::VVMOpcode::I64Add:
            return evalI64Add(stack);
        case vvm::VVMOpcode::I64Sub:
            return evalI64Sub(stack);
        case vvm::VVMOpcode::I64Mul:
            return evalI64Mul(stack);
        case vvm::VVMOpcode::I64Div:
            return evalI64Div(stack);

        case vvm::VVMOpcode::F32Add:
            return evalF32Add(stack);
        case vvm::VVMOpcode::F32Sub:
            return evalF32Sub(stack);
        case vvm::VVMOpcode::F32Mul:
            return evalF32Mul(stack);
        case vvm::VVMOpcode::F32Div:
            return evalF32Div(stack);

        case vvm::VVMOpcode::F64Add:
            return evalF64Add(stack);
        case vvm::VVMOpcode::F64Sub:
            return evalF64Sub(stack);
        case vvm::VVMOpcode::F64Mul:
            return evalF64Mul(stack);
        case vvm::VVMOpcode::F64Div:
            return evalF64Div(stack);

        default:
            return makeError(
                StackMachineStatus::Unsupported,
                "Instruction is not handled by the pure stack-machine executor.");
    }
}

} /* namespace */

/* ========================================================================= */
/* File-local entry points used by exec pipeline                             */
/* ========================================================================= */

/*
 * No public StackMachine.h exists yet in the current tree. These file-local
 * entry points provide the stack/value semantics layer for future integration
 * by Dispatcher.cpp and CallEngine.cpp.
 */

StackMachineResult vmExecuteStackInstruction(
    VMContext& context,
    VMThread& thread,
    const vvm::VVMInstruction& instruction) {
    VMStack* stack = requireStack(thread);
    if (stack == nullptr) {
        return makeError(
            StackMachineStatus::StackMissing,
            "VM thread does not have an attached value stack.");
    }

    const ModuleImage* module_image = getCurrentModule(context, thread);
    if (module_image == nullptr) {
        return makeError(
            StackMachineStatus::InvalidState,
            "Current module could not be resolved for stack execution.");
    }

    if (!instruction.isValidOpcode()) {
        return makeError(
            StackMachineStatus::InvalidInstruction,
            "Instruction opcode is invalid.");
    }

    return dispatchPureStackInstruction(*module_image, instruction, *stack);
}

StackMachineResult vmPeekStackTop(
    VMThread& thread,
    VMValue& out_value) {
    VMStack* stack = requireStack(thread);
    if (stack == nullptr) {
        return makeError(
            StackMachineStatus::StackMissing,
            "VM thread does not have an attached value stack.");
    }

    VMValue* top = stack->topValue();
    if (top == nullptr) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "VM value stack is empty.");
    }

    out_value = *top;
    return StackMachineResult();
}

StackMachineResult vmPushStackValue(
    VMThread& thread,
    const VMValue& value) {
    VMStack* stack = requireStack(thread);
    if (stack == nullptr) {
        return makeError(
            StackMachineStatus::StackMissing,
            "VM thread does not have an attached value stack.");
    }

    return stack->pushValue(value) == VMStackStatus::Ok
        ? StackMachineResult()
        : makeError(StackMachineStatus::StackOverflow, "Failed to push value to VM stack.");
}

StackMachineResult vmPopStackValue(
    VMThread& thread,
    VMValue& out_value) {
    VMStack* stack = requireStack(thread);
    if (stack == nullptr) {
        return makeError(
            StackMachineStatus::StackMissing,
            "VM thread does not have an attached value stack.");
    }

    if (!popValue(*stack, out_value)) {
        return makeError(
            StackMachineStatus::StackUnderflow,
            "Failed to pop value from VM stack.");
    }

    return StackMachineResult();
}

const char* vmStackMachineStatusString(StackMachineStatus status) noexcept {
    switch (status) {
        case StackMachineStatus::Ok:
            return "ok";
        case StackMachineStatus::InvalidArgument:
            return "invalid-argument";
        case StackMachineStatus::InvalidState:
            return "invalid-state";
        case StackMachineStatus::StackMissing:
            return "stack-missing";
        case StackMachineStatus::StackUnderflow:
            return "stack-underflow";
        case StackMachineStatus::StackOverflow:
            return "stack-overflow";
        case StackMachineStatus::InvalidInstruction:
            return "invalid-instruction";
        case StackMachineStatus::InvalidConstantIndex:
            return "invalid-constant-index";
        case StackMachineStatus::TypeMismatch:
            return "type-mismatch";
        case StackMachineStatus::DivideByZero:
            return "divide-by-zero";
        case StackMachineStatus::Unsupported:
            return "unsupported";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */