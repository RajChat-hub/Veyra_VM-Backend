//===--- math.cpp - Veyra Runtime Core Math --------------------------------===//
//
// This source file is part of the SalesAutoMate(TM) Veyra project
//
// Copyright (C) 2025-2026 SalesAutoMate(TM) / Rajdeep Chatterjee
// Authors: Rajdeep Chatterjee, ChatGPT
//
//===----------------------------------------------------------------------===//
//
// Core math helpers for Veyra runtime.
//
// Goals:
//   - deterministic behavior
//   - no hidden UB
//   - safe arithmetic helpers (overflow-aware)
//   - thin wrappers over libc math where needed
//
//===----------------------------------------------------------------------===//

#include <cmath>
#include <cstdint>
#include <limits>

extern "C" {

/* ========================================================================= */
/* Basic arithmetic                                                          */
/* ========================================================================= */

int64_t veyra_rt_math_add_i64(int64_t a, int64_t b) {
  return a + b;
}

int64_t veyra_rt_math_sub_i64(int64_t a, int64_t b) {
  return a - b;
}

int64_t veyra_rt_math_mul_i64(int64_t a, int64_t b) {
  return a * b;
}

int64_t veyra_rt_math_div_i64(int64_t a, int64_t b) {
  return (b == 0) ? 0 : (a / b);
}

/* ========================================================================= */
/* Safe arithmetic (overflow detection)                                      */
/* ========================================================================= */

int veyra_rt_math_add_i64_checked(int64_t a, int64_t b, int64_t *out) {
#if defined(__GNUC__) || defined(__clang__)
  return !__builtin_add_overflow(a, b, out);
#else
  int64_t result = a + b;
  *out = result;
  if (((b > 0) && (result < a)) || ((b < 0) && (result > a))) {
    return 0;
  }
  return 1;
#endif
}

int veyra_rt_math_sub_i64_checked(int64_t a, int64_t b, int64_t *out) {
#if defined(__GNUC__) || defined(__clang__)
  return !__builtin_sub_overflow(a, b, out);
#else
  int64_t result = a - b;
  *out = result;
  if (((b < 0) && (result < a)) || ((b > 0) && (result > a))) {
    return 0;
  }
  return 1;
#endif
}

int veyra_rt_math_mul_i64_checked(int64_t a, int64_t b, int64_t *out) {
#if defined(__GNUC__) || defined(__clang__)
  return !__builtin_mul_overflow(a, b, out);
#else
  if (a == 0 || b == 0) {
    *out = 0;
    return 1;
  }
  int64_t result = a * b;
  *out = result;
  if (result / a != b) {
    return 0;
  }
  return 1;
#endif
}

/* ========================================================================= */
/* Floating point helpers                                                    */
/* ========================================================================= */

double veyra_rt_math_add_f64(double a, double b) {
  return a + b;
}

double veyra_rt_math_sub_f64(double a, double b) {
  return a - b;
}

double veyra_rt_math_mul_f64(double a, double b) {
  return a * b;
}

double veyra_rt_math_div_f64(double a, double b) {
  return (b == 0.0) ? 0.0 : (a / b);
}

/* ========================================================================= */
/* Common math functions                                                     */
/* ========================================================================= */

double veyra_rt_math_sqrt(double x) {
  return std::sqrt(x);
}

double veyra_rt_math_pow(double base, double exp) {
  return std::pow(base, exp);
}

double veyra_rt_math_sin(double x) {
  return std::sin(x);
}

double veyra_rt_math_cos(double x) {
  return std::cos(x);
}

double veyra_rt_math_tan(double x) {
  return std::tan(x);
}

double veyra_rt_math_log(double x) {
  return std::log(x);
}

double veyra_rt_math_log10(double x) {
  return std::log10(x);
}

double veyra_rt_math_exp(double x) {
  return std::exp(x);
}

/* ========================================================================= */
/* Utility helpers                                                           */
/* ========================================================================= */

int64_t veyra_rt_math_abs_i64(int64_t x) {
  return (x < 0) ? -x : x;
}

double veyra_rt_math_abs_f64(double x) {
  return std::fabs(x);
}

int64_t veyra_rt_math_min_i64(int64_t a, int64_t b) {
  return (a < b) ? a : b;
}

int64_t veyra_rt_math_max_i64(int64_t a, int64_t b) {
  return (a > b) ? a : b;
}

double veyra_rt_math_min_f64(double a, double b) {
  return (a < b) ? a : b;
}

double veyra_rt_math_max_f64(double a, double b) {
  return (a > b) ? a : b;
}

/* ========================================================================= */
/* Clamp                                                                     */
/* ========================================================================= */

int64_t veyra_rt_math_clamp_i64(int64_t v, int64_t min, int64_t max) {
  if (v < min) return min;
  if (v > max) return max;
  return v;
}

double veyra_rt_math_clamp_f64(double v, double min, double max) {
  if (v < min) return min;
  if (v > max) return max;
  return v;
}

/* ========================================================================= */
/* NaN / Inf checks                                                          */
/* ========================================================================= */

int veyra_rt_math_is_nan(double x) {
  return std::isnan(x) ? 1 : 0;
}

int veyra_rt_math_is_inf(double x) {
  return std::isinf(x) ? 1 : 0;
}

/* ========================================================================= */
/* Constants                                                                 */
/* ========================================================================= */

double veyra_rt_math_pi(void) {
  return 3.14159265358979323846;
}

double veyra_rt_math_e(void) {
  return 2.71828182845904523536;
}

} // extern "C"