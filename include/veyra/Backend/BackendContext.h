#ifndef VEYRA_BACKEND_BACKENDCONTEXT_H
#define VEYRA_BACKEND_BACKENDCONTEXT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Backend/BackendKind.h"
#include "veyra/Backend/BackendOptions.h"
#include "veyra/VIR/VIRModule.h"
#include "veyra/VVM/VVMModule.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Backend Context Status                                                    */
/* ========================================================================= */

enum class BackendContextStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    NotInitialized,
    AlreadyInitialized
};

/* ========================================================================= */
/* Backend Context                                                           */
/* ========================================================================= */

class BackendContext {
public:
    BackendContext() noexcept;
    explicit BackendContext(BackendOptions options) noexcept;

    /* --------------------------------------------------------------------- */
    /* Options                                                               */
    /* --------------------------------------------------------------------- */

    const BackendOptions& getOptions() const noexcept;
    void setOptions(const BackendOptions& options) noexcept;

    BackendKind getBackendKind() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Lifecycle                                                             */
    /* --------------------------------------------------------------------- */

    BackendContextStatus initialize() noexcept;
    void reset() noexcept;

    bool isInitialized() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Module binding                                                        */
    /* --------------------------------------------------------------------- */

    void attachVIRModule(const vir::VIRModule* module) noexcept;
    void attachVVMModule(const vvm::VVMModule* module) noexcept;

    const vir::VIRModule* getVIRModule() const noexcept;
    const vvm::VVMModule* getVVMModule() const noexcept;

    bool hasVIRModule() const noexcept;
    bool hasVVMModule() const noexcept;

    /* --------------------------------------------------------------------- */
    /* Working state                                                         */
    /* --------------------------------------------------------------------- */

    vvm::VVMModule& mutableVVMModule() noexcept;
    const vvm::VVMModule& getMutableVVMModule() const noexcept;

    bool hasMutableVVMModule() const noexcept;

    void clearMutableVVMModule() noexcept;

    /* --------------------------------------------------------------------- */
    /* Diagnostics / metadata                                                */
    /* --------------------------------------------------------------------- */

    void setLastError(const std::string& message);
    const std::string& getLastError() const noexcept;

    void clearError() noexcept;
    bool hasError() const noexcept;

private:
    BackendOptions options_;

    const vir::VIRModule* vir_module_;
    const vvm::VVMModule* vvm_module_;

    std::unique_ptr<vvm::VVMModule> owned_vvm_module_;

    bool initialized_;
    std::string last_error_;
};

} /* namespace backend */
} /* namespace veyra */

#endif /* VEYRA_BACKEND_BACKENDCONTEXT_H */