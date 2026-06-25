/*
 * Veyra Runtime - Startup
 *
 * Runtime bootstrap helpers for process-local startup.
 */

#include "veyra_runtime/runtime.h"

#include <atomic>
#include <cstdio>

/* ========================================================================= */
/* Internal startup state                                                    */
/* ========================================================================= */

namespace {

std::atomic<unsigned int> g_veyra_runtime_startup_count{0};

} /* anonymous namespace */

/* ========================================================================= */
/* Startup hooks                                                             */
/* ========================================================================= */

extern "C" int veyra_runtime_process_startup(void) {
    g_veyra_runtime_startup_count.fetch_add(1u, std::memory_order_relaxed);
    return 1;
}

extern "C" void veyra_runtime_process_shutdown_prepare(void) {
    const unsigned int count =
        g_veyra_runtime_startup_count.load(std::memory_order_relaxed);

    (void)count;
}

/* ========================================================================= */
/* Optional CRT constructor hooks                                            */
/* ========================================================================= */

#if defined(__GNUC__) || defined(__clang__)

__attribute__((constructor))
static void veyra_runtime_ctor_startup(void) {
    (void)veyra_runtime_process_startup();
}

__attribute__((destructor))
static void veyra_runtime_dtor_prepare(void) {
    veyra_runtime_process_shutdown_prepare();
}

#endif

/* ========================================================================= */
/* Public bootstrap helpers                                                  */
/* ========================================================================= */

extern "C" int veyra_runtime_startup_initialize(
    veyra_runtime_context** out_context) {
    if (out_context == nullptr) {
        return 0;
    }

    veyra_runtime_config config = veyra_runtime_default_config();
    return veyra_runtime_status_success(
        veyra_runtime_initialize(out_context, &config));
}

extern "C" int veyra_runtime_startup_initialize_with_config(
    veyra_runtime_context** out_context,
    const veyra_runtime_config* config) {
    if (out_context == nullptr || config == nullptr) {
        return 0;
    }

    return veyra_runtime_status_success(
        veyra_runtime_initialize(out_context, config));
}

extern "C" void veyra_runtime_startup_shutdown(
    veyra_runtime_context* context) {
    if (context != nullptr) {
        veyra_runtime_shutdown(context);
    }
}