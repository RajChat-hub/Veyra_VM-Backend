#include "veyra/Backend/BackendKind.h"

#include <cstring>

namespace veyra {
namespace backend {

/* ========================================================================= */
/* String conversions                                                        */
/* ========================================================================= */

const char* toString(BackendKind kind) noexcept {
    switch (kind) {
        case BackendKind::Invalid:         return "invalid";
        case BackendKind::VVM:             return "vvm";
        case BackendKind::VVMText:         return "vvm-text";
        case BackendKind::NativeObject:    return "native-obj";
        case BackendKind::NativeAssembly:  return "native-asm";
        case BackendKind::CHeaderStub:     return "c-header";
        case BackendKind::CBindingStub:    return "c-binding";
        default:                           return "unknown";
    }
}

/* ========================================================================= */
/* Parsing                                                                   */
/* ========================================================================= */

static bool strEq(const char* a, const char* b) noexcept {
    if (!a || !b) return false;
    return std::strcmp(a, b) == 0;
}

BackendKind parseBackendKind(const char* text) noexcept {
    if (!text) {
        return BackendKind::Invalid;
    }

    /* canonical names */
    if (strEq(text, "vvm")) return BackendKind::VVM;
    if (strEq(text, "vvm-text")) return BackendKind::VVMText;
    if (strEq(text, "native-obj")) return BackendKind::NativeObject;
    if (strEq(text, "native-asm")) return BackendKind::NativeAssembly;
    if (strEq(text, "c-header")) return BackendKind::CHeaderStub;
    if (strEq(text, "c-binding")) return BackendKind::CBindingStub;

    /* aliases for CLI friendliness */
    if (strEq(text, "bytecode")) return BackendKind::VVM;
    if (strEq(text, "asm")) return BackendKind::VVMText;
    if (strEq(text, "obj")) return BackendKind::NativeObject;
    if (strEq(text, "assembly")) return BackendKind::NativeAssembly;
    if (strEq(text, "cheader")) return BackendKind::CHeaderStub;
    if (strEq(text, "cbinding")) return BackendKind::CBindingStub;

    return BackendKind::Invalid;
}

/* ========================================================================= */
/* Stability contract                                                        */
/* ========================================================================= */

bool isStableBackendKind(BackendKind kind) noexcept {
    switch (kind) {
        /*
         * v0.1 stable backends
         */
        case BackendKind::VVM:
        case BackendKind::VVMText:
            return true;

        /*
         * Future / experimental / reserved
         */
        case BackendKind::NativeObject:
        case BackendKind::NativeAssembly:
        case BackendKind::CHeaderStub:
        case BackendKind::CBindingStub:
            return false;

        case BackendKind::Invalid:
        default:
            return false;
    }
}

} /* namespace backend */
} /* namespace veyra */