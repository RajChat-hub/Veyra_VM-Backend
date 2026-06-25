#ifndef VEYRA_RUNTIME_VALUE_H
#define VEYRA_RUNTIME_VALUE_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include <stdint.h>

#ifndef VEYRA_RUNTIME_API
#  if defined(_WIN32) && defined(VEYRA_RUNTIME_BUILD_SHARED)
#    define VEYRA_RUNTIME_API __declspec(dllexport)
#  elif defined(_WIN32) && defined(VEYRA_RUNTIME_USE_SHARED)
#    define VEYRA_RUNTIME_API __declspec(dllimport)
#  else
#    define VEYRA_RUNTIME_API
#  endif
#endif



#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* Forward declarations                                                      */
/* ========================================================================= */

typedef struct veyra_runtime_object veyra_runtime_object;

/* ========================================================================= */
/* Value kind                                                                */
/* ========================================================================= */

typedef enum veyra_value_kind {
    VEYRA_VALUE_KIND_INVALID = 0,
    VEYRA_VALUE_KIND_VOID,
    VEYRA_VALUE_KIND_BOOL,
    VEYRA_VALUE_KIND_I8,
    VEYRA_VALUE_KIND_I16,
    VEYRA_VALUE_KIND_I32,
    VEYRA_VALUE_KIND_I64,
    VEYRA_VALUE_KIND_U8,
    VEYRA_VALUE_KIND_U16,
    VEYRA_VALUE_KIND_U32,
    VEYRA_VALUE_KIND_U64,
    VEYRA_VALUE_KIND_F32,
    VEYRA_VALUE_KIND_F64,
    VEYRA_VALUE_KIND_OBJECT_REF,
    VEYRA_VALUE_KIND_STRING_REF,
    VEYRA_VALUE_KIND_FUNCTION_REF,
    VEYRA_VALUE_KIND_TYPE_REF,
    VEYRA_VALUE_KIND_NULL
} veyra_value_kind;

#ifndef VEYRA_VALUE_KIND_OBJECT
#define VEYRA_VALUE_KIND_OBJECT VEYRA_VALUE_KIND_OBJECT_REF
#endif
#ifndef VEYRA_VALUE_KIND_STRING
#define VEYRA_VALUE_KIND_STRING VEYRA_VALUE_KIND_STRING_REF
#endif
#ifndef VEYRA_VALUE_KIND_FUNCTION
#define VEYRA_VALUE_KIND_FUNCTION VEYRA_VALUE_KIND_FUNCTION_REF
#endif
#ifndef VEYRA_VALUE_KIND_TYPE
#define VEYRA_VALUE_KIND_TYPE VEYRA_VALUE_KIND_TYPE_REF
#endif
#ifndef VEYRA_VALUE_KIND_HANDLE
#define VEYRA_VALUE_KIND_HANDLE VEYRA_VALUE_KIND_OBJECT_REF
#endif


/* ========================================================================= */
/* Value storage                                                             */
/* ========================================================================= */

typedef union veyra_value_storage {
    uint8_t     u8;
    uint16_t    u16;
    uint32_t    u32;
    uint64_t    u64;

    int8_t      i8;
    int16_t     i16;
    int32_t     i32;
    int64_t     i64;

    float       f32;
    double      f64;

    veyra_runtime_object* obj;
} veyra_value_storage;

/* ========================================================================= */
/* Value                                                                     */
/* ========================================================================= */

typedef struct veyra_value {
    veyra_value_kind kind;
    veyra_value_storage storage;
} veyra_value;

/* ========================================================================= */
/* Constructors                                                              */
/* ========================================================================= */

VEYRA_RUNTIME_API veyra_value veyra_value_make_void(void);
VEYRA_RUNTIME_API veyra_value veyra_value_make_bool(int value);

VEYRA_RUNTIME_API veyra_value veyra_value_make_i8(int8_t value);
VEYRA_RUNTIME_API veyra_value veyra_value_make_i16(int16_t value);
VEYRA_RUNTIME_API veyra_value veyra_value_make_i32(int32_t value);
VEYRA_RUNTIME_API veyra_value veyra_value_make_i64(int64_t value);

VEYRA_RUNTIME_API veyra_value veyra_value_make_u8(uint8_t value);
VEYRA_RUNTIME_API veyra_value veyra_value_make_u16(uint16_t value);
VEYRA_RUNTIME_API veyra_value veyra_value_make_u32(uint32_t value);
VEYRA_RUNTIME_API veyra_value veyra_value_make_u64(uint64_t value);

VEYRA_RUNTIME_API veyra_value veyra_value_make_f32(float value);
VEYRA_RUNTIME_API veyra_value veyra_value_make_f64(double value);

