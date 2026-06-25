/*
 * Veyra Runtime - String Utilities
 */

#include "veyra_runtime/alloc.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================= */
/* Length / compare                                                          */
/* ========================================================================= */

extern "C" size_t
veyra_strlen(const char* str) {
    size_t len = 0;

    if (str == NULL) {
        return 0;
    }

    while (str[len] != '\0') {
        ++len;
    }

    return len;
}

extern "C" int
veyra_strcmp(const char* a, const char* b) {
    size_t i = 0;

    if (a == NULL || b == NULL) {
        return (a == b) ? 0 : 1;
    }

    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return (int)((unsigned char)a[i] - (unsigned char)b[i]);
        }
        ++i;
    }

    return (int)((unsigned char)a[i] - (unsigned char)b[i]);
}

extern "C" int
veyra_strncmp(const char* a, const char* b, size_t n) {
    size_t i = 0;

    if (a == NULL || b == NULL) {
        return (a == b) ? 0 : 1;
    }

    while (i < n && a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) {
            return (int)((unsigned char)a[i] - (unsigned char)b[i]);
        }
        ++i;
    }

    if (i == n) {
        return 0;
    }

    return (int)((unsigned char)a[i] - (unsigned char)b[i]);
}

/* ========================================================================= */
/* Copy / duplicate                                                          */
/* ========================================================================= */

extern "C" char*
veyra_strdup(
    const veyra_allocator* allocator,
    const char* str) {

    size_t len;
    char* out;

    if (str == NULL) {
        return NULL;
    }

    if (allocator == NULL) {
        allocator = veyra_default_allocator();
    }

    len = veyra_strlen(str);

    out = (char*)veyra_alloc(
        allocator,
        len + 1,
        alignof(char));

    if (out == NULL) {
        return NULL;
    }

    memcpy(out, str, len);
    out[len] = '\0';

    return out;
}

extern "C" char*
veyra_strndup(
    const veyra_allocator* allocator,
    const char* str,
    size_t max_len) {

    size_t i = 0;
    char* out;

    if (str == NULL) {
        return NULL;
    }

    if (allocator == NULL) {
        allocator = veyra_default_allocator();
    }

    while (i < max_len && str[i] != '\0') {
        ++i;
    }

    out = (char*)veyra_alloc(
        allocator,
        i + 1,
        alignof(char));

    if (out == NULL) {
        return NULL;
    }

    memcpy(out, str, i);
    out[i] = '\0';

    return out;
}

/* ========================================================================= */
/* Concatenation                                                             */
/* ========================================================================= */

extern "C" char*
veyra_strconcat(
    const veyra_allocator* allocator,
    const char* a,
    const char* b) {

    size_t len_a;
    size_t len_b;
    char* out;

    if (a == NULL || b == NULL) {
        return NULL;
    }

    if (allocator == NULL) {
        allocator = veyra_default_allocator();
    }

    len_a = veyra_strlen(a);
    len_b = veyra_strlen(b);

    out = (char*)veyra_alloc(
        allocator,
        len_a + len_b + 1,
        alignof(char));

    if (out == NULL) {
        return NULL;
    }

    memcpy(out, a, len_a);
    memcpy(out + len_a, b, len_b);
    out[len_a + len_b] = '\0';

    return out;
}

/* ========================================================================= */
/* Search                                                                    */
/* ========================================================================= */

extern "C" const char*
veyra_strchr(const char* str, char c) {
    size_t i = 0;

    if (str == NULL) {
        return NULL;
    }

    while (str[i] != '\0') {
        if (str[i] == c) {
            return &str[i];
        }
        ++i;
    }

    return NULL;
}

extern "C" const char*
veyra_strstr(const char* haystack, const char* needle) {
    size_t i, j;

    if (haystack == NULL || needle == NULL) {
        return NULL;
    }

    if (*needle == '\0') {
        return haystack;
    }

    for (i = 0; haystack[i] != '\0'; ++i) {
        for (j = 0; needle[j] != '\0'; ++j) {
            if (haystack[i + j] != needle[j]) {
                break;
            }
        }

        if (needle[j] == '\0') {
            return &haystack[i];
        }
    }

    return NULL;
}

/* ========================================================================= */
/* Utility                                                                   */
/* ========================================================================= */

extern "C" void
veyra_strfree(
    const veyra_allocator* allocator,
    char* str) {

    if (str == NULL) {
        return;
    }

    if (allocator == NULL) {
        allocator = veyra_default_allocator();
    }

    size_t len = veyra_strlen(str);

    veyra_free(
        allocator,
        str,
        len + 1,
        alignof(char));
}