#ifndef VEYRAVM_INTERPRETER_H
#define VEYRAVM_INTERPRETER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/Dispatcher.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vm {

class VMContext;
class VMThread;

enum class InterpreterStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    NotInitialized,
    ThreadNotRunnable,
    DispatchFailure,
    Trap,
    Halted,
    Terminated
};

enum class InterpreterRunMode : std::uint8_t {
    SingleStep = 0,
    UntilYield,
    UntilHalt,
    UntilTrap
};

struct InterpreterOptions {
    InterpreterRunMode run_mode;
    std::size_t max_steps_per_run;
    bool fail_on_dispatch_trap;
    bool update_thread_status;
    bool count_steps;
    bool stop_on_signal;

    DispatchOptions dispatch;

    InterpreterOptions() noexcept
        : run_mode(InterpreterRunMode::UntilHalt),
          max_steps_per_run(0),
          fail_on_dispatch_trap(true),
          update_thread_status(true),
          count_steps(true),
          stop_on_signal(true),
          dispatch() {}
};

struct InterpreterResult {
    InterpreterStatus status;
    std::string message;

    std::size_t steps_executed;
    std::size_t last_ip;
    DispatchResult last_dispatch;

    InterpreterResult() noexcept
        : status(InterpreterStatus::Ok),
          message(),
          steps_executed(0),
          last_ip(0),
          last_dispatch() {}

    bool ok() const noexcept {
        return status == InterpreterStatus::Ok;
    }
};

class Interpreter {
public:
    Interpreter();
    explicit Interpreter(InterpreterOptions options) noexcept;

    const InterpreterOptions& getOptions() const noexcept;
    void setOptions(const InterpreterOptions& options) noexcept;

    VMContext* getContext() noexcept;
    const VMContext* getContext() const noexcept;
    void setContext(VMContext* context) noexcept;

    Dispatcher& dispatcher() noexcept;
    const Dispatcher& dispatcher() const noexcept;
    void setDispatcher(const Dispatcher& dispatcher) noexcept;

    InterpreterResult step(VMThread& thread);
    InterpreterResult run(VMThread& thread);

    static InterpreterResult run(
        VMContext& context,
        VMThread& thread,
        const InterpreterOptions& options = InterpreterOptions());

    static InterpreterResult step(
        VMContext& context,
        VMThread& thread,
        const InterpreterOptions& options = InterpreterOptions());

private:
    InterpreterOptions options_;
    VMContext* context_;
    Dispatcher dispatcher_;

    static InterpreterResult makeError(
        InterpreterStatus status,
        const std::string& message) noexcept;

    static bool shouldStopAfterDispatch(
        const InterpreterOptions& options,
        const VMThread& thread,
        const DispatchResult& dispatch_result,
        std::size_t steps_executed) noexcept;

    static InterpreterStatus mapDispatchStatus(
        DispatchStatus status,
        bool fail_on_dispatch_trap) noexcept;
};

constexpr bool isValidInterpreterStatus(InterpreterStatus status) noexcept {
    switch (status) {
        case InterpreterStatus::Ok:
        case InterpreterStatus::InvalidArgument:
        case InterpreterStatus::InvalidState:
        case InterpreterStatus::NotInitialized:
        case InterpreterStatus::ThreadNotRunnable:
        case InterpreterStatus::DispatchFailure:
        case InterpreterStatus::Trap:
        case InterpreterStatus::Halted:
        case InterpreterStatus::Terminated:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidInterpreterRunMode(InterpreterRunMode mode) noexcept {
    switch (mode) {
        case InterpreterRunMode::SingleStep:
        case InterpreterRunMode::UntilYield:
        case InterpreterRunMode::UntilHalt:
        case InterpreterRunMode::UntilTrap:
            return true;
        default:
            return false;
    }
}

const char* toString(InterpreterStatus status) noexcept;
const char* toString(InterpreterRunMode mode) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_INTERPRETER_H */