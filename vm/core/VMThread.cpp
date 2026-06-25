#include "veyravm/VMThread.h"

#include <utility>

namespace veyra {
namespace vm {

/* ========================================================================= */
/* VMThread                                                                  */
/* ========================================================================= */

VMThread::VMThread() noexcept
    : name_(),
      thread_id_(0),
      status_(VMThreadStatus::New),
      pending_signal_(VMThreadSignal::None),
      context_(nullptr),
      stack_(nullptr),
      current_module_id_(0),
      current_function_index_(0),
      instruction_pointer_(0),
      last_trap_code_(0),
      exit_code_(0),
      stats_(),
      tls_values_() {}

VMThread::VMThread(std::uint32_t thread_id) noexcept
    : name_(),
      thread_id_(thread_id),
      status_(VMThreadStatus::New),
      pending_signal_(VMThreadSignal::None),
      context_(nullptr),
      stack_(nullptr),
      current_module_id_(0),
      current_function_index_(0),
      instruction_pointer_(0),
      last_trap_code_(0),
      exit_code_(0),
      stats_(),
      tls_values_() {}

const std::string& VMThread::getName() const noexcept {
    return name_;
}

void VMThread::setName(const std::string& name) {
    name_ = name;
}

void VMThread::setName(std::string&& name) {
    name_ = std::move(name);
}

std::uint32_t VMThread::getThreadId() const noexcept {
    return thread_id_;
}

void VMThread::setThreadId(std::uint32_t thread_id) noexcept {
    thread_id_ = thread_id;
}

VMThreadStatus VMThread::getStatus() const noexcept {
    return status_;
}

void VMThread::setStatus(VMThreadStatus status) noexcept {
    status_ = status;
}

VMThreadSignal VMThread::getPendingSignal() const noexcept {
    return pending_signal_;
}

void VMThread::setPendingSignal(VMThreadSignal signal) noexcept {
    pending_signal_ = signal;
}

void VMThread::clearPendingSignal() noexcept {
    pending_signal_ = VMThreadSignal::None;
}

VMContext* VMThread::getContext() noexcept {
    return context_;
}

const VMContext* VMThread::getContext() const noexcept {
    return context_;
}

void VMThread::setContext(VMContext* context) noexcept {
    context_ = context;
}

VMStack* VMThread::getStack() noexcept {
    return stack_;
}

const VMStack* VMThread::getStack() const noexcept {
    return stack_;
}

void VMThread::setStack(VMStack* stack) noexcept {
    stack_ = stack;
}

std::uint32_t VMThread::getCurrentModuleId() const noexcept {
    return current_module_id_;
}

void VMThread::setCurrentModuleId(std::uint32_t module_id) noexcept {
    current_module_id_ = module_id;
}

std::uint32_t VMThread::getCurrentFunctionIndex() const noexcept {
    return current_function_index_;
}

void VMThread::setCurrentFunctionIndex(std::uint32_t function_index) noexcept {
    current_function_index_ = function_index;
}

std::size_t VMThread::getInstructionPointer() const noexcept {
    return instruction_pointer_;
}

void VMThread::setInstructionPointer(std::size_t instruction_pointer) noexcept {
    instruction_pointer_ = instruction_pointer;
}

std::size_t VMThread::getLastTrapCode() const noexcept {
    return last_trap_code_;
}

void VMThread::setLastTrapCode(std::size_t trap_code) noexcept {
    last_trap_code_ = trap_code;
}

std::size_t VMThread::getExitCode() const noexcept {
    return exit_code_;
}

void VMThread::setExitCode(std::size_t exit_code) noexcept {
    exit_code_ = exit_code;
    stats_.last_exit_code = exit_code;
}

const VMThreadStats& VMThread::getStats() const noexcept {
    return stats_;
}

void VMThread::resetStats() noexcept {
    stats_ = VMThreadStats();
    stats_.last_exit_code = exit_code_;
}

std::vector<VMValue>& VMThread::tlsValues() noexcept {
    return tls_values_;
}

const std::vector<VMValue>& VMThread::tlsValues() const noexcept {
    return tls_values_;
}

std::size_t VMThread::pushTLSValue(const VMValue& value) {
    tls_values_.push_back(value);
    return tls_values_.size() - 1u;
}

std::size_t VMThread::pushTLSValue(VMValue&& value) {
    tls_values_.push_back(std::move(value));
    return tls_values_.size() - 1u;
}

VMValue* VMThread::getTLSValue(std::size_t index) noexcept {
    if (index >= tls_values_.size()) {
        return nullptr;
    }
    return &tls_values_[index];
}

const VMValue* VMThread::getTLSValue(std::size_t index) const noexcept {
    if (index >= tls_values_.size()) {
        return nullptr;
    }
    return &tls_values_[index];
}

void VMThread::clearTLSValues() noexcept {
    tls_values_.clear();
}

bool VMThread::isRunnable() const noexcept {
    return status_ == VMThreadStatus::Ready ||
           status_ == VMThreadStatus::Running;
}

bool VMThread::isFinished() const noexcept {
    return status_ == VMThreadStatus::Completed ||
           status_ == VMThreadStatus::Failed;
}

bool VMThread::hasPendingSignal() const noexcept {
    return pending_signal_ != VMThreadSignal::None;
}

void VMThread::noteInstructionExecuted(std::size_t count) noexcept {
    stats_.executed_instructions += count;
}

void VMThread::noteCall() noexcept {
    ++stats_.call_count;
}

void VMThread::noteTrap() noexcept {
    ++stats_.trap_count;
}

void VMThread::noteYield() noexcept {
    ++stats_.yield_count;
}

bool VMThread::isWellFormed() const noexcept {
    if (!isValidThreadStatus(status_)) {
        return false;
    }

    if (!isValidThreadSignal(pending_signal_)) {
        return false;
    }

    if (status_ == VMThreadStatus::Running && stack_ == nullptr) {
        return false;
    }

    if (thread_id_ == 0 && !name_.empty() && status_ != VMThreadStatus::New) {
        /*
         * Thread id 0 is allowed for bootstrap/new threads,
         * but named non-new threads should normally have a real id.
         */
    }

    return true;
}

const char* toString(VMThreadStatus status) noexcept {
    switch (status) {
        case VMThreadStatus::New:
            return "new";
        case VMThreadStatus::Ready:
            return "ready";
        case VMThreadStatus::Running:
            return "running";
        case VMThreadStatus::Suspended:
            return "suspended";
        case VMThreadStatus::Completed:
            return "completed";
        case VMThreadStatus::Failed:
            return "failed";
        default:
            return "unknown";
    }
}

const char* toString(VMThreadSignal signal) noexcept {
    switch (signal) {
        case VMThreadSignal::None:
            return "none";
        case VMThreadSignal::Yield:
            return "yield";
        case VMThreadSignal::Pause:
            return "pause";
        case VMThreadSignal::Terminate:
            return "terminate";
        case VMThreadSignal::Trap:
            return "trap";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */