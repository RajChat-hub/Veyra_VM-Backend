#include "veyra/Interop/InteropDiagnostics.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <sstream>

namespace veyra {
namespace interop {

/* ========================================================================= */
/* InteropDiagnostics                                                        */
/* ========================================================================= */

InteropDiagnostics::InteropDiagnostics()
    : diagnostics_() {}

void InteropDiagnostics::clear() noexcept {
    diagnostics_.clear();
}

std::vector<InteropDiagnostic>& InteropDiagnostics::diagnostics() noexcept {
    return diagnostics_;
}

const std::vector<InteropDiagnostic>& InteropDiagnostics::diagnostics() const noexcept {
    return diagnostics_;
}

void InteropDiagnostics::add(
    InteropDiagnosticSeverity severity,
    InteropDiagnosticCode code,
    const std::string& message) {

    InteropDiagnostic diag;
    diag.severity = severity;
    diag.code = code;
    diag.message = message;

    diagnostics_.push_back(std::move(diag));
}

void InteropDiagnostics::addForSymbol(
    InteropDiagnosticSeverity severity,
    InteropDiagnosticCode code,
    const std::string& message,
    const std::string& module_name,
    const std::string& symbol_name,
    std::size_t import_index,
    std::size_t binding_index) {

    InteropDiagnostic diag;
    diag.severity = severity;
    diag.code = code;
    diag.message = message;
    diag.module_name = module_name;
    diag.symbol_name = symbol_name;
    diag.import_index = import_index;
    diag.binding_index = binding_index;

    diagnostics_.push_back(std::move(diag));
}

bool InteropDiagnostics::empty() const noexcept {
    return diagnostics_.empty();
}

std::size_t InteropDiagnostics::size() const noexcept {
    return diagnostics_.size();
}

std::size_t InteropDiagnostics::errorCount() const noexcept {
    std::size_t count = 0;
    for (const auto& d : diagnostics_) {
        if (d.severity == InteropDiagnosticSeverity::Error) {
            ++count;
        }
    }
    return count;
}

std::size_t InteropDiagnostics::warningCount() const noexcept {
    std::size_t count = 0;
    for (const auto& d : diagnostics_) {
        if (d.severity == InteropDiagnosticSeverity::Warning) {
            ++count;
        }
    }
    return count;
}

std::size_t InteropDiagnostics::noteCount() const noexcept {
    std::size_t count = 0;
    for (const auto& d : diagnostics_) {
        if (d.severity == InteropDiagnosticSeverity::Note) {
            ++count;
        }
    }
    return count;
}

bool InteropDiagnostics::hasErrors() const noexcept {
    return errorCount() != 0;
}

bool InteropDiagnostics::hasWarnings() const noexcept {
    return warningCount() != 0;
}

std::string InteropDiagnostics::formatAll() const {
    std::ostringstream oss;

    for (const auto& d : diagnostics_) {
        oss << "[" << toString(d.severity) << "] "
            << toString(d.code) << ": "
            << d.message;

        if (!d.module_name.empty() || !d.symbol_name.empty()) {
            oss << " (";
            if (!d.module_name.empty()) {
                oss << "module=" << d.module_name;
            }
            if (!d.symbol_name.empty()) {
                if (!d.module_name.empty()) {
                    oss << ", ";
                }
                oss << "symbol=" << d.symbol_name;
            }
            oss << ")";
        }

        if (d.import_index != static_cast<std::size_t>(-1)) {
            oss << " [import=" << d.import_index << "]";
        }

        if (d.binding_index != static_cast<std::size_t>(-1)) {
            oss << " [binding=" << d.binding_index << "]";
        }

        oss << "\n";
    }

    return oss.str();
}

/* ========================================================================= */
/* Helpers                                                                   */
/* ========================================================================= */

const char* toString(InteropDiagnosticSeverity severity) noexcept {
    switch (severity) {
        case InteropDiagnosticSeverity::Note:    return "note";
        case InteropDiagnosticSeverity::Warning: return "warning";
        case InteropDiagnosticSeverity::Error:   return "error";
        default:                                return "unknown";
    }
}

const char* toString(InteropDiagnosticCode code) noexcept {
    switch (code) {
        case InteropDiagnosticCode::None:                          return "none";
        case InteropDiagnosticCode::InvalidExternDeclaration:      return "invalid-extern-declaration";
        case InteropDiagnosticCode::UnsupportedExternKind:         return "unsupported-extern-kind";
        case InteropDiagnosticCode::ExternModuleNameMissing:       return "extern-module-name-missing";
        case InteropDiagnosticCode::ExternSymbolNameMissing:       return "extern-symbol-name-missing";

        case InteropDiagnosticCode::BindingNotFound:               return "binding-not-found";
        case InteropDiagnosticCode::DuplicateBinding:              return "duplicate-binding";
        case InteropDiagnosticCode::DuplicateHostBinding:          return "duplicate-host-binding";
        case InteropDiagnosticCode::TypeMismatch:                  return "type-mismatch";
        case InteropDiagnosticCode::InvalidForeignType:            return "invalid-foreign-type";
        case InteropDiagnosticCode::InvalidForeignFunction:        return "invalid-foreign-function";
        case InteropDiagnosticCode::InvalidHostBinding:            return "invalid-host-binding";

        case InteropDiagnosticCode::ResolverFailure:               return "resolver-failure";
        case InteropDiagnosticCode::MarshallingFailure:            return "marshalling-failure";
        case InteropDiagnosticCode::CallFailure:                   return "call-failure";
        case InteropDiagnosticCode::ABIIncompatibility:            return "abi-incompatibility";

        case InteropDiagnosticCode::MissingRequiredBinding:        return "missing-required-binding";
        case InteropDiagnosticCode::UnresolvedImport:              return "unresolved-import";
        case InteropDiagnosticCode::UnsupportedCallingConvention:  return "unsupported-calling-convention";
        case InteropDiagnosticCode::UnsupportedValueKind:          return "unsupported-value-kind";

        case InteropDiagnosticCode::InternalError:                 return "internal-error";

        default:                                                   return "unknown";
    }
}

} /* namespace interop */
} /* namespace veyra */