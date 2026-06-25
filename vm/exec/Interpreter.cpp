#include "veyravm/Interpreter.h"

#include "veyravm/VMContext.h"
#include "veyravm/VMThread.h"

namespace veyra {
namespace vm {

/* ========================================================================= */
/* Interpreter                                                               */
/* ========================================================================= */

Interpreter::Interpreter()
    : options_(),
      context_(nullptr),
      dispatcher_() {}

Interpreter::Interpreter(InterpreterOptions options) noexcept
    : options_(options),
      context_(nullptr),
      dispatcher_(options.dispatch) {}

const InterpreterOptions& Interpreter::getOptions() const noexcept {
    return options_;
}

void Interpreter::setOptions(const InterpreterOptions& options) noexcept {
    options_ = options;
    dispatcher_.setOptions(options.dispatch);
}

VMContext* Interpreter::getContext() noexcept {
    return context_;
}

const VMContext* Interpreter::getContext() const noexcept {
    return context_;
}

void Interpreter::setContext(VMContext* context) noexcept {
    context_ = context;
    dispatcher_.setContext(context);
}

Dispatcher& Interpreter::dispatcher() noexcept {
    return dispatcher_;
}

const Dispatcher& Interpreter::dispatcher() const noexcept {
    return dispatcher_;
}

void Interpreter::setDispatcher(const Dispatcher& dispatcher) noexcept {
    dispatcher_ = dispatcher;
    dispatcher_.setContext(context_);
}

InterpreterResult Interpreter::step(VMThread& thread) {
    if (context_ == nullptr) {
        return makeError(
            InterpreterStatus::NotInitialized,
            "Interpreter has no VM context.");
    }

    InterpreterOptions step_options = options_;
    step_options.run_mode = InterpreterRunMode::SingleStep;
    return Interpreter::step(*context_, thread, step_options);
}

InterpreterResult Interpreter::run(VMThread& thread) {
    if (context_ == nullptr) {
        return makeError(
            InterpreterStatus::NotInitialized,
            "Interpreter has no VM context.");
    }

    return Interpreter::run(*context_, thread, options_);
}

InterpreterResult Interpreter::run(
    VMContext& context,
    VMThread& thread,
    const InterpreterOptions& options) {
    if (!context.isInitialized()) {
        return makeError(
            InterpreterStatus::NotInitialized,
            "VM context is not initialized.");
    }

    if (!thread.isWellFormed()) {
        return makeError(
            InterpreterStatus::InvalidArgument,
            "VM thread is not well formed.");
    }

    if (!thread.isRunnable()) {
        return makeError(
            InterpreterStatus::ThreadNotRunnable,
            "VM thread is not runnable.");
    }

    Dispatcher dispatcher(options.dispatch);
    dispatcher.setContext(&context);

    InterpreterResult result;
    result.status = InterpreterStatus::Ok;
    result.last_ip = thread.getInstructionPointer();

    if (options.update_thread_status &&
        thread.getStatus() == VMThreadStatus::Ready) {
        thread.setStatus(VMThreadStatus::Running);
    }

    std::size_t steps_executed = 0u;

    while (true) {
        DispatchResult dispatch_result = dispatcher.dispatchNext(thread);

        result.last_dispatch = dispatch_result;
        result.last_ip = dispatch_result.previous_ip;
        result.message = dispatch_result.message;

        if (options.count_steps &&
            dispatch_result.status != DispatchStatus::InvalidArgument &&
            dispatch_result.status != DispatchStatus::InvalidState &&
            dispatch_result.status != DispatchStatus::NoFrame &&
            dispatch_result.status != DispatchStatus::NoModule &&
            dispatch_result.status != DispatchStatus::NoInstruction) {
            ++steps_executed;
        }

        result.steps_executed = steps_executed;

        const InterpreterStatus mapped =
            mapDispatchStatus(dispatch_result.status, options.fail_on_dispatch_trap);

        if (mapped != InterpreterStatus::Ok) {
            result.status = mapped;

            if (options.update_thread_status) {
                switch (mapped) {
                    case InterpreterStatus::Trap:
                    case InterpreterStatus::DispatchFailure:
                    case InterpreterStatus::InvalidState:
                        thread.setStatus(VMThreadStatus::Failed);
                        break;

                    case InterpreterStatus::Halted:
                    case InterpreterStatus::Terminated:
                        thread.setStatus(VMThreadStatus::Completed);
                        break;

                    default:
                        break;
                }
            }

            return result;
        }

        if (shouldStopAfterDispatch(options, thread, dispatch_result, steps_executed)) {
            result.status = InterpreterStatus::Ok;

            if (options.update_thread_status &&
                thread.getStatus() == VMThreadStatus::Running &&
                options.run_mode == InterpreterRunMode::UntilYield &&
                dispatch_result.action == DispatchAction::Yield) {
                thread.setStatus(VMThreadStatus::Suspended);
            }

            return result;
        }
    }
}

InterpreterResult Interpreter::step(
    VMContext& context,
    VMThread& thread,
    const InterpreterOptions& options) {
    InterpreterOptions step_options = options;
    step_options.run_mode = InterpreterRunMode::SingleStep;
    if (step_options.max_steps_per_run == 0u) {
        step_options.max_steps_per_run = 1u;
    }
    return run(context, thread, step_options);
}

InterpreterResult Interpreter::makeError(
    InterpreterStatus status,
    const std::string& message) noexcept {
    InterpreterResult result;
    result.status = status;
    result.message = message;
    result.steps_executed = 0u;
    result.last_ip = 0u;
    return result;
}

bool Interpreter::shouldStopAfterDispatch(
    const InterpreterOptions& options,
    const VMThread& thread,
    const DispatchResult& dispatch_result,
    std::size_t steps_executed) noexcept {
    if (options.max_steps_per_run != 0u &&
        steps_executed >= options.max_steps_per_run) {
        return true;
    }

    if (options.stop_on_signal && thread.hasPendingSignal()) {
        return true;
    }

    switch (options.run_mode) {
        case InterpreterRunMode::SingleStep:
            return true;

        case InterpreterRunMode::UntilYield:
            return dispatch_result.action == DispatchAction::Yield;

        case InterpreterRunMode::UntilHalt:
            return dispatch_result.status == DispatchStatus::Halted ||
                   dispatch_result.action == DispatchAction::Halt ||
                   dispatch_result.action == DispatchAction::Return;

        case InterpreterRunMode::UntilTrap:
            return dispatch_result.status == DispatchStatus::Trap ||
                   dispatch_result.action == DispatchAction::Trap;

        default:
            return true;
    }
}

InterpreterStatus Interpreter::mapDispatchStatus(
    DispatchStatus status,
    bool fail_on_dispatch_trap) noexcept {
    switch (status) {
        case DispatchStatus::Ok:
            return InterpreterStatus::Ok;

        case DispatchStatus::Trap:
            return fail_on_dispatch_trap
                ? InterpreterStatus::Trap
                : InterpreterStatus::Ok;

        case DispatchStatus::Halted:
            return InterpreterStatus::Halted;

        case DispatchStatus::ThreadNotRunnable:
            return InterpreterStatus::ThreadNotRunnable;

        case DispatchStatus::InvalidArgument:
            return InterpreterStatus::InvalidArgument;

        case DispatchStatus::InvalidState:
        case DispatchStatus::NoFrame:
        case DispatchStatus::NoModule:
        case DispatchStatus::NoInstruction:
            return InterpreterStatus::InvalidState;

        case DispatchStatus::UnsupportedOpcode:
        case DispatchStatus::Failed:
            return InterpreterStatus::DispatchFailure;

        default:
            return InterpreterStatus::DispatchFailure;
    }
}

const char* toString(InterpreterStatus status) noexcept {
    switch (status) {
        case InterpreterStatus::Ok:
            return "ok";
        case InterpreterStatus::InvalidArgument:
            return "invalid-argument";
        case InterpreterStatus::InvalidState:
            return "invalid-state";
        case InterpreterStatus::NotInitialized:
            return "not-initialized";
        case InterpreterStatus::ThreadNotRunnable:
            return "thread-not-runnable";
        case InterpreterStatus::DispatchFailure:
            return "dispatch-failure";
        case InterpreterStatus::Trap:
            return "trap";
        case InterpreterStatus::Halted:
            return "halted";
        case InterpreterStatus::Terminated:
            return "terminated";
        default:
            return "unknown";
    }
}

const char* toString(InterpreterRunMode mode) noexcept {
    switch (mode) {
        case InterpreterRunMode::SingleStep:
            return "single-step";
        case InterpreterRunMode::UntilYield:
            return "until-yield";
        case InterpreterRunMode::UntilHalt:
            return "until-halt";
        case InterpreterRunMode::UntilTrap:
            return "until-trap";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */