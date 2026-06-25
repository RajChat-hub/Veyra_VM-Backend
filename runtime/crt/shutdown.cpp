/*
 * Veyra Runtime - Shutdown
 *
 * Runtime shutdown helpers for process-local cleanup.
 */

#include "veyra_runtime/runtime.h"

#include <atomic>
#include <cstdio>

/* ========================================================================= */
/* Internal shutdown state                                                   */
/* ========================================================================= */

namespace {

std::atomic<unsigned int> g_veyra_runtime_shutdown_count{0};

} /* anonymous namespace */

/* ========================================================================= */
/* Shutdown hooks                                                            */
/* ========================================================================= */

extern "C" void veyra_runtime_process_shutdown(
    veyra_runtime_context* context) {
    g_veyra_runtime_shutdown_count.fetch_add(1u, std::memory_order_relaxed);

    if (context != nullptr) {
        /*
         * Last-chance collection before shutdown.
         * Safe even if runtime chooses to ignore it internally.
         */
        (void)veyra_runtime_collect(context);
        veyra_runtime_shutdown(context);
    }
}

extern "C" unsigned int veyra_runtime_shutdown_count(void) {
    return g_veyra_runtime_shutdown_count.load(std::memory_order_relaxed);
}

/* ========================================================================= */
/* Public shutdown helpers                                                   */
/* ========================================================================= */

extern "C" void veyra_runtime_shutdown_safe(
    veyra_runtime_context** context_ptr) {
    if (context_ptr == nullptr || *context_ptr == nullptr) {
        return;
    }

    veyra_runtime_process_shutdown(*context_ptr);
    *context_ptr = nullptr;
}

extern "C" void veyra_runtime_shutdown_and_abort(
    veyra_runtime_context* context,
    const char* message) {
    if (context != nullptr) {
        if (message != nullptr && *message != '\0') {
            veyra_runtime_abort(context, message);
        } else {
            veyra_runtime_abort(context, "runtime aborted during shutdown");
        }

        /*
         * If abort returns for any reason, still attempt orderly shutdown.
         */
        veyra_runtime_process_shutdown(context);
    }

    std::fflush(stderr);
}

/* ========================================================================= */
/* Optional process-final cleanup hook                                       */
/* ========================================================================= */

extern "C" void veyra_runtime_shutdown_flush_diagnostics(void) {
    std::fflush(stdout);
    std::fflush(stderr);
}