VEYRA_RUNTIME_API veyra_value veyra_value_make_object(veyra_runtime_object* obj);
VEYRA_RUNTIME_API veyra_value veyra_value_make_string(veyra_runtime_object* obj);
VEYRA_RUNTIME_API veyra_value veyra_value_make_function(veyra_runtime_object* obj);
VEYRA_RUNTIME_API veyra_value veyra_value_make_type(veyra_runtime_object* obj);

VEYRA_RUNTIME_API veyra_value veyra_value_make_null(void);

/* ========================================================================= */
/* Queries                                                                   */
/* ========================================================================= */

VEYRA_RUNTIME_API int veyra_value_is_valid(const veyra_value* value);
VEYRA_RUNTIME_API int veyra_value_is_void(const veyra_value* value);
VEYRA_RUNTIME_API int veyra_value_is_null(const veyra_value* value);

VEYRA_RUNTIME_API int veyra_value_is_integer(const veyra_value* value);
VEYRA_RUNTIME_API int veyra_value_is_signed(const veyra_value* value);
VEYRA_RUNTIME_API int veyra_value_is_unsigned(const veyra_value* value);
VEYRA_RUNTIME_API int veyra_value_is_floating(const veyra_value* value);
VEYRA_RUNTIME_API int veyra_value_is_numeric(const veyra_value* value);

VEYRA_RUNTIME_API int veyra_value_is_reference(const veyra_value* value);

/* ========================================================================= */
/* Accessors                                                                 */
/* ========================================================================= */

VEYRA_RUNTIME_API int      veyra_value_as_bool(const veyra_value* value);

VEYRA_RUNTIME_API int8_t   veyra_value_as_i8(const veyra_value* value);
VEYRA_RUNTIME_API int16_t  veyra_value_as_i16(const veyra_value* value);
VEYRA_RUNTIME_API int32_t  veyra_value_as_i32(const veyra_value* value);
VEYRA_RUNTIME_API int64_t  veyra_value_as_i64(const veyra_value* value);

VEYRA_RUNTIME_API uint8_t  veyra_value_as_u8(const veyra_value* value);
VEYRA_RUNTIME_API uint16_t veyra_value_as_u16(const veyra_value* value);
VEYRA_RUNTIME_API uint32_t veyra_value_as_u32(const veyra_value* value);
VEYRA_RUNTIME_API uint64_t veyra_value_as_u64(const veyra_value* value);

VEYRA_RUNTIME_API float    veyra_value_as_f32(const veyra_value* value);
VEYRA_RUNTIME_API double   veyra_value_as_f64(const veyra_value* value);

VEYRA_RUNTIME_API veyra_runtime_object*
veyra_value_as_object(const veyra_value* value);

/* ========================================================================= */
/* Mutators                                                                  */
/* ========================================================================= */

VEYRA_RUNTIME_API void veyra_value_set_bool(veyra_value* value, int v);

VEYRA_RUNTIME_API void veyra_value_set_i32(veyra_value* value, int32_t v);
VEYRA_RUNTIME_API void veyra_value_set_i64(veyra_value* value, int64_t v);

VEYRA_RUNTIME_API void veyra_value_set_u32(veyra_value* value, uint32_t v);
VEYRA_RUNTIME_API void veyra_value_set_u64(veyra_value* value, uint64_t v);

VEYRA_RUNTIME_API void veyra_value_set_f32(veyra_value* value, float v);
VEYRA_RUNTIME_API void veyra_value_set_f64(veyra_value* value, double v);

VEYRA_RUNTIME_API void
veyra_value_set_object(
    veyra_value* value,
    veyra_runtime_object* obj);

/* ========================================================================= */
/* Utilities                                                                 */
/* ========================================================================= */

VEYRA_RUNTIME_API void veyra_value_clear(veyra_value* value);

VEYRA_RUNTIME_API int
veyra_value_equals(
    const veyra_value* a,
    const veyra_value* b);

VEYRA_RUNTIME_API const char*
veyra_value_kind_string(
    veyra_value_kind kind);

/* ========================================================================= */
/* Inline helpers                                                            */
/* ========================================================================= */

static inline int
veyra_value_is_ref_kind(veyra_value_kind kind) {
    return (kind == VEYRA_VALUE_KIND_OBJECT_REF ||
            kind == VEYRA_VALUE_KIND_STRING_REF ||
            kind == VEYRA_VALUE_KIND_FUNCTION_REF ||
            kind == VEYRA_VALUE_KIND_TYPE_REF);
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* VEYRA_RUNTIME_VALUE_H */