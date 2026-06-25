/*
 * Veyra Runtime - Reflection Core
 */

#include "veyra_runtime/object.h"
#include "veyra_runtime/value.h"
#include "veyra_runtime/runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Internal object layouts                                                   */
/* ========================================================================= */

typedef struct veyra_runtime_string_object {
    veyra_runtime_object base;
    size_t length;
    char* data;
} veyra_runtime_string_object;

typedef struct veyra_runtime_array_object {
    veyra_runtime_object base;
    uint32_t element_type_id;
    size_t size;
    size_t capacity;
    veyra_value* elements;
} veyra_runtime_array_object;

typedef struct veyra_runtime_enum_object {
    veyra_runtime_object base;
    uint32_t enum_type_id;
    uint32_t variant_tag;
    size_t payload_size;
    size_t payload_capacity;
    veyra_value* payload;
} veyra_runtime_enum_object;

typedef struct veyra_runtime_function_object {
    veyra_runtime_object base;
    char* name;
    size_t name_length;
    uint32_t function_index;
    uint32_t module_id;
    uint32_t type_id;
    uint16_t arity;
    uint8_t is_native;
    uint64_t native_entry;
    size_t capture_count;
    size_t capture_capacity;
    veyra_value* captures;
} veyra_runtime_function_object;

typedef struct veyra_runtime_type_object {
    veyra_runtime_object base;
    char* name;
    size_t name_length;
    uint32_t type_id;
    uint32_t size;
    uint32_t alignment;
    uint8_t is_reference;
    uint8_t is_nullable;
} veyra_runtime_type_object;

/* ========================================================================= */
/* Reflection info                                                           */
/* ========================================================================= */

typedef struct veyra_runtime_reflection_info {
    const char* kind_name;
    uint32_t kind_id;
    uint32_t type_id;
    size_t size_in_bytes;
    uint32_t flags;
} veyra_runtime_reflection_info;

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

static const char*
veyra_reflection_safe_cstr(const char* text) {
    return text != NULL ? text : "";
}

static size_t
veyra_reflection_string_length(const char* text) {
    size_t n = 0u;

    if (text == NULL) {
        return 0u;
    }

    while (text[n] != '\0') {
        ++n;
    }

    return n;
}

/* ========================================================================= */
/* Object inspection                                                         */
/* ========================================================================= */

extern "C" const char*
veyra_reflection_object_kind_name(
    const veyra_runtime_object* object) {
    if (object == NULL) {
        return "invalid";
    }

    return veyra_object_kind_string(veyra_object_get_kind(object));
}

extern "C" uint32_t
veyra_reflection_object_type_id(
    const veyra_runtime_object* object) {
    if (object == NULL) {
        return 0u;
    }

    return veyra_object_get_type_id(object);
}

extern "C" size_t
veyra_reflection_object_size(
    const veyra_runtime_object* object) {
    if (object == NULL) {
        return 0u;
    }

    return veyra_object_get_size_in_bytes(object);
}

extern "C" uint32_t
veyra_reflection_object_flags(
    const veyra_runtime_object* object) {
    if (object == NULL) {
        return 0u;
    }

    return veyra_object_get_flags(object);
}

extern "C" int
veyra_reflection_object_is_managed(
    const veyra_runtime_object* object) {
    return veyra_object_is_managed(object);
}

extern "C" int
veyra_reflection_object_is_marked(
    const veyra_runtime_object* object) {
    return veyra_object_is_marked(object);
}

extern "C" int
veyra_reflection_object_is_immutable(
    const veyra_runtime_object* object) {
    return veyra_object_is_immutable(object);
}

/* ========================================================================= */
/* String reflection                                                         */
/* ========================================================================= */

extern "C" const char*
veyra_reflection_string_data(
    const veyra_runtime_object* object) {
    const veyra_runtime_string_object* string_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_STRING) {
        return "";
    }

    string_object = (const veyra_runtime_string_object*)object;
    return veyra_reflection_safe_cstr(string_object->data);
}

extern "C" size_t
veyra_reflection_string_length_of_object(
    const veyra_runtime_object* object) {
    const veyra_runtime_string_object* string_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_STRING) {
        return 0u;
    }

    string_object = (const veyra_runtime_string_object*)object;
    return string_object->length;
}

