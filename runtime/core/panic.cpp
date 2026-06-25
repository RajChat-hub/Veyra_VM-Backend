//===--- panic.cpp - Veyra Runtime Panic C ABI -----------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Runtime implementation for the stable C-facing panic ABI.
//
// This file provides:
//   - panic lifecycle
//   - panic stats/state tracking
//   - handler registration
//   - panic builder helpers
//   - panic raising / dispatch
//   - default reporting
//   - generated-code convenience entry points
//
//===----------------------------------------------------------------------===//

#include "veyra_runtime/panic.h"

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#ifndef SIGTRAP
#define SIGTRAP SIGABRT
#endif

namespace {

using HandlerFn = veyra_rt_panic_handler_fn;

struct PanicSystemState {
  std::atomic<int> initialized{0};

  HandlerFn handler = nullptr;
  void *handler_user_data = nullptr;

  int abort_on_fatal = 1;
  int capture_backtrace = 1;

  std::atomic<std::uint64_t> panic_count{0};
  std::atomic<std::uint64_t> fatal_panic_count{0};
  std::atomic<std::uint64_t> recoverable_panic_count{0};
  std::atomic<std::uint64_t> handled_panic_count{0};
  std::atomic<std::uint64_t> unhandled_panic_count{0};

  std::atomic<std::uint32_t> last_status{VEYRA_RT_PANIC_STATUS_OK};

  veyra_rt_panic_info last_info{};
  veyra_rt_panic_result last_result{};

  std::string owned_module_name;
  std::string owned_function_name;
  std::string owned_file_path;
  std::string owned_message;
  std::string owned_detail;

  std::string last_result_message;

  void clear_owned_info_strings() {
    owned_module_name.clear();
    owned_function_name.clear();
    owned_file_path.clear();
    owned_message.clear();
    owned_detail.clear();

    last_info.module_name = nullptr;
    last_info.function_name = nullptr;
    last_info.file_path = nullptr;
    last_info.payload.message = nullptr;
    last_info.payload.detail = nullptr;
  }

  void copy_info(const veyra_rt_panic_info &info) {
    last_info = info;

    clear_owned_info_strings();

    if (info.module_name) {
      owned_module_name = info.module_name;
      last_info.module_name = owned_module_name.c_str();
    }

    if (info.function_name) {
      owned_function_name = info.function_name;
      last_info.function_name = owned_function_name.c_str();
    }

    if (info.file_path) {
      owned_file_path = info.file_path;
      last_info.file_path = owned_file_path.c_str();
    }

    if (info.payload.message) {
      owned_message = info.payload.message;
      last_info.payload.message = owned_message.c_str();
    }

    if (info.payload.detail) {
      owned_detail = info.payload.detail;
      last_info.payload.detail = owned_detail.c_str();
    }
  }

