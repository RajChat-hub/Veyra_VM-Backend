#ifndef VEYRA_INTEROP_INTEROPDIAGNOSTICS_H
#define VEYRA_INTEROP_INTEROPDIAGNOSTICS_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace interop {

enum class InteropDiagnosticSeverity : std::uint8_t {
    Note = 0,
    Warning,
    Error
};

enum class InteropDiagnosticCode : std::uint16_t {
    None = 0,

    InvalidExternDeclaration,
    UnsupportedExternKind,
    ExternModuleNameMissing,
    ExternSymbolNameMissing,

    BindingNotFound,
    DuplicateBinding,
    DuplicateHostBinding,
    TypeMismatch,
    InvalidForeignType,
    InvalidForeignFunction,
    InvalidHostBinding,

    ResolverFailure,
    MarshallingFailure,
    CallFailure,
    ABIIncompatibility,

    MissingRequiredBinding,
    UnresolvedImport,
    UnsupportedCallingConvention,
    UnsupportedValueKind,

    InternalError
};

struct InteropDiagnostic {
    InteropDiagnosticSeverity severity;
    InteropDiagnosticCode code;
    std::string message;

    std::string module_name;
    std::string symbol_name;

    std::size_t import_index;
    std::size_t binding_index;

    InteropDiagnostic() noexcept
        : severity(InteropDiagnosticSeverity::Error),
          code(InteropDiagnosticCode::None),
          message(),
          module_name(),
          symbol_name(),
          import_index(static_cast<std::size_t>(-1)),
          binding_index(static_cast<std::size_t>(-1)) {}
};

class InteropDiagnostics {
public:
    InteropDiagnostics();

    void clear() noexcept;

    std::vector<InteropDiagnostic>& diagnostics() noexcept;
    const std::vector<InteropDiagnostic>& diagnostics() const noexcept;

    void add(
        InteropDiagnosticSeverity severity,
        InteropDiagnosticCode code,
        const std::string& message);

    void addForSymbol(
        InteropDiagnosticSeverity severity,
        InteropDiagnosticCode code,
        const std::string& message,
        const std::string& module_name,
        const std::string& symbol_name,
        std::size_t import_index = static_cast<std::size_t>(-1),
        std::size_t binding_index = static_cast<std::size_t>(-1));

    bool empty() const noexcept;
    std::size_t size() const noexcept;

    std::size_t errorCount() const noexcept;
    std::size_t warningCount() const noexcept;
    std::size_t noteCount() const noexcept;

    bool hasErrors() const noexcept;
    bool hasWarnings() const noexcept;

    std::string formatAll() const;

private:
    std::vector<InteropDiagnostic> diagnostics_;
};

const char* toString(InteropDiagnosticSeverity severity) noexcept;
const char* toString(InteropDiagnosticCode code) noexcept;

} /* namespace interop */
} /* namespace veyra */

#endif /* VEYRA_INTEROP_INTEROPDIAGNOSTICS_H */