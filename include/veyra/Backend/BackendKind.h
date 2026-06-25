#ifndef VEYRA_BACKEND_BACKENDKIND_H
#define VEYRA_BACKEND_BACKENDKIND_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <cstdint>

namespace veyra {
namespace backend {

enum class BackendKind : std::uint8_t {
    Invalid = 0,

    /*
     * Native VeyraVM bytecode backend.
     * Primary backend for v0.1.
     */
    VVM,

    /*
     * Human-readable VVM textual dump / assembly-like output.
     * Useful for tests, diagnostics, and objdump-style tooling.
     */
    VVMText,

    /*
     * Future native machine-code oriented backend hooks.
     * Reserved for later expansion without disturbing API shape.
     */
    NativeObject,
    NativeAssembly,

    /*
     * Future external / foreign bridge output forms.
     */
    CHeaderStub,
    CBindingStub
};

constexpr BackendKind kDefaultBackendKind = BackendKind::VVM;

constexpr bool isValidBackendKind(BackendKind kind) noexcept {
    return kind != BackendKind::Invalid;
}

constexpr bool isVVMBackendKind(BackendKind kind) noexcept {
    switch (kind) {
        case BackendKind::VVM:
        case BackendKind::VVMText:
            return true;
        default:
            return false;
    }
}

constexpr bool isNativeBackendKind(BackendKind kind) noexcept {
    switch (kind) {
        case BackendKind::NativeObject:
        case BackendKind::NativeAssembly:
            return true;
        default:
            return false;
    }
}

constexpr bool isInteropBackendKind(BackendKind kind) noexcept {
    switch (kind) {
        case BackendKind::CHeaderStub:
        case BackendKind::CBindingStub:
            return true;
        default:
            return false;
    }
}

const char* toString(BackendKind kind) noexcept;
BackendKind parseBackendKind(const char* text) noexcept;
bool isStableBackendKind(BackendKind kind) noexcept;

} /* namespace backend */
} /* namespace veyra */

#endif /* VEYRA_BACKEND_BACKENDKIND_H */