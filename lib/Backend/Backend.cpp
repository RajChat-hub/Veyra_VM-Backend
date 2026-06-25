#include "veyra/Backend/Backend.h"

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace backend {

/* ========================================================================= */
/* Text helpers                                                              */
/* ========================================================================= */

const char* getBackendVersionString() noexcept {
    return BACKEND_VERSION_STRING;
}

const char* getBackendName() noexcept {
    return BACKEND_NAME;
}

const char* getBackendShortName() noexcept {
    return BACKEND_SHORT_NAME;
}

} /* namespace backend */
} /* namespace veyra */