#include "veyra/Backend/BackendOptions.h"

#include <cstring>

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Default builders                                                          */
/* ========================================================================= */

BackendOptions makeDefaultBackendOptions() noexcept {
    BackendOptions opts;
    return opts;
}

BackendOptions makeDefaultVVMBackendOptions() noexcept {
    BackendOptions opts;
    opts.kind = BackendKind::VVM;
    opts.optimization_level = BackendOptimizationLevel::O0;
    opts.debug_level = BackendDebugLevel::Full;
    return opts;
}

/* ========================================================================= */
/* toString helpers                                                          */
/* ========================================================================= */

const char* toString(BackendOutputKind kind) noexcept {
    switch (kind) {
        case BackendOutputKind::InMemory: return "in-memory";
        case BackendOutputKind::File:     return "file";
        default:                         return "invalid";
    }
}

const char* toString(BackendOptimizationLevel level) noexcept {
    switch (level) {
        case BackendOptimizationLevel::O0: return "O0";
        case BackendOptimizationLevel::O1: return "O1";
        case BackendOptimizationLevel::O2: return "O2";
        case BackendOptimizationLevel::O3: return "O3";
        default:                           return "invalid";
    }
}

const char* toString(BackendDebugLevel level) noexcept {
    switch (level) {
        case BackendDebugLevel::None:       return "none";
        case BackendDebugLevel::LineTables: return "line-tables";
        case BackendDebugLevel::Full:       return "full";
        default:                            return "invalid";
    }
}

/* ========================================================================= */
/* Validation helpers                                                        */
/* ========================================================================= */

bool isWellFormed(const BackendOutputOptions& options) noexcept {
    if (!isValidBackendOutputKind(options.output_kind)) {
        return false;
    }

    if (options.output_kind == BackendOutputKind::File) {
        if (options.output_path.empty()) {
            return false;
        }
    }

    return true;
}

bool isWellFormed(const BackendTargetOptions& options) noexcept {
    if (options.pointer_size == 0) {
        return false;
    }

    if (options.target_triple.empty()) {
        return false;
    }

    return true;
}

bool isWellFormed(const BackendVVMOptions& options) noexcept {
    /* Basic sanity checks */

    if (options.layout.pointer_size == 0) {
        return false;
    }

    if (options.abi.indirect_threshold == 0) {
        return false;
    }

    return true;
}

bool isWellFormed(const BackendOptions& options) noexcept {
    if (!isValidBackendKind(options.kind)) {
        return false;
    }

    if (!isValidOptimizationLevel(options.optimization_level)) {
        return false;
    }

    if (!isValidDebugLevel(options.debug_level)) {
        return false;
    }

    if (!isWellFormed(options.output)) {
        return false;
    }

    if (!isWellFormed(options.target)) {
        return false;
    }

    if (!isWellFormed(options.vvm)) {
        return false;
    }

    return true;
}

} /* namespace backend */
} /* namespace veyra */