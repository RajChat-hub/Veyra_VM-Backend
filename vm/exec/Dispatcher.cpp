#include "veyravm/Dispatcher.h"

#include "veyravm/ModuleImage.h"
#include "veyravm/ModuleLoader.h"
#include "veyravm/VMContext.h"
#include "veyravm/VMFrame.h"
#include "veyravm/VMStack.h"

#include "veyra/VVM/VVMModule.h"
#include "veyra/VVM/VVMFunction.h"
#include "veyra/VVM/VVMBlock.h"
#include "veyra/VVM/VVMInstruction.h"
#include "veyra/VVM/VVMOpcode.h"

namespace veyra {
namespace vm {

Dispatcher::Dispatcher()
    : options_(),
      context_(nullptr) {}

Dispatcher::Dispatcher(DispatchOptions options) noexcept
    : options_(options),
      context_(nullptr) {}

const DispatchOptions& Dispatcher::getOptions() const noexcept {
    return options_;
}

void Dispatcher::setOptions(const DispatchOptions& options) noexcept {
    options_ = options;
}

VMContext* Dispatcher::getContext() noexcept {
    return context_;
}

const VMContext* Dispatcher::getContext() const noexcept {
    return context_;
}

void Dispatcher::setContext(VMContext* context) noexcept {
    context_ = context;
}

DispatchResult Dispatcher::dispatchNext(VMThread& thread) const {
    if (context_ == nullptr) {
        return makeError(
            DispatchStatus::InvalidState,
            DispatchAction::None,
            "Dispatcher has no VM context.");
    }

    return Dispatcher::dispatchNext(*context_, thread, options_);
}

DispatchResult Dispatcher::dispatchNext(
    VMContext& context,
    VMThread& thread,
    const DispatchOptions& options) {
    if (options.check_thread_state && !thread.isRunnable()) {
        return makeError(
            DispatchStatus::ThreadNotRunnable,
            DispatchAction::None,
            "VM thread is not runnable.");
    }

    const VMFrame* frame = resolveCurrentFrame(thread);
    if (frame == nullptr) {
        return makeError(
            DispatchStatus::NoFrame,
            DispatchAction::None,
            "No active VM frame found.");
    }

    const ModuleImage* module_image = resolveCurrentModule(context, thread);
    if (module_image == nullptr) {
        return makeError(
            DispatchStatus::NoModule,
            DispatchAction::None,
            "No current module could be resolved.");
    }

    return performDispatch(context, thread, *module_image, *frame, options);
}

DispatchResult Dispatcher::makeError(
    DispatchStatus status,
    DispatchAction action,
    const std::string& message) noexcept {
    DispatchResult result;
    result.status = status;
    result.action = action;
    result.message = message;
    return result;
}

const ModuleImage* Dispatcher::resolveCurrentModule(
    const VMContext& context,
    const VMThread& thread) noexcept {
    const ModuleLoader* loader = context.getModuleLoader();
    if (loader == nullptr) {
        return nullptr;
    }

    return loader->getModule(thread.getCurrentModuleId());
}

const VMFrame* Dispatcher::resolveCurrentFrame(
    const VMThread& thread) noexcept {
    const VMStack* stack = thread.getStack();
    if (stack == nullptr) {
        return nullptr;
    }

    return stack->topFrame();
}

DispatchResult Dispatcher::performDispatch(
    VMContext& context,
    VMThread& thread,
    const ModuleImage& module_image,
    const VMFrame& frame,
    const DispatchOptions& options) {
    DispatchResult result;
    result.previous_ip = thread.getInstructionPointer();

    if (!module_image.hasModule()) {
        return makeError(
            DispatchStatus::NoModule,
            DispatchAction::None,
            "Resolved module image does not contain a decoded VVM module.");
    }

    const auto& module = module_image.module();

    if (frame.function_index >= module.functions().size()) {
        return makeError(
            DispatchStatus::InvalidState,
            DispatchAction::None,
            "Current frame function index is out of range.");
    }

    const auto& function = module.functions()[frame.function_index];

    if (frame.block_index >= function.blocks().size()) {
        return makeError(
            DispatchStatus::InvalidState,
            DispatchAction::None,
            "Current frame block index is out of range.");
    }

    const auto& block = function.blocks()[frame.block_index];
    const auto& instructions = block.instructions();

    const std::size_t ip = thread.getInstructionPointer();

    if (options.check_instruction_bounds && ip >= instructions.size()) {
        return makeError(
            DispatchStatus::NoInstruction,
            DispatchAction::None,
            "Instruction pointer is out of range for the current block.");
    }

    if (instructions.empty()) {
        return makeError(
            DispatchStatus::NoInstruction,
            DispatchAction::None,
            "Current block contains no instructions.");
    }

    const auto& instruction = instructions[ip];
    result.opcode_raw = static_cast<std::size_t>(instruction.opcode);

    if (!instruction.isValidOpcode()) {
        return makeError(
            DispatchStatus::UnsupportedOpcode,
            DispatchAction::Trap,
            "Encountered invalid or unsupported opcode.");
    }

    /*
     * Minimal robust dispatcher behavior:
     * - structurally recognizes control-flow classes
     * - advances IP for normal instructions
     * - updates thread bookkeeping
     * - leaves detailed execution semantics for Interpreter / StackMachine /
     *   CallEngine layers that may be added later.
     */

    if (instruction.isReturnLike()) {
        result.status = DispatchStatus::Halted;
        result.action = DispatchAction::Return;
        result.next_ip = ip;
        thread.setStatus(VMThreadStatus::Completed);
        thread.setExitCode(0);
        context.setLastExitCode(0);
        return result;
    }

    if (instruction.isBranchLike()) {
        if (!instruction.hasBlockIndex()) {
            return trapResult(
                1u,
                "Branch instruction does not provide a valid target block.");
        }

        result.status = DispatchStatus::Ok;
        result.action = DispatchAction::Branch;
        result.next_ip = 0u;

        if (options.update_thread_ip) {
            thread.setInstructionPointer(0u);
        }

        if (options.collect_opcode_statistics) {
            thread.noteInstructionExecuted();
            context.noteInstructionExecuted();
        }

        return result;
    }

    if (instruction.isCallLike()) {
        result.status = DispatchStatus::Ok;
        result.action = DispatchAction::Call;
        result.next_ip = ip + 1u;

        if (options.update_thread_ip) {
            thread.setInstructionPointer(ip + 1u);
        }

        thread.noteCall();

        if (options.collect_opcode_statistics) {
            thread.noteInstructionExecuted();
            context.noteInstructionExecuted();
        }

        return result;
    }

    if (instruction.isTrapLike()) {
        DispatchResult trap = trapResult(
            instruction.hasImmediate() ? static_cast<std::size_t>(instruction.immediate) : 0u,
            "Trap instruction executed.");

        thread.setLastTrapCode(trap.trap_code);
        thread.setPendingSignal(VMThreadSignal::Trap);
        thread.noteTrap();
        context.noteTrap();

        if (options.stop_on_trap) {
            thread.setStatus(VMThreadStatus::Failed);
            return trap;
        }

        result.status = DispatchStatus::Ok;
        result.action = DispatchAction::Continue;
        result.message.clear();
        result.next_ip = ip + 1u;

        if (options.update_thread_ip) {
            thread.setInstructionPointer(ip + 1u);
        }

        if (options.collect_opcode_statistics) {
            thread.noteInstructionExecuted();
            context.noteInstructionExecuted();
        }

        return result;
    }

    if (instruction.isHaltLike()) {
        result.status = DispatchStatus::Halted;
        result.action = DispatchAction::Halt;
        result.next_ip = ip;
        thread.setStatus(VMThreadStatus::Completed);
        thread.setExitCode(0);
        context.setLastExitCode(0);
        return result;
    }

    result.status = DispatchStatus::Ok;
    result.action = DispatchAction::Continue;
    result.next_ip = ip + 1u;

    if (options.update_thread_ip) {
        thread.setInstructionPointer(ip + 1u);
    }

    if (options.collect_opcode_statistics) {
        thread.noteInstructionExecuted();
        context.noteInstructionExecuted();
    }

    return result;
}

DispatchResult Dispatcher::trapResult(
    std::size_t trap_code,
    const std::string& message) noexcept {
    DispatchResult result;
    result.status = DispatchStatus::Trap;
    result.action = DispatchAction::Trap;
    result.message = message;
    result.trap_code = trap_code;
    return result;
}

const char* toString(DispatchStatus status) noexcept {
    switch (status) {
        case DispatchStatus::Ok:
            return "ok";
        case DispatchStatus::InvalidArgument:
            return "invalid-argument";
        case DispatchStatus::InvalidState:
            return "invalid-state";
        case DispatchStatus::ThreadNotRunnable:
            return "thread-not-runnable";
        case DispatchStatus::NoFrame:
            return "no-frame";
        case DispatchStatus::NoModule:
            return "no-module";
        case DispatchStatus::NoInstruction:
            return "no-instruction";
        case DispatchStatus::UnsupportedOpcode:
            return "unsupported-opcode";
        case DispatchStatus::Trap:
            return "trap";
        case DispatchStatus::Halted:
            return "halted";
        case DispatchStatus::Failed:
            return "failed";
        default:
            return "unknown";
    }
}

const char* toString(DispatchAction action) noexcept {
    switch (action) {
        case DispatchAction::None:
            return "none";
        case DispatchAction::Continue:
            return "continue";
        case DispatchAction::Branch:
            return "branch";
        case DispatchAction::Call:
            return "call";
        case DispatchAction::Return:
            return "return";
        case DispatchAction::Yield:
            return "yield";
        case DispatchAction::Halt:
            return "halt";
        case DispatchAction::Trap:
            return "trap";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */