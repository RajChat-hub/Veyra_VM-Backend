#include "veyravm/VMError.h"

#include <sstream>
#include <utility>

namespace veyra {
namespace vm {

/* ========================================================================= */
/* VMError                                                                   */
/* ========================================================================= */

VMError::VMError() noexcept
    : code_(VMErrorCode::None),
      severity_(VMErrorSeverity::Error),
      message_(),
      location_(),
      trap_code_(0) {}

VMError::VMError(
    VMErrorCode code,
    VMErrorSeverity severity,
    std::string message)
    : code_(code),
      severity_(severity),
      message_(std::move(message)),
      location_(),
      trap_code_(0) {}

VMErrorCode VMError::getCode() const noexcept {
    return code_;
}

void VMError::setCode(VMErrorCode code) noexcept {
    code_ = code;
}

VMErrorSeverity VMError::getSeverity() const noexcept {
    return severity_;
}

void VMError::setSeverity(VMErrorSeverity severity) noexcept {
    severity_ = severity;
}

const std::string& VMError::getMessage() const noexcept {
    return message_;
}

void VMError::setMessage(const std::string& message) {
    message_ = message;
}

void VMError::setMessage(std::string&& message) {
    message_ = std::move(message);
}

const VMErrorLocation& VMError::getLocation() const noexcept {
    return location_;
}

VMErrorLocation& VMError::location() noexcept {
    return location_;
}

void VMError::setLocation(const VMErrorLocation& location) noexcept {
    location_ = location;
}

std::size_t VMError::getTrapCode() const noexcept {
    return trap_code_;
}

void VMError::setTrapCode(std::size_t trap_code) noexcept {
    trap_code_ = trap_code;
}

bool VMError::isValid() const noexcept {
    return isValidVMErrorCode(code_) &&
           isValidVMErrorSeverity(severity_);
}

bool VMError::isFatal() const noexcept {
    return severity_ == VMErrorSeverity::Fatal;
}

bool VMError::isErrorLike() const noexcept {
    return severity_ == VMErrorSeverity::Error ||
           severity_ == VMErrorSeverity::Fatal;
}

std::string VMError::toString() const {
    std::ostringstream out;

    out << vm::toString(severity_) << ": "
        << vm::toString(code_);

    if (!message_.empty()) {
        out << ": " << message_;
    }

    if (location_.module_id != 0 ||
        location_.function_index != 0 ||
        location_.block_index != 0 ||
        location_.instruction_offset != 0 ||
        location_.line != 0 ||
        location_.column != 0) {
        out << " [module=" << location_.module_id
            << ", function=" << location_.function_index
            << ", block=" << location_.block_index
            << ", ip=" << location_.instruction_offset;

        if (location_.line != 0 || location_.column != 0) {
            out << ", line=" << location_.line
                << ", column=" << location_.column;
        }

        out << "]";
    }

    if (trap_code_ != 0) {
        out << " [trap=" << trap_code_ << "]";
    }

    return out.str();
}

/* ========================================================================= */
/* VMErrorState                                                              */
/* ========================================================================= */

VMErrorState::VMErrorState()
    : records_() {}

const std::vector<VMErrorRecord>& VMErrorState::records() const noexcept {
    return records_;
}

std::vector<VMErrorRecord>& VMErrorState::records() noexcept {
    return records_;
}

void VMErrorState::clear() noexcept {
    records_.clear();
}

bool VMErrorState::empty() const noexcept {
    return records_.empty();
}

std::size_t VMErrorState::size() const noexcept {
    return records_.size();
}

void VMErrorState::add(const VMErrorRecord& record) {
    records_.push_back(record);
}

void VMErrorState::add(VMErrorRecord&& record) {
    records_.push_back(std::move(record));
}

void VMErrorState::add(
    VMErrorCode code,
    VMErrorSeverity severity,
    const std::string& message) {
    VMErrorRecord record;
    record.code = code;
    record.severity = severity;
    record.message = message;
    records_.push_back(std::move(record));
}

void VMErrorState::add(
    VMErrorCode code,
    VMErrorSeverity severity,
    const std::string& message,
    const VMErrorLocation& location,
    std::size_t trap_code) {
    VMErrorRecord record;
    record.code = code;
    record.severity = severity;
    record.message = message;
    record.location = location;
    record.trap_code = trap_code;
    records_.push_back(std::move(record));
}

const VMErrorRecord* VMErrorState::last() const noexcept {
    if (records_.empty()) {
        return nullptr;
    }

    return &records_.back();
}

VMErrorRecord* VMErrorState::last() noexcept {
    if (records_.empty()) {
        return nullptr;
    }

    return &records_.back();
}

bool VMErrorState::hasErrors() const noexcept {
    for (const VMErrorRecord& record : records_) {
        if (record.severity == VMErrorSeverity::Error ||
            record.severity == VMErrorSeverity::Fatal) {
            return true;
        }
    }

    return false;
}

bool VMErrorState::hasFatal() const noexcept {
    for (const VMErrorRecord& record : records_) {
        if (record.severity == VMErrorSeverity::Fatal) {
            return true;
        }
    }

    return false;
}

std::size_t VMErrorState::errorCount() const noexcept {
    std::size_t count = 0;

    for (const VMErrorRecord& record : records_) {
        if (record.severity == VMErrorSeverity::Error ||
            record.severity == VMErrorSeverity::Fatal) {
            ++count;
        }
    }

    return count;
}

std::size_t VMErrorState::fatalCount() const noexcept {
    std::size_t count = 0;

    for (const VMErrorRecord& record : records_) {
        if (record.severity == VMErrorSeverity::Fatal) {
            ++count;
        }
    }

    return count;
}

std::string VMErrorState::formatAll() const {
    std::ostringstream out;

    for (std::size_t i = 0; i < records_.size(); ++i) {
        const VMErrorRecord& record = records_[i];

        out << vm::toString(record.severity) << ": "
            << vm::toString(record.code);

        if (!record.message.empty()) {
            out << ": " << record.message;
        }

        if (record.location.module_id != 0 ||
            record.location.function_index != 0 ||
            record.location.block_index != 0 ||
            record.location.instruction_offset != 0 ||
            record.location.line != 0 ||
            record.location.column != 0) {
            out << " [module=" << record.location.module_id
                << ", function=" << record.location.function_index
                << ", block=" << record.location.block_index
                << ", ip=" << record.location.instruction_offset;

            if (record.location.line != 0 || record.location.column != 0) {
                out << ", line=" << record.location.line
                    << ", column=" << record.location.column;
            }

            out << "]";
        }

        if (record.trap_code != 0) {
            out << " [trap=" << record.trap_code << "]";
        }

        if (i + 1u < records_.size()) {
            out << '\n';
        }
    }

    return out.str();
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(VMErrorCode code) noexcept {
    switch (code) {
        case VMErrorCode::None:
            return "none";
        case VMErrorCode::InvalidArgument:
            return "invalid-argument";
        case VMErrorCode::InvalidState:
            return "invalid-state";
        case VMErrorCode::NotInitialized:
            return "not-initialized";
        case VMErrorCode::AlreadyInitialized:
            return "already-initialized";
        case VMErrorCode::ModuleNotFound:
            return "module-not-found";
        case VMErrorCode::DuplicateModule:
            return "duplicate-module";
        case VMErrorCode::InvalidModuleImage:
            return "invalid-module-image";
        case VMErrorCode::InvalidModuleFormat:
            return "invalid-module-format";
        case VMErrorCode::VerificationFailed:
            return "verification-failed";
        case VMErrorCode::ImportResolutionFailed:
            return "import-resolution-failed";
        case VMErrorCode::ExportResolutionFailed:
            return "export-resolution-failed";
        case VMErrorCode::ThreadNotFound:
            return "thread-not-found";
        case VMErrorCode::ThreadNotRunnable:
            return "thread-not-runnable";
        case VMErrorCode::InvalidThreadState:
            return "invalid-thread-state";
        case VMErrorCode::StackOverflow:
            return "stack-overflow";
        case VMErrorCode::StackUnderflow:
            return "stack-underflow";
        case VMErrorCode::FrameOverflow:
            return "frame-overflow";
        case VMErrorCode::FrameUnderflow:
            return "frame-underflow";
        case VMErrorCode::InvalidFrame:
            return "invalid-frame";
        case VMErrorCode::InvalidInstructionPointer:
            return "invalid-instruction-pointer";
        case VMErrorCode::InvalidOpcode:
            return "invalid-opcode";
        case VMErrorCode::InvalidOperand:
            return "invalid-operand";
        case VMErrorCode::InvalidCallTarget:
            return "invalid-call-target";
        case VMErrorCode::InvalidBranchTarget:
            return "invalid-branch-target";
        case VMErrorCode::InvalidReturn:
            return "invalid-return";
        case VMErrorCode::NativeBridgeFailure:
            return "native-bridge-failure";
        case VMErrorCode::ExternalCallFailure:
            return "external-call-failure";
        case VMErrorCode::IntrinsicFailure:
            return "intrinsic-failure";
        case VMErrorCode::RuntimeFailure:
            return "runtime-failure";
        case VMErrorCode::ABIError:
            return "abi-error";
        case VMErrorCode::TrapRaised:
            return "trap-raised";
        case VMErrorCode::Halted:
            return "halted";
        case VMErrorCode::OutOfMemory:
            return "out-of-memory";
        case VMErrorCode::InternalError:
            return "internal-error";
        default:
            return "unknown";
    }
}

const char* toString(VMErrorSeverity severity) noexcept {
    switch (severity) {
        case VMErrorSeverity::Note:
            return "note";
        case VMErrorSeverity::Warning:
            return "warning";
        case VMErrorSeverity::Error:
            return "error";
        case VMErrorSeverity::Fatal:
            return "fatal";
        default:
            return "unknown";
    }
}

} /* namespace vm */
} /* namespace veyra */