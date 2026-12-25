#pragma once
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MXGEN(TYPE, STRUCT)             \
    GEN_STRUCT_DEFINITION(TYPE, STRUCT) \
    GEN_STRUCT_COMPARE(STRUCT)          \
    GEN_STRUCT_SERIALIZE(STRUCT)        \
    GEN_STRUCT_DESERIALIZE(STRUCT)      \
    GEN_STRUCT_TO_CSV_HEADER(STRUCT)    \
    GEN_STRUCT_TO_CSV_ENTRY(STRUCT)     \
    GEN_STRUCT_TO_JSON(STRUCT)

#define GEN_IGNORE_FIELD(TYPE, NAME, ARRAY)

#define GEN_STRUCT_FIELD(TYPE, NAME, ARRAY) TYPE NAME ARRAY;

#define GEN_STRUCT_DEFINITION(TYPE, STRUCT) \
    typedef TYPE{TYPEDEF_##STRUCT(GEN_STRUCT_FIELD, GEN_STRUCT_FIELD)} STRUCT;

#define GEN_STRUCT_COMPARE_FIELD(TYPE, NAME, ARRAY)                           \
    for (size_t i = 0; !result && i < sizeof(TYPE ARRAY) / sizeof(TYPE); ++i) \
        result = TYPE##_compare((TYPE*) &a->NAME + i, (TYPE*) &b->NAME + i);

#define GEN_STRUCT_SERIALIZE_FIELD(TYPE, NAME, ARRAY)              \
    for (size_t i = 0; i < sizeof(TYPE ARRAY) / sizeof(TYPE); ++i) \
        len += TYPE##_serialize((TYPE*) &struc->NAME + i, buf + len);

#define GEN_STRUCT_DESERIALIZE_FIELD(TYPE, NAME, ARRAY)            \
    for (size_t i = 0; i < sizeof(TYPE ARRAY) / sizeof(TYPE); ++i) \
        len += TYPE##_deserialize((TYPE*) &struc->NAME + i, buf + len);

#define GEN_STRUCT_COMPARE(STRUCT)                                         \
    static inline int STRUCT##_compare(const STRUCT* a, const STRUCT* b) { \
        int result = 0;                                                    \
        TYPEDEF_##STRUCT(GEN_STRUCT_COMPARE_FIELD, GEN_IGNORE_FIELD);      \
        return result;                                                     \
    }

#define GEN_STRUCT_SERIALIZE(STRUCT)                                          \
    static inline int STRUCT##_serialize(const STRUCT* struc, uint8_t* buf) { \
        int len = 0;                                                          \
        TYPEDEF_##STRUCT(GEN_STRUCT_SERIALIZE_FIELD, GEN_IGNORE_FIELD);       \
        return len;                                                           \
    }

#define GEN_STRUCT_DESERIALIZE(STRUCT)                                          \
    static inline int STRUCT##_deserialize(STRUCT* struc, const uint8_t* buf) { \
        int len = 0;                                                            \
        TYPEDEF_##STRUCT(GEN_STRUCT_DESERIALIZE_FIELD, GEN_IGNORE_FIELD);       \
        return len;                                                             \
    }

