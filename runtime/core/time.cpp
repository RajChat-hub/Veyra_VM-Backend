//===--- time.cpp - Veyra Runtime Core Time --------------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Core time helpers for Veyra runtime.
//
// Goals:
//   - deterministic, portable C ABI friendly implementation
//   - wall-clock and monotonic time access
//   - simple sleeping helpers
//   - timestamp decomposition helpers
//
//===----------------------------------------------------------------------===//

#include <cstdint>
#include <ctime>
#include <chrono>
#include <thread>

#if defined(_WIN32)
#  define NOMINMAX
#  include <windows.h>
#endif

extern "C" {

/* ========================================================================= */
/* Basic timestamps                                                          */
/* ========================================================================= */

std::int64_t veyra_rt_time_unix_seconds(void) {
  return static_cast<std::int64_t>(std::time(nullptr));
}

std::int64_t veyra_rt_time_unix_millis(void) {
  const auto now =
      std::chrono::system_clock::now().time_since_epoch();
  return static_cast<std::int64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
}

std::int64_t veyra_rt_time_unix_micros(void) {
  const auto now =
      std::chrono::system_clock::now().time_since_epoch();
  return static_cast<std::int64_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(now).count());
}

std::int64_t veyra_rt_time_unix_nanos(void) {
  const auto now =
      std::chrono::system_clock::now().time_since_epoch();
  return static_cast<std::int64_t>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
}

/* ========================================================================= */
/* Monotonic clock                                                           */
/* ========================================================================= */

std::int64_t veyra_rt_time_monotonic_millis(void) {
  const auto now =
      std::chrono::steady_clock::now().time_since_epoch();
  return static_cast<std::int64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
}

std::int64_t veyra_rt_time_monotonic_micros(void) {
  const auto now =
      std::chrono::steady_clock::now().time_since_epoch();
  return static_cast<std::int64_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(now).count());
}

std::int64_t veyra_rt_time_monotonic_nanos(void) {
  const auto now =
      std::chrono::steady_clock::now().time_since_epoch();
  return static_cast<std::int64_t>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
}

/* ========================================================================= */
/* Sleep helpers                                                             */
/* ========================================================================= */

void veyra_rt_time_sleep_millis(std::uint64_t millis) {
  std::this_thread::sleep_for(std::chrono::milliseconds(millis));
}

void veyra_rt_time_sleep_micros(std::uint64_t micros) {
  std::this_thread::sleep_for(std::chrono::microseconds(micros));
}

void veyra_rt_time_sleep_seconds(std::uint64_t seconds) {
  std::this_thread::sleep_for(std::chrono::seconds(seconds));
}

/* ========================================================================= */
/* Broken-down time helpers                                                  */
/* ========================================================================= */

static bool veyra_rt_time_fill_tm_local(std::int64_t unix_seconds,
                                        std::tm *out_tm) {
  if (out_tm == nullptr) {
    return false;
  }

  const std::time_t value = static_cast<std::time_t>(unix_seconds);

#if defined(_WIN32)
  return localtime_s(out_tm, &value) == 0;
#else
  return localtime_r(&value, out_tm) != nullptr;
#endif
}

static bool veyra_rt_time_fill_tm_utc(std::int64_t unix_seconds,
                                      std::tm *out_tm) {
  if (out_tm == nullptr) {
    return false;
  }

  const std::time_t value = static_cast<std::time_t>(unix_seconds);

#if defined(_WIN32)
  return gmtime_s(out_tm, &value) == 0;
#else
  return gmtime_r(&value, out_tm) != nullptr;
#endif
}

int veyra_rt_time_local_year(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_local(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_year + 1900;
}

int veyra_rt_time_local_month(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_local(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_mon + 1;
}

int veyra_rt_time_local_day(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_local(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_mday;
}

int veyra_rt_time_local_hour(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_local(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_hour;
}

int veyra_rt_time_local_minute(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_local(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_min;
}

int veyra_rt_time_local_second(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_local(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_sec;
}

int veyra_rt_time_local_weekday(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_local(unix_seconds, &tm_value)) {
    return -1;
  }
  return tm_value.tm_wday;
}

int veyra_rt_time_utc_year(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_utc(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_year + 1900;
}

int veyra_rt_time_utc_month(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_utc(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_mon + 1;
}

int veyra_rt_time_utc_day(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_utc(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_mday;
}

int veyra_rt_time_utc_hour(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_utc(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_hour;
}

int veyra_rt_time_utc_minute(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_utc(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_min;
}

int veyra_rt_time_utc_second(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_utc(unix_seconds, &tm_value)) {
    return 0;
  }
  return tm_value.tm_sec;
}

int veyra_rt_time_utc_weekday(std::int64_t unix_seconds) {
  std::tm tm_value {};
  if (!veyra_rt_time_fill_tm_utc(unix_seconds, &tm_value)) {
    return -1;
  }
  return tm_value.tm_wday;
}

/* ========================================================================= */
/* High-resolution timer frequency helpers                                   */
/* ========================================================================= */

std::int64_t veyra_rt_time_highres_ticks(void) {
#if defined(_WIN32)
  LARGE_INTEGER counter;
  if (QueryPerformanceCounter(&counter) == 0) {
    return 0;
  }
  return static_cast<std::int64_t>(counter.QuadPart);
#else
  const auto now =
      std::chrono::steady_clock::now().time_since_epoch();
  return static_cast<std::int64_t>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
#endif
}

std::int64_t veyra_rt_time_highres_frequency(void) {
#if defined(_WIN32)
  LARGE_INTEGER frequency;
  if (QueryPerformanceFrequency(&frequency) == 0) {
    return 0;
  }
  return static_cast<std::int64_t>(frequency.QuadPart);
#else
  return 1000000000LL;
#endif
}

} // extern "C"