/* ========================================================================= */
/* Array reflection                                                          */
/* ========================================================================= */

extern "C" uint32_t
veyra_reflection_array_element_type_id(
    const veyra_runtime_object* object) {
    const veyra_runtime_array_object* array_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ARRAY) {
        return 0u;
    }

    array_object = (const veyra_runtime_array_object*)object;
    return array_object->element_type_id;
}

extern "C" size_t
veyra_reflection_array_size(
    const veyra_runtime_object* object) {
    const veyra_runtime_array_object* array_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ARRAY) {
        return 0u;
    }

    array_object = (const veyra_runtime_array_object*)object;
    return array_object->size;
}

extern "C" size_t
veyra_reflection_array_capacity(
    const veyra_runtime_object* object) {
    const veyra_runtime_array_object* array_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ARRAY) {
        return 0u;
    }

    array_object = (const veyra_runtime_array_object*)object;
    return array_object->capacity;
}

/* ========================================================================= */
/* Enum reflection                                                           */
/* ========================================================================= */

extern "C" uint32_t
veyra_reflection_enum_type_id(
    const veyra_runtime_object* object) {
    const veyra_runtime_enum_object* enum_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ENUM) {
        return 0u;
    }

    enum_object = (const veyra_runtime_enum_object*)object;
    return enum_object->enum_type_id;
}

extern "C" uint32_t
veyra_reflection_enum_variant_tag(
    const veyra_runtime_object* object) {
    const veyra_runtime_enum_object* enum_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ENUM) {
        return 0u;
    }

    enum_object = (const veyra_runtime_enum_object*)object;
    return enum_object->variant_tag;
}

extern "C" size_t
veyra_reflection_enum_payload_size(
    const veyra_runtime_object* object) {
    const veyra_runtime_enum_object* enum_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_ENUM) {
        return 0u;
    }

    enum_object = (const veyra_runtime_enum_object*)object;
    return enum_object->payload_size;
}

/* ========================================================================= */
/* Function reflection                                                       */
/* ========================================================================= */

extern "C" const char*
veyra_reflection_function_name(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return "";
    }

    function_object = (const veyra_runtime_function_object*)object;
    return veyra_reflection_safe_cstr(function_object->name);
}

extern "C" size_t
veyra_reflection_function_name_length(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return 0u;
    }

    function_object = (const veyra_runtime_function_object*)object;
    return function_object->name_length;
}

extern "C" uint32_t
veyra_reflection_function_index(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return 0u;
    }

    function_object = (const veyra_runtime_function_object*)object;
    return function_object->function_index;
}

extern "C" uint32_t
veyra_reflection_function_module_id(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return 0u;
    }

    function_object = (const veyra_runtime_function_object*)object;
    return function_object->module_id;
}

extern "C" uint16_t
veyra_reflection_function_arity(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return 0u;
    }

    function_object = (const veyra_runtime_function_object*)object;
    return function_object->arity;
}

extern "C" int
veyra_reflection_function_is_native(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return 0;
    }

    function_object = (const veyra_runtime_function_object*)object;
    return function_object->is_native ? 1 : 0;
}

extern "C" uint64_t
veyra_reflection_function_native_entry(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return 0u;
    }

    function_object = (const veyra_runtime_function_object*)object;
    return function_object->native_entry;
}

extern "C" size_t
veyra_reflection_function_capture_count(
    const veyra_runtime_object* object) {
    const veyra_runtime_function_object* function_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_FUNCTION) {
        return 0u;
    }

    function_object = (const veyra_runtime_function_object*)object;
    return function_object->capture_count;
}

/* ========================================================================= */
/* Type reflection                                                           */
/* ========================================================================= */

extern "C" const char*
veyra_reflection_type_name(
    const veyra_runtime_object* object) {
    const veyra_runtime_type_object* type_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_TYPE) {
        return "";
    }

    type_object = (const veyra_runtime_type_object*)object;
    return veyra_reflection_safe_cstr(type_object->name);
}