  void copy_result(const veyra_rt_panic_result &result) {
    last_result = result;
    last_result_message.clear();

    if (result.message) {
      last_result_message = result.message;
      last_result.message = last_result_message.c_str();
    } else {
      last_result.message = nullptr;
    }
  }
};

PanicSystemState &state() {
  static PanicSystemState s;
  return s;
}

const char *safe_text(const char *text) {
  return text ? text : "";
}

bool is_valid_kind(std::uint32_t kind) {
  return kind >= VEYRA_RT_PANIC_KIND_GENERIC &&
         kind <= VEYRA_RT_PANIC_KIND_USER;
}

bool is_valid_severity(std::uint32_t severity) {
  return severity >= VEYRA_RT_PANIC_SEVERITY_RECOVERABLE &&
         severity <= VEYRA_RT_PANIC_SEVERITY_FATAL;
}

bool is_valid_action(std::uint32_t action) {
  return action >= VEYRA_RT_PANIC_ACTION_IGNORE &&
         action <= VEYRA_RT_PANIC_ACTION_CUSTOM;
}

void print_frame(FILE *stream,
                 const veyra_rt_panic_frame &frame,
                 std::uint32_t index) {
  if (!stream) {
    return;
  }

  std::fprintf(stream, "  #%u ", index);

  if (frame.function_name && frame.function_name[0] != '\0') {
    std::fprintf(stream, "%s", frame.function_name);
  } else {
    std::fprintf(stream, "<unknown>");
  }

  if (frame.file_path && frame.file_path[0] != '\0') {
    std::fprintf(stream, " at %s", frame.file_path);
    if (frame.line != 0) {
      std::fprintf(stream, ":%u", frame.line);
      if (frame.column != 0) {
        std::fprintf(stream, ":%u", frame.column);
      }
    }
  }

  if (frame.instruction_address != 0) {
    std::fprintf(stream,
                 " [pc=0x%zx]",
                 static_cast<std::size_t>(frame.instruction_address));
  }

  std::fprintf(stream, "\n");
}

void default_report(const veyra_rt_panic_info &info) {
  std::FILE *stream = stderr;

  std::fprintf(stream,
               "veyra runtime panic: kind=%s severity=%s action=%s\n",
               veyra_rt_panic_kind_name(info.kind),
               veyra_rt_panic_severity_name(info.severity),
               veyra_rt_panic_action_name(info.recommended_action));

  if (info.payload.message && info.payload.message[0] != '\0') {
    std::fprintf(stream, "  message: %s\n", info.payload.message);
  }

  if (info.payload.detail && info.payload.detail[0] != '\0') {
    std::fprintf(stream, "  detail: %s\n", info.payload.detail);
  }

  if (info.module_name && info.module_name[0] != '\0') {
    std::fprintf(stream, "  module: %s\n", info.module_name);
  }

  if (info.function_name && info.function_name[0] != '\0') {
    std::fprintf(stream, "  function: %s\n", info.function_name);
  }

  if (info.file_path && info.file_path[0] != '\0') {
    std::fprintf(stream, "  location: %s", info.file_path);
    if (info.line != 0) {
      std::fprintf(stream, ":%u", info.line);
      if (info.column != 0) {
        std::fprintf(stream, ":%u", info.column);
      }
    }
    std::fprintf(stream, "\n");
  }

  if (info.payload.has_integer_value) {
    std::fprintf(stream,
                 "  integer_value: %lld\n",
                 static_cast<long long>(info.payload.integer_value));
  }

  if (info.payload.has_unsigned_value) {
    std::fprintf(stream,
                 "  unsigned_value: %llu\n",
                 static_cast<unsigned long long>(info.payload.unsigned_value));
  }

  if (info.payload.has_address_value) {
    std::fprintf(stream,
                 "  address_value: 0x%zx\n",
                 static_cast<std::size_t>(info.payload.address_value));
  }

  if (info.frames && info.frame_count != 0) {
    std::fprintf(stream, "  backtrace:\n");
    const std::uint32_t count =
        info.frame_count > VEYRA_RT_PANIC_MAX_FRAMES
            ? VEYRA_RT_PANIC_MAX_FRAMES
            : info.frame_count;
    for (std::uint32_t i = 0; i < count; ++i) {
      print_frame(stream, info.frames[i], i);
    }
  }

  std::fflush(stream);
}

veyra_rt_panic_result make_result(std::uint32_t handled,
                                  std::uint32_t action_taken,
                                  std::uint32_t status,
                                  const char *message) {
  veyra_rt_panic_result result{};
  result.handled = handled;
  result.action_taken = action_taken;
  result.status = status;
  result.message = message;
  return result;
}

[[noreturn]] void perform_terminal_action(const veyra_rt_panic_info *info,
                                          std::uint32_t action) {
  switch (action) {
  case VEYRA_RT_PANIC_ACTION_TRAP:
    default_report(*info);
#if defined(_MSC_VER)
    __debugbreak();
    std::abort();
#else
    std::raise(SIGTRAP);
    std::abort();
#endif
    break;

  case VEYRA_RT_PANIC_ACTION_ABORT:
  default:
    default_report(*info);
    std::abort();
  }
}

void update_stats_for_panic(const veyra_rt_panic_info &info,
                            bool handled) {
  PanicSystemState &s = state();
  ++s.panic_count;

  if (info.severity == VEYRA_RT_PANIC_SEVERITY_FATAL) {
    ++s.fatal_panic_count;
  } else if (info.severity == VEYRA_RT_PANIC_SEVERITY_RECOVERABLE) {
    ++s.recoverable_panic_count;
  }

  if (handled) {
    ++s.handled_panic_count;
  } else {
    ++s.unhandled_panic_count;
  }
}

const char *fallback_result_message(std::uint32_t status) {
  switch (status) {
  case VEYRA_RT_PANIC_STATUS_OK:
    return "panic handled";
  case VEYRA_RT_PANIC_STATUS_INVALID_ARGUMENT:
    return "invalid panic argument";
  case VEYRA_RT_PANIC_STATUS_HANDLER_REJECTED:
    return "panic handler rejected panic";
  case VEYRA_RT_PANIC_STATUS_UNHANDLED:
    return "panic was unhandled";
  case VEYRA_RT_PANIC_STATUS_ABORTED:
    return "panic aborted execution";
  case VEYRA_RT_PANIC_STATUS_TRAPPED:
    return "panic trapped execution";
  case VEYRA_RT_PANIC_STATUS_INTERNAL_ERROR:
  default:
    return "panic internal error";
  }
}

} // namespace

