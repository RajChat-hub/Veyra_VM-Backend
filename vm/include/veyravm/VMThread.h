#ifndef VEYRAVM_VMTHREAD_H
#define VEYRAVM_VMTHREAD_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyravm/VMFrame.h"
#include "veyravm/VMValue.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

class VMContext;
class VMStack;

enum class VMThreadStatus : std::uint8_t {
    New = 0,
    Ready,
    Running,
    Suspended,
    Completed,
    Failed
};

enum class VMThreadSignal : std::uint8_t {
    None = 0,
    Yield,
    Pause,
    Terminate,
    Trap
};

struct VMThreadStats {
    std::size_t executed_instructions;
    std::size_t call_count;
    std::size_t trap_count;
    std::size_t yield_count;
    std::size_t last_exit_code;

    VMThreadStats() noexcept
        : executed_instructions(0),
          call_count(0),
          trap_count(0),
          yield_count(0),
          last_exit_code(0) {}
};

class VMThread {
public:
    VMThread() noexcept;
    explicit VMThread(std::uint32_t thread_id) noexcept;

    const std::string& getName() const noexcept;
    void setName(const std::string& name);
    void setName(std::string&& name);

    std::uint32_t getThreadId() const noexcept;
    void setThreadId(std::uint32_t thread_id) noexcept;

    VMThreadStatus getStatus() const noexcept;
    void setStatus(VMThreadStatus status) noexcept;

    VMThreadSignal getPendingSignal() const noexcept;
    void setPendingSignal(VMThreadSignal signal) noexcept;
    void clearPendingSignal() noexcept;

    VMContext* getContext() noexcept;
    const VMContext* getContext() const noexcept;
    void setContext(VMContext* context) noexcept;

    VMStack* getStack() noexcept;
    const VMStack* getStack() const noexcept;
    void setStack(VMStack* stack) noexcept;

    std::uint32_t getCurrentModuleId() const noexcept;
    void setCurrentModuleId(std::uint32_t module_id) noexcept;

    std::uint32_t getCurrentFunctionIndex() const noexcept;
    void setCurrentFunctionIndex(std::uint32_t function_index) noexcept;

    std::size_t getInstructionPointer() const noexcept;
    void setInstructionPointer(std::size_t instruction_pointer) noexcept;

    std::size_t getLastTrapCode() const noexcept;
    void setLastTrapCode(std::size_t trap_code) noexcept;

    std::size_t getExitCode() const noexcept;
    void setExitCode(std::size_t exit_code) noexcept;

    const VMThreadStats& getStats() const noexcept;
    void resetStats() noexcept;

    std::vector<VMValue>& tlsValues() noexcept;
    const std::vector<VMValue>& tlsValues() const noexcept;

    std::size_t pushTLSValue(const VMValue& value);
    std::size_t pushTLSValue(VMValue&& value);
    VMValue* getTLSValue(std::size_t index) noexcept;
    const VMValue* getTLSValue(std::size_t index) const noexcept;
    void clearTLSValues() noexcept;

    bool isRunnable() const noexcept;
    bool isFinished() const noexcept;
    bool hasPendingSignal() const noexcept;

    void noteInstructionExecuted(std::size_t count = 1u) noexcept;
    void noteCall() noexcept;
    void noteTrap() noexcept;
    void noteYield() noexcept;

    bool isWellFormed() const noexcept;

private:
    std::string name_;
    std::uint32_t thread_id_;
    VMThreadStatus status_;
    VMThreadSignal pending_signal_;

    VMContext* context_;
    VMStack* stack_;

    std::uint32_t current_module_id_;
    std::uint32_t current_function_index_;
    std::size_t instruction_pointer_;
    std::size_t last_trap_code_;
    std::size_t exit_code_;

    VMThreadStats stats_;
    std::vector<VMValue> tls_values_;
};

constexpr bool isValidThreadStatus(VMThreadStatus status) noexcept {
    switch (status) {
        case VMThreadStatus::New:
        case VMThreadStatus::Ready:
        case VMThreadStatus::Running:
        case VMThreadStatus::Suspended:
        case VMThreadStatus::Completed:
        case VMThreadStatus::Failed:
            return true;
        default:
            return false;
    }
}

constexpr bool isValidThreadSignal(VMThreadSignal signal) noexcept {
    switch (signal) {
        case VMThreadSignal::None:
        case VMThreadSignal::Yield:
        case VMThreadSignal::Pause:
        case VMThreadSignal::Terminate:
        case VMThreadSignal::Trap:
            return true;
        default:
            return false;
    }
}

const char* toString(VMThreadStatus status) noexcept;
const char* toString(VMThreadSignal signal) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VMTHREAD_H */