extern "C" size_t
veyra_reflection_type_name_length(
    const veyra_runtime_object* object) {
    const veyra_runtime_type_object* type_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_TYPE) {
        return 0u;
    }

    type_object = (const veyra_runtime_type_object*)object;
    return type_object->name_length;
}

extern "C" uint32_t
veyra_reflection_type_runtime_id(
    const veyra_runtime_object* object) {
    const veyra_runtime_type_object* type_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_TYPE) {
        return 0u;
    }

    type_object = (const veyra_runtime_type_object*)object;
    return type_object->type_id;
}

extern "C" uint32_t
veyra_reflection_type_size(
    const veyra_runtime_object* object) {
    const veyra_runtime_type_object* type_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_TYPE) {
        return 0u;
    }

    type_object = (const veyra_runtime_type_object*)object;
    return type_object->size;
}

extern "C" uint32_t
veyra_reflection_type_alignment(
    const veyra_runtime_object* object) {
    const veyra_runtime_type_object* type_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_TYPE) {
        return 0u;
    }

    type_object = (const veyra_runtime_type_object*)object;
    return type_object->alignment;
}

extern "C" int
veyra_reflection_type_is_reference(
    const veyra_runtime_object* object) {
    const veyra_runtime_type_object* type_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_TYPE) {
        return 0;
    }

    type_object = (const veyra_runtime_type_object*)object;
    return type_object->is_reference ? 1 : 0;
}

extern "C" int
veyra_reflection_type_is_nullable(
    const veyra_runtime_object* object) {
    const veyra_runtime_type_object* type_object = NULL;

    if (object == NULL ||
        veyra_object_get_kind(object) != VEYRA_OBJECT_KIND_TYPE) {
        return 0;
    }

    type_object = (const veyra_runtime_type_object*)object;
    return type_object->is_nullable ? 1 : 0;
}

/* ========================================================================= */
/* Value reflection                                                          */
/* ========================================================================= */

extern "C" const char*
veyra_reflection_value_kind_name(
    const veyra_value* value) {
    if (value == NULL) {
        return "invalid";
    }

    return veyra_value_kind_string(value->kind);
}

extern "C" int
veyra_reflection_value_is_reference(
    const veyra_value* value) {
    return veyra_value_is_reference(value);
}

extern "C" int
veyra_reflection_value_is_numeric(
    const veyra_value* value) {
    return veyra_value_is_numeric(value);
}

extern "C" int
veyra_reflection_value_is_null(
    const veyra_value* value) {
    return veyra_value_is_null(value);
}

/* ========================================================================= */
/* Reflection info builder                                                   */
/* ========================================================================= */

extern "C" int
veyra_reflection_describe_object(
    const veyra_runtime_object* object,
    veyra_runtime_reflection_info* out_info) {
    if (out_info == NULL) {
        return 0;
    }

    memset(out_info, 0, sizeof(*out_info));

    if (object == NULL) {
        out_info->kind_name = "invalid";
        out_info->kind_id = (uint32_t)VEYRA_OBJECT_KIND_INVALID;
        out_info->type_id = 0u;
        out_info->size_in_bytes = 0u;
        out_info->flags = 0u;
        return 1;
    }

    out_info->kind_name = veyra_object_kind_string(object->kind);
    out_info->kind_id = (uint32_t)veyra_object_get_kind(object);
    out_info->type_id = veyra_object_get_type_id(object);
    out_info->size_in_bytes = veyra_object_get_size_in_bytes(object);
    out_info->flags = veyra_object_get_flags(object);

    return 1;
}

/* ========================================================================= */
/* Small string conversion helper                                            */
/* ========================================================================= */

extern "C" size_t
veyra_reflection_write_object_kind(
    const veyra_runtime_object* object,
    char* out_buffer,
    size_t out_capacity) {
    const char* text = veyra_reflection_object_kind_name(object);
    const size_t length = veyra_reflection_string_length(text);

    if (out_buffer == NULL || out_capacity == 0u) {
        return length;
    }

    if (length + 1u <= out_capacity) {
        memcpy(out_buffer, text, length);
        out_buffer[length] = '\0';
    } else {
        const size_t copy_len = out_capacity - 1u;
        memcpy(out_buffer, text, copy_len);
        out_buffer[copy_len] = '\0';
    }

    return length;
}