extern "C" {

/* ========================================================================= */
/* Query helpers                                                             */
/* ========================================================================= */

VEYRA_RUNTIME_API const char *VEYRA_RUNTIME_CALL
veyra_rt_panic_kind_name(uint32_t kind) {
  switch (kind) {
  case VEYRA_RT_PANIC_KIND_GENERIC: return "generic";
  case VEYRA_RT_PANIC_KIND_ASSERTION_FAILED: return "assertion-failed";
  case VEYRA_RT_PANIC_KIND_UNREACHABLE: return "unreachable";
  case VEYRA_RT_PANIC_KIND_NULL_DEREFERENCE: return "null-dereference";
  case VEYRA_RT_PANIC_KIND_INDEX_OUT_OF_BOUNDS: return "index-out-of-bounds";
  case VEYRA_RT_PANIC_KIND_SLICE_OUT_OF_BOUNDS: return "slice-out-of-bounds";
  case VEYRA_RT_PANIC_KIND_DIVISION_BY_ZERO: return "division-by-zero";
  case VEYRA_RT_PANIC_KIND_ARITHMETIC_OVERFLOW: return "arithmetic-overflow";
  case VEYRA_RT_PANIC_KIND_INVALID_CAST: return "invalid-cast";
  case VEYRA_RT_PANIC_KIND_INVALID_STATE: return "invalid-state";
  case VEYRA_RT_PANIC_KIND_ALLOCATION_FAILURE: return "allocation-failure";
  case VEYRA_RT_PANIC_KIND_NOT_IMPLEMENTED: return "not-implemented";
  case VEYRA_RT_PANIC_KIND_USER: return "user";
  case VEYRA_RT_PANIC_KIND_INVALID:
  default:
    return "invalid";
  }
}

VEYRA_RUNTIME_API const char *VEYRA_RUNTIME_CALL
veyra_rt_panic_severity_name(uint32_t severity) {
  switch (severity) {
  case VEYRA_RT_PANIC_SEVERITY_RECOVERABLE: return "recoverable";
  case VEYRA_RT_PANIC_SEVERITY_FATAL: return "fatal";
  case VEYRA_RT_PANIC_SEVERITY_INVALID:
  default:
    return "invalid";
  }
}

VEYRA_RUNTIME_API const char *VEYRA_RUNTIME_CALL
veyra_rt_panic_action_name(uint32_t action) {
  switch (action) {
  case VEYRA_RT_PANIC_ACTION_IGNORE: return "ignore";
  case VEYRA_RT_PANIC_ACTION_REPORT: return "report";
  case VEYRA_RT_PANIC_ACTION_ABORT: return "abort";
  case VEYRA_RT_PANIC_ACTION_TRAP: return "trap";
  case VEYRA_RT_PANIC_ACTION_THROW_LIKE: return "throw-like";
  case VEYRA_RT_PANIC_ACTION_CUSTOM: return "custom";
  case VEYRA_RT_PANIC_ACTION_INVALID:
  default:
    return "invalid";
  }
}

VEYRA_RUNTIME_API const char *VEYRA_RUNTIME_CALL
veyra_rt_panic_status_message(uint32_t status) {
  return fallback_result_message(status);
}

/* ========================================================================= */
/* Lifecycle / configuration                                                 */
/* ========================================================================= */

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_system_initialize(void) {
  PanicSystemState &s = state();
  s.initialized.store(1);
  s.last_status.store(VEYRA_RT_PANIC_STATUS_OK);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_system_shutdown(void) {
  PanicSystemState &s = state();
  s.handler = nullptr;
  s.handler_user_data = nullptr;
  s.initialized.store(0);
}

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_system_initialized(void) {
  return state().initialized.load() != 0 ? 1 : 0;
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_reset_stats(void) {
  PanicSystemState &s = state();
  s.panic_count.store(0);
  s.fatal_panic_count.store(0);
  s.recoverable_panic_count.store(0);
  s.handled_panic_count.store(0);
  s.unhandled_panic_count.store(0);
  s.last_status.store(VEYRA_RT_PANIC_STATUS_OK);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_set_handler(veyra_rt_panic_handler_fn handler,
                           void *user_data) {
  PanicSystemState &s = state();
  s.handler = handler;
  s.handler_user_data = user_data;
}

VEYRA_RUNTIME_API veyra_rt_panic_handler_fn VEYRA_RUNTIME_CALL
veyra_rt_panic_get_handler(void) {
  return state().handler;
}

VEYRA_RUNTIME_API void *VEYRA_RUNTIME_CALL
veyra_rt_panic_get_handler_user_data(void) {
  return state().handler_user_data;
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_set_abort_on_fatal(int enabled) {
  state().abort_on_fatal = enabled ? 1 : 0;
}

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_get_abort_on_fatal(void) {
  return state().abort_on_fatal;
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_set_capture_backtrace(int enabled) {
  state().capture_backtrace = enabled ? 1 : 0;
}

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_get_capture_backtrace(void) {
  return state().capture_backtrace;
}

/* ========================================================================= */
/* State access                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API struct veyra_rt_panic_stats VEYRA_RUNTIME_CALL
veyra_rt_panic_get_stats(void) {
  PanicSystemState &s = state();
  veyra_rt_panic_stats stats{};
  stats.panic_count = s.panic_count.load();
  stats.fatal_panic_count = s.fatal_panic_count.load();
  stats.recoverable_panic_count = s.recoverable_panic_count.load();
  stats.handled_panic_count = s.handled_panic_count.load();
  stats.unhandled_panic_count = s.unhandled_panic_count.load();
  return stats;
}

VEYRA_RUNTIME_API uint64_t VEYRA_RUNTIME_CALL
veyra_rt_panic_get_count(void) {
  return state().panic_count.load();
}

VEYRA_RUNTIME_API uint32_t VEYRA_RUNTIME_CALL
veyra_rt_panic_get_last_status(void) {
  return state().last_status.load();
}

VEYRA_RUNTIME_API const struct veyra_rt_panic_info *VEYRA_RUNTIME_CALL
veyra_rt_panic_get_last_info(void) {
  return &state().last_info;
}

VEYRA_RUNTIME_API const struct veyra_rt_panic_result *VEYRA_RUNTIME_CALL
veyra_rt_panic_get_last_result(void) {
  return &state().last_result;
}

/* ========================================================================= */
/* Validation helpers                                                        */
/* ========================================================================= */

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_info_is_valid(const struct veyra_rt_panic_info *info) {
  if (!info) {
    return 0;
  }

  if (!is_valid_kind(info->kind)) {
    return 0;
  }

  if (!is_valid_severity(info->severity)) {
    return 0;
  }

  if (!is_valid_action(info->recommended_action)) {
    return 0;
  }

  if (info->frame_count > 0 && info->frames == nullptr) {
    return 0;
  }

  if (info->frame_count > VEYRA_RT_PANIC_MAX_FRAMES) {
    return 0;
  }

  return 1;
}

VEYRA_RUNTIME_API int VEYRA_RUNTIME_CALL
veyra_rt_panic_result_handled(const struct veyra_rt_panic_result *result) {
  return (result && result->handled) ? 1 : 0;
}

/* ========================================================================= */
/* Builder helpers                                                           */
/* ========================================================================= */

VEYRA_RUNTIME_API struct veyra_rt_panic_payload VEYRA_RUNTIME_CALL
veyra_rt_make_panic_payload(const char *message,
                            const char *detail) {
  veyra_rt_panic_payload payload{};
  payload.message = message;
  payload.detail = detail;
  return payload;
}

VEYRA_RUNTIME_API struct veyra_rt_panic_info VEYRA_RUNTIME_CALL
veyra_rt_make_panic_info(uint32_t kind,
                         uint32_t severity,
                         uint32_t recommended_action,
                         const char *message) {
  veyra_rt_panic_info info{};
  info.kind = kind;
  info.severity = severity;
  info.recommended_action = recommended_action;
  info.flags = 0u;
  info.payload = veyra_rt_make_panic_payload(message, nullptr);

  if (message && message[0] != '\0') {
    info.flags |= VEYRA_RT_PANIC_FLAG_HAS_PAYLOAD;
  }

  return info;
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_module(struct veyra_rt_panic_info *info,
                               const char *module_name) {
  if (!info) {
    return;
  }

  info->module_name = module_name;
  if (module_name && module_name[0] != '\0') {
    info->flags |= VEYRA_RT_PANIC_FLAG_HAS_MODULE_NAME;
  }
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_function(struct veyra_rt_panic_info *info,
                                 const char *function_name) {
  if (!info) {
    return;
  }

  info->function_name = function_name;
  if (function_name && function_name[0] != '\0') {
    info->flags |= VEYRA_RT_PANIC_FLAG_HAS_FUNCTION_NAME;
  }
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_location(struct veyra_rt_panic_info *info,
                                 const char *file_path,
                                 uint32_t line,
                                 uint32_t column) {
  if (!info) {
    return;
  }

  info->file_path = file_path;
  info->line = line;
  info->column = column;

  if ((file_path && file_path[0] != '\0') || line != 0 || column != 0) {
    info->flags |= VEYRA_RT_PANIC_FLAG_HAS_LOCATION;
  }
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_info_set_frames(struct veyra_rt_panic_info *info,
                               const struct veyra_rt_panic_frame *frames,
                               uint32_t frame_count) {
  if (!info) {
    return;
  }

  if (frame_count > VEYRA_RT_PANIC_MAX_FRAMES) {
    frame_count = VEYRA_RT_PANIC_MAX_FRAMES;
  }

  info->frames = frames;
  info->frame_count = frame_count;

  if (frames != nullptr && frame_count != 0) {
    info->flags |= VEYRA_RT_PANIC_FLAG_HAS_BACKTRACE;
  }
}

/* ========================================================================= */
/* Panic dispatch                                                            */
/* ========================================================================= */

VEYRA_RUNTIME_API struct veyra_rt_panic_result VEYRA_RUNTIME_CALL
veyra_rt_panic_raise(const struct veyra_rt_panic_info *info) {
  PanicSystemState &s = state();

  if (!veyra_rt_panic_system_initialized()) {
    veyra_rt_panic_system_initialize();
  }

  if (!veyra_rt_panic_info_is_valid(info)) {
    s.last_status.store(VEYRA_RT_PANIC_STATUS_INVALID_ARGUMENT);

    veyra_rt_panic_result result =
        make_result(0,
                    VEYRA_RT_PANIC_ACTION_INVALID,
                    VEYRA_RT_PANIC_STATUS_INVALID_ARGUMENT,
                    "invalid panic info");
    s.copy_result(result);
    return s.last_result;
  }

  s.copy_info(*info);

  veyra_rt_panic_result result{};

  if (s.handler) {
    result = s.handler(&s.last_info, s.handler_user_data);

    if (!result.message) {
      result.message = fallback_result_message(result.status);
    }

    const bool handled = result.handled != 0;
    update_stats_for_panic(s.last_info, handled);

    if (handled) {
      if (result.status == VEYRA_RT_PANIC_STATUS_OK) {
        s.last_status.store(VEYRA_RT_PANIC_STATUS_OK);
      } else {
        s.last_status.store(result.status);
      }
    } else {
      if (result.status == VEYRA_RT_PANIC_STATUS_OK) {
        result.status = VEYRA_RT_PANIC_STATUS_HANDLER_REJECTED;
      }
      s.last_status.store(result.status);
    }

    s.copy_result(result);

    const bool must_abort =
        (s.last_info.severity == VEYRA_RT_PANIC_SEVERITY_FATAL) &&
        s.abort_on_fatal &&
        (result.action_taken == VEYRA_RT_PANIC_ACTION_ABORT ||
         result.action_taken == VEYRA_RT_PANIC_ACTION_TRAP);

    if (must_abort) {
      perform_terminal_action(&s.last_info, result.action_taken);
    }

    return s.last_result;
  }

  default_report(s.last_info);

  const bool fatal =
      s.last_info.severity == VEYRA_RT_PANIC_SEVERITY_FATAL;

  update_stats_for_panic(s.last_info, false);

  result.handled = 0;
  result.action_taken = s.last_info.recommended_action;
  result.status = fatal ? VEYRA_RT_PANIC_STATUS_ABORTED
                        : VEYRA_RT_PANIC_STATUS_UNHANDLED;
  result.message =
      s.last_info.payload.message && s.last_info.payload.message[0] != '\0'
          ? s.last_info.payload.message
          : fallback_result_message(result.status);

  s.last_status.store(result.status);
  s.copy_result(result);

  if (fatal && s.abort_on_fatal) {
    perform_terminal_action(&s.last_info, s.last_info.recommended_action);
  }

  return s.last_result;
}

VEYRA_RUNTIME_API struct veyra_rt_panic_result VEYRA_RUNTIME_CALL
veyra_rt_panic_raise_message(uint32_t kind,
                             const char *message) {
  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(kind,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               message);
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED;
  return veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API struct veyra_rt_panic_result VEYRA_RUNTIME_CALL
veyra_rt_panic_raise_at(uint32_t kind,
                        const char *message,
                        const char *file_path,
                        uint32_t line,
                        uint32_t column) {
  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(kind,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               message);
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED;
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  return veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_abort(const struct veyra_rt_panic_info *info) {
  if (info) {
    PanicSystemState &s = state();
    s.copy_info(*info);
    s.last_status.store(VEYRA_RT_PANIC_STATUS_ABORTED);
    default_report(s.last_info);
  }
  std::abort();
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_trap(const struct veyra_rt_panic_info *info) {
  if (info) {
    PanicSystemState &s = state();
    s.copy_info(*info);
    s.last_status.store(VEYRA_RT_PANIC_STATUS_TRAPPED);
    default_report(s.last_info);
  }

#if defined(_MSC_VER)
  __debugbreak();
  std::abort();
#else
  std::raise(SIGTRAP);
  std::abort();
#endif
}

/* ========================================================================= */
/* Convenience runtime entry points used by generated code                   */
/* ========================================================================= */

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_assert_failed(const char *expression_text,
                             const char *message,
                             const char *file_path,
                             uint32_t line,
                             uint32_t column,
                             const char *function_name) {
  std::string full = "assertion failed";
  if (expression_text && expression_text[0] != '\0') {
    full += ": ";
    full += expression_text;
  }
  if (message && message[0] != '\0') {
    full += " - ";
    full += message;
  }

  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_ASSERTION_FAILED,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               full.c_str());
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  (void)veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_null_dereference(const char *file_path,
                                uint32_t line,
                                uint32_t column,
                                const char *function_name) {
  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_NULL_DEREFERENCE,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               "null dereference");
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  (void)veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_index_out_of_bounds(uint64_t index_value,
                                   uint64_t bound_value,
                                   const char *file_path,
                                   uint32_t line,
                                   uint32_t column,
                                   const char *function_name) {
  std::string msg = "index out of bounds";

  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_INDEX_OUT_OF_BOUNDS,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               msg.c_str());
  info.payload.unsigned_value = index_value;
  info.payload.has_unsigned_value = 1;
  info.flags |= VEYRA_RT_PANIC_FLAG_HAS_PAYLOAD |
                VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  info.payload.detail = "index exceeds valid bound";
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);

  (void)bound_value;
  (void)veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_slice_out_of_bounds(uint64_t index_value,
                                   uint64_t size_value,
                                   const char *file_path,
                                   uint32_t line,
                                   uint32_t column,
                                   const char *function_name) {
  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_SLICE_OUT_OF_BOUNDS,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               "slice index out of bounds");
  info.payload.unsigned_value = index_value;
  info.payload.has_unsigned_value = 1;
  info.flags |= VEYRA_RT_PANIC_FLAG_HAS_PAYLOAD |
                VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  info.payload.detail = "slice index exceeds slice size";
  (void)size_value;
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  (void)veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_division_by_zero(const char *file_path,
                                uint32_t line,
                                uint32_t column,
                                const char *function_name) {
  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_DIVISION_BY_ZERO,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               "division by zero");
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  (void)veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_arithmetic_overflow(const char *operation_name,
                                   const char *file_path,
                                   uint32_t line,
                                   uint32_t column,
                                   const char *function_name) {
  std::string msg = "arithmetic overflow";
  if (operation_name && operation_name[0] != '\0') {
    msg += " during ";
    msg += operation_name;
  }

  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_ARITHMETIC_OVERFLOW,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               msg.c_str());
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  (void)veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_unreachable(const char *message,
                           const char *file_path,
                           uint32_t line,
                           uint32_t column,
                           const char *function_name) {
  const char *msg =
      (message && message[0] != '\0') ? message : "entered unreachable code";

  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_UNREACHABLE,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               msg);
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  (void)veyra_rt_panic_raise(&info);
}

VEYRA_RUNTIME_API void VEYRA_RUNTIME_CALL
veyra_rt_panic_not_implemented(const char *feature_name,
                               const char *file_path,
                               uint32_t line,
                               uint32_t column,
                               const char *function_name) {
  std::string msg = "not implemented";
  if (feature_name && feature_name[0] != '\0') {
    msg += ": ";
    msg += feature_name;
  }

  veyra_rt_panic_info info =
      veyra_rt_make_panic_info(VEYRA_RT_PANIC_KIND_NOT_IMPLEMENTED,
                               VEYRA_RT_PANIC_SEVERITY_FATAL,
                               VEYRA_RT_PANIC_ACTION_ABORT,
                               msg.c_str());
  info.flags |= VEYRA_RT_PANIC_FLAG_RUNTIME_GENERATED |
                VEYRA_RT_PANIC_FLAG_USER_VISIBLE;
  veyra_rt_panic_info_set_function(&info, function_name);
  veyra_rt_panic_info_set_location(&info, file_path, line, column);
  (void)veyra_rt_panic_raise(&info);
}

} // extern "C"