#define GEN_STRUCT_JSON_FIELD(TYPE, NAME, ARRAY)                                       \
    len += sprintf(buf + len, "\"" #NAME "\":");                                       \
    if (is_char(#TYPE)) {                                                              \
        len += mxgen_str_to_json((const char*) &struc->NAME, sizeof(TYPE ARRAY),       \
                                 buf + len);                                           \
    } else if (sizeof(#ARRAY) == 1) {                                                  \
        len += TYPE##_to_json((TYPE*) &struc->NAME, buf + len);                        \
    } else {                                                                           \
        buf[len++] = '[';                                                              \
        for (size_t i = 0; i < sizeof(TYPE ARRAY) / sizeof(TYPE); ++i) {               \
            if (i > 0) {                                                               \
                buf[len++] = ',';                                                      \
                buf[len++] = ' ';                                                      \
            }                                                                          \
            len += TYPE##_to_json((TYPE*) &struc->NAME + i, buf + len);                \
        }                                                                              \
        buf[len++] = ']';                                                              \
    }                                                                                  \
    buf[len++] = ',';                                                                  \
    buf[len++] = ' ';

#define GEN_STRUCT_TO_JSON(STRUCT)                                       \
    static inline int STRUCT##_to_json(const STRUCT* struc, char* buf) { \
        int len = 0;                                                     \
        buf[len++] = '{';                                                \
        TYPEDEF_##STRUCT(GEN_STRUCT_JSON_FIELD, GEN_IGNORE_FIELD);       \
        if (len > 1) {                                                   \
            buf[len - 2] = '}';                                          \
            buf[--len] = '\0';                                           \
        } else {                                                         \
            buf[len++] = '}';                                            \
            buf[len] = '\0';                                             \
        }                                                                \
        return len;                                                      \
    }

#define GEN_STRUCT_CSV_HEADER_FIELD(TYPE, NAME, ARRAY)                                        \
    for (uint32_t i = 0; i < (is_char(#TYPE) ? 1 : sizeof(TYPE ARRAY) / sizeof(TYPE)); ++i) { \
        if (len > 0 && prefix_offset > 0) {                                                   \
            memcpy(buf + len, buf, (size_t) prefix_offset);                                   \
        }                                                                                     \
        int name_len = sizeof(#ARRAY) == 1 || is_char(#TYPE)                                  \
                               ? sprintf(buf + len + prefix_offset, "/" #NAME)                \
                               : sprintf(buf + len + prefix_offset, "/" #NAME "/%u", i);      \
        int field_len = TYPE##_to_csv_header(prefix_offset + name_len, buf + len);            \
        if (field_len == 0) {                                                                 \
            if (len > 0 || prefix_offset == 0) {                                              \
                buf[len] = '\0';                                                              \
            }                                                                                 \
        } else {                                                                              \
            len += field_len;                                                                 \
        }                                                                                     \
    }

#define GEN_STRUCT_TO_CSV_HEADER(STRUCT)                                     \
    static inline int STRUCT##_to_csv_header(int prefix_offset, char* buf) { \
        int len = 0;                                                         \
        TYPEDEF_##STRUCT(GEN_STRUCT_CSV_HEADER_FIELD, GEN_IGNORE_FIELD);     \
        if (len == 0 && prefix_offset == 0) {                                \
            buf[0] = '\0';                                                   \
        }                                                                    \
        return len;                                                          \
    }

#define GEN_STRUCT_CSV_ENTRY_FIELD(TYPE, NAME, ARRAY)                                  \
    if (is_char(#TYPE)) {                                                              \
        len += mxgen_str_to_csv_entry((const char*) &struc->NAME, sizeof(TYPE ARRAY),  \
                                      buf + len);                                      \
    } else {                                                                           \
        for (size_t i = 0; i < sizeof(TYPE ARRAY) / sizeof(TYPE); ++i) {               \
            len += TYPE##_to_csv_entry((TYPE*) &struc->NAME + i, buf + len);           \
        }                                                                              \
    }

#define GEN_STRUCT_TO_CSV_ENTRY(STRUCT)                                       \
    static inline int STRUCT##_to_csv_entry(const STRUCT* struc, char* buf) { \
        int len = 0;                                                          \
        TYPEDEF_##STRUCT(GEN_STRUCT_CSV_ENTRY_FIELD, GEN_IGNORE_FIELD);       \
        if (len == 0) {                                                       \
            buf[0] = '\0';                                                    \
        }                                                                     \
        return len;                                                           \
    }

#define GEN_INT_COMPARE return (*b > *a) - (*b < *a);
#define GEN_FLT_COMPARE                                   \
    if (isnan(*a) || isnan(*b))                           \
        return (isnan(*b) ? 1 : 0) - (isnan(*a) ? 1 : 0); \
    return (*b > *a) - (*b < *a);

#define GEN_STRUCT_PRIMITIVE(TYPE, COMPARE, FORMAT, ...)                    \
    static inline int TYPE##_serialize(const TYPE* struc, uint8_t* buf) {   \
        SERIALIZE_MEMCPY(buf, struc, sizeof(TYPE));                         \
        return sizeof(TYPE);                                                \
    }                                                                       \
    static inline int TYPE##_deserialize(TYPE* struc, const uint8_t* buf) { \
        SERIALIZE_MEMCPY(struc, buf, sizeof(TYPE));                         \
        return sizeof(TYPE);                                                \
    }                                                                       \
    static inline int TYPE##_to_json(const TYPE* struc, char* buf) {        \
        return sprintf(buf, FORMAT, __VA_ARGS__);                           \
    }                                                                       \
    static inline int TYPE##_to_csv_header(int prefix_offset, char* buf) {  \
        buf[prefix_offset] = ',';                                           \
        buf[prefix_offset + 1] = '\0';                                      \
        return prefix_offset + 1;                                           \
    }                                                                       \
    static inline int TYPE##_to_csv_entry(const TYPE* struc, char* buf) {   \
        int len = sprintf(buf, FORMAT, __VA_ARGS__);                        \
        buf[len++] = ',';                                                   \
        buf[len] = '\0';                                                    \
        return len;                                                         \
    }                                                                       \
    static inline int TYPE##_compare(const TYPE* a, const TYPE* b) {        \
        COMPARE                                                             \
    }

