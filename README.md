# Minimal X-Macro Generator (`mxgen`)

Header-only [X-Macro](https://en.wikipedia.org/wiki/X_Macro) C library that generates cross-platform binary serialization, deserialization, JSON/CSV formatting, and comparison functions for C structs (and single-active-field unions).

## Use Case

- Originally part of an embedded ecosystem to facilitate message passing between microcontrollers on top of byte transmission protocols.
- JSON and CSV string generation is primarily intended for automated debug prints and data logging.
- Combines message definition and code generation into concise header files that are portable and easy to share across cross-platform applications.

## Features

- Cross-platform little-endian binary serialization and deserialization (reverses byte order on big-endian hosts).
- Introspective JSON and CSV string conversion.
- Field-by-field comparison function generation.
- Supports nested structs, unions (with one non-ignored field), and fixed-size arrays.
- Ignored fields enable integration with internal-only struct members (such as pointers).
- Header-only: just include [mxgen.h](./mxgen.h) (170 lines total).
- Zero external dependencies and no dynamic memory allocation.
- Targets C99 using standard library headers only.

## Requirements

- A C99-compatible compiler (for `static inline`, compound literals, `<stdbool.h>`, `<stdint.h>`, and `<inttypes.h>`).
- Standard headers included directly by `mxgen.h`: `<inttypes.h>`, `<math.h>`, `<stdbool.h>`, `<stdint.h>`, `<stdio.h>`, and `<string.h>`.
- `#pragma once` support in the compiler/preprocessor.

## Usage

### Integrating into a Project

Copy [mxgen.h](./mxgen.h) into your include path and `#include "mxgen.h"`. Define a `TYPEDEF_<STRUCT>(X, _)` X-macro listing each field with `X(type, name, array_suffix)` or `_(type, name, array_suffix)` (for ignored fields), then invoke `MXGEN(struct, <STRUCT>)`.

Example (for a nested `StructB` already generated with `MXGEN`):

```c
#include "mxgen.h"

// Equivalent struct definition:
// typedef struct {
//     int32_t int_member;
//     bool bool_member;
//     void* ignored_member; // <-- not serialized/formatted/compared
//     float float_array[5];
//     StructB nested_struct;
// } StructA;

#define TYPEDEF_StructA(X, _)   \
    X(int32_t, int_member, )    \
    X(bool, bool_member, )      \
    _(void*, ignored_member, )  \
    X(float, float_array, [5])  \
    X(StructB, nested_struct, )
MXGEN(struct, StructA) // for union, ignore all fields except one

// The following static inline functions are automatically generated:
// int StructA_compare(const StructA* a, const StructA* b);
// int StructA_serialize(const StructA* struc, uint8_t* buf);
// int StructA_deserialize(StructA* struc, const uint8_t* buf);
// int StructA_to_json(const StructA* struc, char* buf);
// int StructA_to_csv_header(int prefix_offset, char* buf);
// int StructA_to_csv_entry(const StructA* struc, char* buf);
```

See [test.c](./test.c) for a complete runnable example covering scalar fields, ignored pointer arrays, fixed-size arrays, C strings, and double-nested structs (`StructA`, `StructB`, `StructC`).

### Building and Running the Demo

Compile and run [test.c](./test.c) with any C99 compiler, for example:

```bash
gcc -std=c99 test.c -o test
./test
```

(Or `gcc test.c && ./a.out`.) Compiles cleanly with `-Wall -Wextra` under both `-std=c99` and `-std=c2x` on GCC 13.3.0.

Excerpt of output:

```text
StructA:
{"i":1, "c":"K", "d":[2.5, -0.3, 99.9], "s":"hello", "b":true}

...

CSV Header A:
/i,/c,/d/0,/d/1,/d/2,/s,/b,
CSV Entry A:
1,"K",2.5,-0.3,99.9,"hello",true,
```

`test.c` also verifies binary serialize/deserialize round-tripping with `assert(!StructB_compare(&struct_c.b[0], &struct_c.b[1]))` and prints JSON and CSV output for `StructB` and `StructC`.

## API Reference

All symbols below are taken directly from [mxgen.h](./mxgen.h).

### Generated Functions

Every `MXGEN(TYPE, STRUCT)` invocation generates these six `static inline` functions for `STRUCT`. Likewise, `GEN_STRUCT_PRIMITIVE(TYPE, FORMAT, ...)` generates the same six functions for each primitive `TYPE`.

| Signature | Description |
| --- | --- |
| `static inline int STRUCT##_compare(const STRUCT* a, const STRUCT* b)` | Compares each non-ignored field in order (stops at the first non-zero result). Returns `0` when all active fields compare equal. |
| `static inline int STRUCT##_serialize(const STRUCT* struc, uint8_t* buf)` | Writes non-ignored fields sequentially into `buf` in little-endian byte order. Returns the number of bytes written. |
| `static inline int STRUCT##_deserialize(STRUCT* struc, const uint8_t* buf)` | Reads non-ignored fields sequentially from little-endian `buf` into `struc`. Returns the number of bytes read. |
| `static inline int STRUCT##_to_json(const STRUCT* struc, char* buf)` | Writes a NUL-terminated JSON object string into `buf`. Non-`char` arrays are formatted as JSON arrays; `char` arrays are formatted as a single string. Returns string length (excluding `'\0'`). |
| `static inline int STRUCT##_to_csv_header(int prefix_offset, char* buf)` | Writes hierarchical `/field` (and `/array/index`) CSV column names ending in a trailing `,` and `'\0'`. Pass `0` for `prefix_offset` at the top level. Returns length written (excluding `'\0'`). |
| `static inline int STRUCT##_to_csv_entry(const STRUCT* struc, char* buf)` | Writes comma-separated values for non-ignored fields ending in a trailing `,` and `'\0'`. Returns length written (excluding `'\0'`). |

### Macros

| Macro | Purpose |
| --- | --- |
| `MXGEN(TYPE, STRUCT)` | Top-level entry point. Expands `GEN_STRUCT_DEFINITION`, `GEN_STRUCT_COMPARE`, `GEN_STRUCT_SERIALIZE`, `GEN_STRUCT_DESERIALIZE`, `GEN_STRUCT_TO_CSV_HEADER`, `GEN_STRUCT_TO_CSV_ENTRY`, and `GEN_STRUCT_TO_JSON`. |
| `TYPEDEF_##STRUCT(X, _)` | User-supplied X-macro describing fields of `STRUCT`, invoked by `MXGEN` with active-field and ignored-field callbacks. |
| `GEN_STRUCT_DEFINITION(TYPE, STRUCT)` | Emits `typedef TYPE{TYPEDEF_##STRUCT(GEN_STRUCT_FIELD, GEN_STRUCT_FIELD)} STRUCT;`. |
| `GEN_STRUCT_FIELD(TYPE, NAME, ARRAY)` | Emits `TYPE NAME ARRAY;` inside the struct/union definition. |
| `GEN_IGNORE_FIELD(TYPE, NAME, ARRAY)` | Empty callback used to skip ignored fields in generated functions. |
| `GEN_STRUCT_COMPARE(STRUCT)` | Generates `STRUCT##_compare`. |
| `GEN_STRUCT_COMPARE_FIELD(TYPE, NAME, ARRAY)` | Loops over field elements while `!result`, calling `TYPE##_compare`. |
| `GEN_STRUCT_SERIALIZE(STRUCT)` | Generates `STRUCT##_serialize`. |
| `GEN_STRUCT_SERIALIZE_FIELD(TYPE, NAME, ARRAY)` | Loops over field elements, calling `TYPE##_serialize`. |
| `GEN_STRUCT_DESERIALIZE(STRUCT)` | Generates `STRUCT##_deserialize`. |
| `GEN_STRUCT_DESERIALIZE_FIELD(TYPE, NAME, ARRAY)` | Loops over field elements, calling `TYPE##_deserialize`. |
| `GEN_STRUCT_TO_JSON(STRUCT)` | Generates `STRUCT##_to_json`. |
| `GEN_STRUCT_JSON_FIELD(TYPE, NAME, ARRAY)` | Emits `"NAME":` and delegates to `TYPE##_to_json` (or `GEN_STRUCT_JSON_FIELD_LIST` for non-`char` arrays). |
| `GEN_STRUCT_JSON_FIELD_LIST(TYPE, NAME, ARRAY)` | Emits a `[elem, ...]` JSON array by calling `TYPE##_to_json` on each element. |
| `GEN_STRUCT_TO_CSV_HEADER(STRUCT)` | Generates `STRUCT##_to_csv_header`. |
| `GEN_STRUCT_CSV_HEADER_FIELD(TYPE, NAME, ARRAY)` | Builds `/NAME` or `/NAME/%u` prefixes (treating `char` arrays as a single column) and recurses into `TYPE##_to_csv_header`. |
| `GEN_STRUCT_TO_CSV_ENTRY(STRUCT)` | Generates `STRUCT##_to_csv_entry`. |
| `GEN_STRUCT_CSV_ENTRY_FIELD(TYPE, NAME, ARRAY)` | Loops over field elements (once for `char` arrays), calling `TYPE##_to_csv_entry`. |
| `GEN_STRUCT_PRIMITIVE(TYPE, FORMAT, ...)` | Generates all six `TYPE##_*` helpers for a primitive type using `SERIALIZE_MEMCPY` and `sprintf` with `FORMAT` and `__VA_ARGS__`. |
| `IS_LITTLE_ENDIAN` | Checks endianness via `((union { uint32_t x; uint8_t c; }){1}.c)`. |
| `SERIALIZE_MEMCPY(X, Y, N)` | Dispatches to `memcpy(X, Y, N)` on little-endian targets or `reverse_memcpy(X, Y, N)` on big-endian targets. |

### Internal Helpers

| Signature | Purpose |
| --- | --- |
| `static inline void* reverse_memcpy(void* dst, const void* src, size_t n)` | Copies `n` bytes from `src` to `dst` in reverse order for big-endian hosts. |
| `static inline bool is_char(const char* type)` | Checks whether the stringified type starts with the 4-byte sequence `'char'`. |

### Built-in Primitive Types

Defined at the bottom of [mxgen.h](./mxgen.h) via `GEN_STRUCT_PRIMITIVE`:

| Type | `sprintf` Format Expression | Arguments |
| --- | --- | --- |
| `bool` | `"%s"` | `(*struc) ? "true" : "false"` |
| `char` | `"\"%s\""` | `struc` |
| `uint8_t` | `"%u"` | `*struc` |
| `uint16_t` | `"%" PRIu16` | `*struc` |
| `uint32_t` | `"%" PRIu32` | `*struc` |
| `uint64_t` | `"%" PRIu64` | `*struc` |
| `int8_t` | `"%d"` | `*struc` |
| `int16_t` | `"%" PRId16` | `*struc` |
| `int32_t` | `"%" PRId32` | `*struc` |
| `int64_t` | `"%" PRId64` | `*struc` |
| `float` | `isfinite(*struc) ? "%g" : "\"%g\""` | `(double) *struc` |
| `double` | `isfinite(*struc) ? "%g" : "\"%g\""` | `*struc` |

## Limitations & Caveats

Ignored fields (passed to the second parameter of `TYPEDEF_<STRUCT>`) are exempt from type restrictions.

- **Ordering:** Nested structs/unions must be generated with `MXGEN` before any parent struct/union that contains them.
- **Unsupported types:** Complex floats and pointer members are not supported as active fields.
- **Integer types:** Use `stdint.h` fixed-width aliases only (e.g., `int32_t` instead of `int`).
- **Unions:** Ignore all fields except one in `TYPEDEF_<STRUCT>` when invoking `MXGEN(union, ...)`.
- **Strings and `char`:** Strings must be fixed-size `char` arrays. `char_to_json` and `char_to_csv_entry` format using `"\"%s\""` without escaping quotes or control characters. A scalar `char` field also passes its address to `%s`, so it relies on a following NUL byte (such as zero-initialized padding) to terminate the string.
- **No buffer capacity checks:** Generated functions accept raw `buf` pointers with no size parameter and write directly via `memcpy`/`sprintf`. Callers must allocate enough space for the serialized bytes or formatted string (including the trailing `'\0'`).
- **At least one active field for JSON:** `STRUCT##_to_json` overwrites `buf[len - 2]` with `'}'`, so structs with zero non-ignored fields write out of bounds.
- **Primitive comparison:** `TYPE##_compare` computes `(int)(*b - *a)`, which can truncate fractional differences for `float`/`double` and overflow or truncate wide integer types (`int32_t`, `uint32_t`, `int64_t`, `uint64_t`).
- **Non-finite floats:** `NaN` and `inf` values fail `isfinite(*struc)` and are emitted as quoted strings (e.g., `"inf"`, `"nan"`).
- **CSV trailing comma:** `STRUCT##_to_csv_header` and `STRUCT##_to_csv_entry` always end with a trailing `,`.
- **`is_char` inspection:** `is_char` dereferences `*(int*)type` to compare against the 4-byte literal `'char'`, assuming a 4-byte `int`.
- **C standard note:** `mxgen.h` includes `<stdbool.h>` and generates `bool_*` helpers via token-pasting (`TYPE##_...`). In C99–C17, `bool` is a macro suppressed from expansion by `##`; in C23, `bool` is a keyword (compilation passes cleanly under `gcc -std=c2x -Wall -Wextra` on GCC 13.3.0).

## Project Structure

| File | Description |
| --- | --- |
| [mxgen.h](./mxgen.h) | Single-header X-macro generator implementation (170 lines). |
| [test.c](./test.c) | Example and smoke test covering serialization, comparison, JSON, and CSV output. |
| [README.md](./README.md) | Documentation and API reference. |
| [LICENSE](./LICENSE) | MIT License text. |

## Related Repos

- [wzli/mxbridge](https://github.com/wzli/mxbridge) — Minimal framework to provide publish/subscribe facilities and message bridging across embedded devices.
- [wzli/SlabRobot](https://github.com/wzli/SlabRobot)
- [wzli/CodeMapLocalization](https://github.com/wzli/CodeMapLocalization)

## License

This project is licensed under the MIT License — see [LICENSE](./LICENSE) for details.
