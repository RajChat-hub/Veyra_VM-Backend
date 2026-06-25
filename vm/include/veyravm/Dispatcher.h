#ifndef VEYRAVM_DISPATCHER_H
#define VEYRAVM_DISPATCHER_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/VMThread.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace vm {

class VMContext;
class ModuleImage;
class VMFrame;
class VMValue;

enum class DispatchStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    ThreadNotRunnable,
    NoFrame,
    NoModule,
    NoInstruction,
    UnsupportedOpcode,
    Trap,
    Halted,
    Failed
};

enum class DispatchAction : std::uint8_t {
    None = 0,
    Continue,
    Branch,
    Call,
    Return,
    Yield,
    Halt,
    Trap
};

struct DispatchResult {
    DispatchStatus status;
    DispatchAction action;
    std::string message;

    std::size_t previous_ip;
    std::size_t next_ip;
    std::size_t opcode_raw;
    std::size_t trap_code;

    DispatchResult() noexcept
        : status(DispatchStatus::Ok),
          action(DispatchAction::None),
          message(),
          previous_ip(0),
          next_ip(0),
          opcode_raw(0),
          trap_code(0) {}

    bool ok() const noexcept {
        return status == DispatchStatus::Ok;
    }
};

struct DispatchOptions {
    bool check_thread_state;
    bool check_instruction_bounds;
    bool resolve_module_per_step;
    bool update_thread_ip;
    bool collect_opcode_statistics;
    bool stop_on_trap;

    DispatchOptions() noexcept
        : check_thread_state(true),
          check_instruction_bounds(true),
          resolve_module_per_step(true),
          update_thread_ip(true),
          collect_opcode_statistics(false),
          stop_on_trap(true) {}
};

class Dispatcher {
public:
    Dispatcher();
    explicit Dispatcher(DispatchOptions options) noexcept;

    const DispatchOptions& getOptions() const noexcept;
    void setOptions(const DispatchOptions& options) noexcept;

    VMContext* getContext() noexcept;
    const VMContext* getContext() const noexcept;
    void setContext(VMContext* context) noexcept;

    DispatchResult dispatchNext(VMThread& thread) const;

    static DispatchResult dispatchNext(
        VMContext& context,
        VMThread& thread,
        const DispatchOptions& options = DispatchOptions());

private:
    DispatchOptions options_;
    VMContext* context_;

    static DispatchResult makeError(
        DispatchStatus status,
        DispatchAction action,
        const std::string& message) noexcept;

    static const ModuleImage* resolveCurrentModule(
        const VMContext& context,
        const VMThread& thread) noexcept;

    static const VMFrame* resolveCurrentFrame(
        const VMThread& thread) noexcept;

    static DispatchResult performDispatch(
        VMContext& context,
        VMThread& thread,
        const ModuleImage& module_image,
        const VMFrame& frame,
        const DispatchOptions& options);

    static DispatchResult trapResult(
        std::size_t trap_code,
        const std::string& message) noexcept;
};

constexpr bool isValidDispatchStatus(DispatchStatus status) noexcept {
    switch (status) {
        case DispatchStatus::Ok:
        case DispatchStatus::InvalidArgument:
        case DispatchStatus::InvalidState:
        case DispatchStatus::ThreadNotRunnable:
        case DispatchStatus::NoFrame:
        case DispatchStatus::NoModule:
        case DispatchStatus::NoInstruction:
        case DispatchStatus::UnsupportedOpcode:
        case DispatchStatus::Trap:
        case DispatchStatus::Halted:
        case DispatchStatus::Failed:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidDispatchAction(DispatchAction action) noexcept {
    switch (action) {
        case DispatchAction::None:
        case DispatchAction::Continue:
        case DispatchAction::Branch:
        case DispatchAction::Call:
        case DispatchAction::Return:
        case DispatchAction::Yield:
        case DispatchAction::Halt:
        case DispatchAction::Trap:
            return true;
        default:
            return false;
    }
}

const char* toString(DispatchStatus status) noexcept;
const char* toString(DispatchAction action) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_DISPATCHER_H */