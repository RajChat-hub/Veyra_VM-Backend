#ifndef VEYRAVM_VMERROR_H
#define VEYRAVM_VMERROR_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace vm {

enum class VMErrorCode : std::uint16_t {
    None = 0,

    InvalidArgument,
    InvalidState,
    NotInitialized,
    AlreadyInitialized,

    ModuleNotFound,
    DuplicateModule,
    InvalidModuleImage,
    InvalidModuleFormat,
    VerificationFailed,
    ImportResolutionFailed,
    ExportResolutionFailed,

    ThreadNotFound,
    ThreadNotRunnable,
    InvalidThreadState,

    StackOverflow,
    StackUnderflow,
    FrameOverflow,
    FrameUnderflow,

    InvalidFrame,
    InvalidInstructionPointer,
    InvalidOpcode,
    InvalidOperand,
    InvalidCallTarget,
    InvalidBranchTarget,
    InvalidReturn,

    NativeBridgeFailure,
    ExternalCallFailure,
    IntrinsicFailure,
    RuntimeFailure,
    ABIError,

    TrapRaised,
    Halted,
    OutOfMemory,

    InternalError
};

enum class VMErrorSeverity : std::uint8_t {
    Note = 0,
    Warning,
    Error,
    Fatal
};

struct VMErrorLocation {
    std::uint32_t module_id;
    std::uint32_t function_index;
    std::uint32_t block_index;
    std::size_t instruction_offset;
    std::uint32_t line;
    std::uint32_t column;

    VMErrorLocation() noexcept
        : module_id(0),
          function_index(0),
          block_index(0),
          instruction_offset(0),
          line(0),
          column(0) {}
};

struct VMErrorRecord {
    VMErrorCode code;
    VMErrorSeverity severity;
    std::string message;
    VMErrorLocation location;
    std::size_t trap_code;

    VMErrorRecord() noexcept
        : code(VMErrorCode::None),
          severity(VMErrorSeverity::Error),
          message(),
          location(),
          trap_code(0) {}

    bool isErrorLike() const noexcept {
        return severity == VMErrorSeverity::Error ||
               severity == VMErrorSeverity::Fatal;
    }
};

class VMError {
public:
    VMError() noexcept;
    VMError(
        VMErrorCode code,
        VMErrorSeverity severity,
        std::string message);

    VMErrorCode getCode() const noexcept;
    void setCode(VMErrorCode code) noexcept;

    VMErrorSeverity getSeverity() const noexcept;
    void setSeverity(VMErrorSeverity severity) noexcept;

    const std::string& getMessage() const noexcept;
    void setMessage(const std::string& message);
    void setMessage(std::string&& message);

    const VMErrorLocation& getLocation() const noexcept;
    VMErrorLocation& location() noexcept;
    void setLocation(const VMErrorLocation& location) noexcept;

    std::size_t getTrapCode() const noexcept;
    void setTrapCode(std::size_t trap_code) noexcept;

    bool isValid() const noexcept;
    bool isFatal() const noexcept;
    bool isErrorLike() const noexcept;

    std::string toString() const;

private:
    VMErrorCode code_;
    VMErrorSeverity severity_;
    std::string message_;
    VMErrorLocation location_;
    std::size_t trap_code_;
};

class VMErrorState {
public:
    VMErrorState();

    const std::vector<VMErrorRecord>& records() const noexcept;
    std::vector<VMErrorRecord>& records() noexcept;

    void clear() noexcept;
    bool empty() const noexcept;
    std::size_t size() const noexcept;

    void add(const VMErrorRecord& record);
    void add(VMErrorRecord&& record);

    void add(
        VMErrorCode code,
        VMErrorSeverity severity,
        const std::string& message);

    void add(
        VMErrorCode code,
        VMErrorSeverity severity,
        const std::string& message,
        const VMErrorLocation& location,
        std::size_t trap_code = 0);

    const VMErrorRecord* last() const noexcept;
    VMErrorRecord* last() noexcept;

    bool hasErrors() const noexcept;
    bool hasFatal() const noexcept;
    std::size_t errorCount() const noexcept;
    std::size_t fatalCount() const noexcept;

    std::string formatAll() const;

private:
    std::vector<VMErrorRecord> records_;
};

constexpr bool isValidVMErrorCode(VMErrorCode code) noexcept {
    return code != VMErrorCode::None;
}

constexpr bool isValidVMErrorSeverity(VMErrorSeverity severity) noexcept {
    switch (severity) {
        case VMErrorSeverity::Note:
        case VMErrorSeverity::Warning:
        case VMErrorSeverity::Error:
        case VMErrorSeverity::Fatal:
            return true;
        default:
            return false;
    }
}

const char* toString(VMErrorCode code) noexcept;
const char* toString(VMErrorSeverity severity) noexcept;

} /* namespace vm */
} /* namespace veyra */

#endif /* VEYRAVM_VMERROR_H */