#define IS_LITTLE_ENDIAN \
    ((union {            \
        uint32_t x;      \
        uint8_t c;       \
    }){1}                \
                    .c)
#define SERIALIZE_MEMCPY(X, Y, N) IS_LITTLE_ENDIAN ? memcpy(X, Y, N) : reverse_memcpy(X, Y, N)

static inline void* reverse_memcpy(void* dst, const void* src, size_t n) {
    for (size_t i = 0; i < n; ++i)
        ((uint8_t*) dst)[n - 1 - i] = ((uint8_t*) src)[i];
    return dst;
}

static inline bool is_char(const char* type) {
    return strcmp(type, "char") == 0;
}

static inline int mxgen_str_to_json(const char* s, size_t max_len, char* buf) {
    int len = 0;
    buf[len++] = '"';
    for (size_t i = 0; i < max_len && s[i] != '\0'; ++i) {
        unsigned char c = (unsigned char) s[i];
        switch (c) {
            case '"':
                buf[len++] = '\\';
                buf[len++] = '"';
                break;
            case '\\':
                buf[len++] = '\\';
                buf[len++] = '\\';
                break;
            case '\b':
                buf[len++] = '\\';
                buf[len++] = 'b';
                break;
            case '\f':
                buf[len++] = '\\';
                buf[len++] = 'f';
                break;
            case '\n':
                buf[len++] = '\\';
                buf[len++] = 'n';
                break;
            case '\r':
                buf[len++] = '\\';
                buf[len++] = 'r';
                break;
            case '\t':
                buf[len++] = '\\';
                buf[len++] = 't';
                break;
            default:
                if (c < 0x20) {
                    len += sprintf(buf + len, "\\u%04x", (unsigned int) c);
                } else {
                    buf[len++] = (char) c;
                }
                break;
        }
    }
    buf[len++] = '"';
    buf[len] = '\0';
    return len;
}

static inline int mxgen_str_to_csv_entry(const char* s, size_t max_len, char* buf) {
    int len = 0;
    buf[len++] = '"';
    for (size_t i = 0; i < max_len && s[i] != '\0'; ++i) {
        if (s[i] == '"') {
            buf[len++] = '"';
        }
        buf[len++] = s[i];
    }
    buf[len++] = '"';
    buf[len++] = ',';
    buf[len] = '\0';
    return len;
}

static inline int char_serialize(const char* struc, uint8_t* buf) {
    SERIALIZE_MEMCPY(buf, struc, sizeof(char));
    return sizeof(char);
}
static inline int char_deserialize(char* struc, const uint8_t* buf) {
    SERIALIZE_MEMCPY(struc, buf, sizeof(char));
    return sizeof(char);
}
static inline int char_to_json(const char* struc, char* buf) {
    return mxgen_str_to_json(struc, 1, buf);
}
static inline int char_to_csv_header(int prefix_offset, char* buf) {
    buf[prefix_offset] = ',';
    buf[prefix_offset + 1] = '\0';
    return prefix_offset + 1;
}
static inline int char_to_csv_entry(const char* struc, char* buf) {
    return mxgen_str_to_csv_entry(struc, 1, buf);
}
static inline int char_compare(const char* a, const char* b) {
    GEN_INT_COMPARE
}

GEN_STRUCT_PRIMITIVE(bool, GEN_INT_COMPARE, "%s", (*struc) ? "true" : "false")
GEN_STRUCT_PRIMITIVE(uint8_t, GEN_INT_COMPARE, "%u", *struc)
GEN_STRUCT_PRIMITIVE(uint16_t, GEN_INT_COMPARE, "%" PRIu16, *struc)
GEN_STRUCT_PRIMITIVE(uint32_t, GEN_INT_COMPARE, "%" PRIu32, *struc)
GEN_STRUCT_PRIMITIVE(uint64_t, GEN_INT_COMPARE, "%" PRIu64, *struc)
GEN_STRUCT_PRIMITIVE(int8_t, GEN_INT_COMPARE, "%d", *struc)
GEN_STRUCT_PRIMITIVE(int16_t, GEN_INT_COMPARE, "%" PRId16, *struc)
GEN_STRUCT_PRIMITIVE(int32_t, GEN_INT_COMPARE, "%" PRId32, *struc)
GEN_STRUCT_PRIMITIVE(int64_t, GEN_INT_COMPARE, "%" PRId64, *struc)
GEN_STRUCT_PRIMITIVE(float, GEN_FLT_COMPARE, isfinite(*struc) ? "%g" : "\"%g\"", (double) *struc)
GEN_STRUCT_PRIMITIVE(double, GEN_FLT_COMPARE, isfinite(*struc) ? "%g" : "\"%g\"", *struc)
