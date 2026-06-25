#ifndef VEYRA_BACKEND_BACKENDACTION_H
#define VEYRA_BACKEND_BACKENDACTION_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Backend/BackendKind.h"
#include "veyra/Backend/BackendOptions.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Backend Action Status                                                     */
/* ========================================================================= */

enum class BackendActionStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    InvalidInput,
    LoweringFailed,
    VerificationFailed,
    EmissionFailed,
    IOFailure,
    UnsupportedBackend
};

/* ========================================================================= */
/* Backend Action Result                                                     */
/* ========================================================================= */

struct BackendActionResult {
    BackendActionStatus status;
    std::string message;

    std::size_t bytes_emitted;
    std::vector<std::uint8_t> output_buffer;

    BackendActionResult() noexcept
        : status(BackendActionStatus::Ok),
          message(),
          bytes_emitted(0),
          output_buffer() {}

    bool ok() const noexcept {
        return status == BackendActionStatus::Ok;
    }
};

/* ========================================================================= */
/* Backend Action                                                            */
/* ========================================================================= */

class BackendAction {
public:
    BackendAction();
    explicit BackendAction(BackendOptions options) noexcept;

    const BackendOptions& getOptions() const noexcept;
    void setOptions(const BackendOptions& options) noexcept;

    /* --------------------------------------------------------------------- */
    /* Entry points                                                          */
    /* --------------------------------------------------------------------- */

    BackendActionResult runOnVIR(
        const vir::VIRModule& input_module);

    BackendActionResult runOnVVM(
        const vvm::VVMModule& input_module);

    /* --------------------------------------------------------------------- */
    /* Utility one-shot helpers                                              */
    /* --------------------------------------------------------------------- */

    static BackendActionResult runVIR(
        const vir::VIRModule& input_module,
        const BackendOptions& options);

    static BackendActionResult runVVM(
        const vvm::VVMModule& input_module,
        const BackendOptions& options);

private:
    BackendOptions options_;

    /* --------------------------------------------------------------------- */
    /* Internal pipeline steps                                               */
    /* --------------------------------------------------------------------- */

    BackendActionResult lowerToVVM(
        const vir::VIRModule& input_module,
        vvm::VVMModule& out_module) const;

    BackendActionResult verifyVVM(
        const vvm::VVMModule& module) const;

    BackendActionResult emitVVM(
        const vvm::VVMModule& module,
        BackendActionResult& io_result) const;

    BackendActionResult emitVVMText(
        const vvm::VVMModule& module,
        BackendActionResult& io_result) const;

    /* --------------------------------------------------------------------- */
    /* Helpers                                                               */
    /* --------------------------------------------------------------------- */

    static BackendActionResult makeError(
        BackendActionStatus status,
        const std::string& message) noexcept;
};

} /* namespace backend */
} /* namespace veyra */

#endif /* VEYRA_BACKEND_BACKENDACTION_H */