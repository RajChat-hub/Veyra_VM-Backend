#ifndef VEYRA_BACKEND_BACKEND_H
#define VEYRA_BACKEND_BACKEND_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Backend/BackendKind.h"
#include "veyra/Backend/BackendOptions.h"
#include "veyra/Backend/BackendAction.h"
#include "veyra/Backend/BackendContext.h"
#include "veyra/Backend/BackendPipeline.h"

#include "veyra/VIR/VIRModule.h"
#include "veyra/VVM/VVMModule.h"

#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Backend version contract                                                  */
/* ========================================================================= */

constexpr std::uint16_t BACKEND_VERSION_MAJOR = 0;
constexpr std::uint16_t BACKEND_VERSION_MINOR = 1;
constexpr std::uint16_t BACKEND_VERSION_PATCH = 0;

constexpr const char* BACKEND_VERSION_STRING = "0.1.0";
constexpr const char* BACKEND_NAME = "Veyra Backend";
constexpr const char* BACKEND_SHORT_NAME = "backend";

/* ========================================================================= */
/* Default helpers                                                           */
/* ========================================================================= */

inline constexpr BackendKind makeDefaultBackendKind() noexcept {
    return kDefaultBackendKind;
}

inline BackendOptions makeCanonicalBackendOptions() noexcept {
    return makeDefaultBackendOptions();
}

inline BackendOptions makeCanonicalVVMBackendOptions() noexcept {
    return makeDefaultVVMBackendOptions();
}

/* ========================================================================= */
/* Status helpers                                                            */
/* ========================================================================= */

inline constexpr bool succeeded(BackendActionStatus status) noexcept {
    return status == BackendActionStatus::Ok;
}

inline constexpr bool succeeded(BackendContextStatus status) noexcept {
    return status == BackendContextStatus::Ok;
}

inline constexpr bool succeeded(BackendPipelineStatus status) noexcept {
    return status == BackendPipelineStatus::Ok;
}

/* ========================================================================= */
/* One-shot action helpers                                                   */
/* ========================================================================= */

inline BackendActionResult runBackendOnVIR(
    const vir::VIRModule& input_module,
    const BackendOptions& options = makeDefaultBackendOptions()) {
    return BackendAction::runVIR(input_module, options);
}

inline BackendActionResult runBackendOnVVM(
    const vvm::VVMModule& input_module,
    const BackendOptions& options = makeDefaultVVMBackendOptions()) {
    return BackendAction::runVVM(input_module, options);
}

/* ========================================================================= */
/* One-shot pipeline helpers                                                 */
/* ========================================================================= */

inline BackendPipelineResult runBackendPipelineOnVIR(
    const vir::VIRModule& input_module,
    const BackendOptions& options = makeDefaultBackendOptions()) {
    return BackendPipeline::runVIR(input_module, options);
}

inline BackendPipelineResult runBackendPipelineOnVVM(
    const vvm::VVMModule& input_module,
    const BackendOptions& options = makeDefaultVVMBackendOptions()) {
    return BackendPipeline::runVVM(input_module, options);
}

/* ========================================================================= */
/* Sanity helpers                                                            */
/* ========================================================================= */

inline bool isSupportedBackendKind(BackendKind kind) noexcept {
    return isValidBackendKind(kind);
}

inline bool isDefaultBackendKind(BackendKind kind) noexcept {
    return kind == kDefaultBackendKind;
}

inline bool isBackendConfigurationUsable(const BackendOptions& options) noexcept {
    return isWellFormed(options) && isSupportedBackendKind(options.kind);
}

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

const char* getBackendVersionString() noexcept;
const char* getBackendName() noexcept;
const char* getBackendShortName() noexcept;

} /* namespace backend */
} /* namespace veyra */

#endif /* VEYRA_BACKEND_BACKEND_H */