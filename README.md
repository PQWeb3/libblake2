# libBLAKE2

> **macOS Status:** CI tests are non-blocking due to frequent runner queue cancellations. 
> <br>
> Compatibility is **verified locally** on macOS. Contributions to improve CI stability are welcome!
> <br>
> [![Multi-platform KAT test (macOS)](https://github.com/PQWeb3/libblake2/actions/workflows/kat-macos.yml/badge.svg)](https://github.com/PQWeb3/libblake2/actions/workflows/kat-macos.yml)
> [![Multi-platform KAT test (Linux & Windows)](https://github.com/PQWeb3/libblake2/actions/workflows/kat-Windows+linux.yml/badge.svg)](https://github.com/PQWeb3/libblake2/actions/workflows/kat-Windows+linux.yml)

[![clang-format check (Linux)](https://github.com/PQWeb3/libblake2/actions/workflows/format.yml/badge.svg)](https://github.com/PQWeb3/libblake2/actions/workflows/format.yml)
<br>
![License](badges/License-Apache%202.0-blue.svg)
![Language](badges/language-C99-blue.svg)
![Platform](badges/platform.svg)

A portable C implementation of the BLAKE2 cryptographic hash function, providing both BLAKE2b (up to 64-byte output) and BLAKE2s (up to 32-byte output) variants.

## Repository Layout

```
.
├── .github/
│   └── workflows/
│       ├── format.yml    # CI: clang-format check (Linux)
│       └── kat.yml       # CI: multi-platform KAT test
├── include/
│   └── blake2.h          # Public header: state structs, param structs, API declarations
├── src/
│   ├── blake2-impl.h     # Internal helper macros and utilities
│   ├── blake2b-ref.c     # BLAKE2b implementation
│   └── blake2s-ref.c     # BLAKE2s implementation
├── test/
│   ├── blake2-kat.h      # Known-Answer Test (KAT) vectors
│   ├── blake2b-test.c    # BLAKE2b test program
│   └── blake2s-test.c    # BLAKE2s test program
├── badges/               # badges for README
├── .clang-format
├── LICENSE
└── README.md
```

## Features

- Pure C, no external dependencies (only standard headers `stddef.h` and `stdint.h`)
- Portable across compilers and platforms: MSVC, GCC, Clang, and any C99-compatible compiler
- Both BLAKE2s and BLAKE2b variants
- Streaming API and one-shot (simple) API
- Supports key, salt, and personalization parameters
- Supports tree-hashing parameters (fanout, depth, node_offset, etc.)
- Portable packed-struct macro (`BLAKE2_PACKED`) for MSVC / GCC / Clang ensuring correct parameter layout
- Verified against the official Known-Answer Test (KAT) vectors from [blake2/blake2](https://github.com/BLAKE2/BLAKE2)

## Constants

| Constant | BLAKE2s | BLAKE2b |
|---|---|---|
| Block size (`BLOCKBYTES`) | 64 | 128 |
| Max output (`OUTBYTES`) | 32 | 64 |
| Max key (`KEYBYTES`) | 32 | 64 |
| Salt size (`SALTBYTES`) | 8 | 16 |
| Personalization size (`PERSONALBYTES`) | 8 | 16 |

## API

### Streaming API

```c
/* Initialization */
int blake2s_init(blake2s_state *S, size_t outlen);
int blake2s_init_key(blake2s_state *S, size_t outlen, const void *key, size_t keylen);
int blake2s_init_param(blake2s_state *S, const blake2s_param *P);
int blake2s_init_with_key_salt_personal(blake2s_state *S, size_t outlen,
                                        const void *key, size_t keylen,
                                        const void *salt, const void *personal);

/* Update and finalize */
int blake2s_update(blake2s_state *S, const void *in, size_t inlen);
int blake2s_final(blake2s_state *S, void *out, size_t outlen);
```

BLAKE2b exposes the equivalent `blake2b_*` functions, using `blake2b_state` and `blake2b_param`.

### Simple API

```c
int blake2s(void *out, size_t outlen, const void *in, size_t inlen,
            const void *key, size_t keylen);
int blake2b(void *out, size_t outlen, const void *in, size_t inlen,
            const void *key, size_t keylen);
```

Pass `key == NULL` or `keylen == 0` for unkeyed hashing.

### Return Values

All API functions return `int`: `0` on success, negative on error (invalid arguments, output length out of range, etc.).

## Integration

This project does not use CMake or Makefile. You compile the source files directly with your C compiler. Copy `include/blake2.h`, `src/blake2-impl.h`, and the variant source file(s) you need (`src/blake2s-ref.c` and/or `src/blake2b-ref.c`) into your project, then compile them alongside your own code. No library installation is required.

Recommended compilation with GCC:

```bash
gcc "src/blake2b-ref.c" "src/blake2s-ref.c" "test/blake2s-test.c" -o myprogram
```

Compile a single variant with its matching test:

```bash
gcc "src/blake2b-ref.c" "test/blake2b-test.c" -o blake2b-test
gcc "src/blake2s-ref.c" "test/blake2s-test.c" -o blake2s-test
```

Compile with your own application:

```bash
gcc "your_app.c" "src/blake2b-ref.c" "src/blake2s-ref.c" -o your_app
```

If `blake2.h` is placed in a different directory than your source file, add the include path:

```bash
gcc -Iinclude "your_app.c" "src/blake2b-ref.c" "src/blake2s-ref.c" -o your_app
```

MSVC works out of the box: the `BLAKE2_PACKED` macro automatically switches to `__pragma(pack(...))`.

> Note: `blake2-impl.h` is included by the `*-ref.c` files; it must remain available on the include path or in the same directory as the source files.

## Usage Examples

### One-shot hashing

```c
#include "blake2.h"
#include <stdio.h>
#include <stdint.h>

int main(void) {
    uint8_t out[BLAKE2B_OUTBYTES];
    const char *msg = "hello world";

    if (blake2b(out, sizeof(out), msg, 11, NULL, 0) != 0) {
        fprintf(stderr, "blake2b failed\n");
        return 1;
    }

    for (size_t i = 0; i < sizeof(out); i++)
        printf("%02x", out[i]);
    printf("\n");
    return 0;
}
```

### Streaming hashing

```c
#include "blake2.h"
#include <stdint.h>

blake2s_state S;
uint8_t out[BLAKE2S_OUTBYTES];

blake2s_init(&S, sizeof(out));
blake2s_update(&S, "hello ", 6);
blake2s_update(&S, "world", 5);
blake2s_final(&S, out, sizeof(out));
```

### Keyed hashing with salt and personalization

```c
#include "blake2.h"
#include <stdint.h>

blake2b_state S;
uint8_t out[BLAKE2B_OUTBYTES];
const uint8_t key[16] = { /* ... */ };
const uint8_t salt[BLAKE2B_SALTBYTES] = { /* ... */ };
const uint8_t personal[BLAKE2B_PERSONALBYTES] = { /* ... */ };

blake2b_init_with_key_salt_personal(&S, sizeof(out), key, sizeof(key),
                                    salt, personal);
blake2b_update(&S, data, data_len);
blake2b_final(&S, out, sizeof(out));
```

## Testing

The `test/` directory contains known-answer test (KAT) verification programs:

- `blake2b-test.c` — verifies BLAKE2b across keyed/unkeyed and streaming/one-shot cases
- `blake2s-test.c` — verifies BLAKE2s across the same cases
- `blake2-kat.h` — test vector data

The test vectors in `test/blake2-kat.h` are taken from the official [blake2/blake2](https://github.com/BLAKE2/BLAKE2) repository. Passing the test programs means this implementation matches the reference BLAKE2 output for all covered cases.

Build and run:

```bash
gcc "src/blake2b-ref.c" "test/blake2b-test.c" -o blake2b-test
./blake2b-test

gcc "src/blake2s-ref.c" "test/blake2s-test.c" -o blake2s-test
./blake2s-test
```

Each test program exits with 0 when all cases pass and non-zero if any case fails.

### Continuous Integration

- `format.yml` — runs `clang-format --dry-run --Werror` on Linux for all `.c` / `.h` files under `include/`, `src/`, and `test/`.
- `kat.yml` — builds and runs the KAT tests across Linux, macOS, and Windows with GCC, Clang, and MSVC (each system/compiler combination is labeled in the job and step names).

Both workflows run on `push` and can be triggered manually via `workflow_dispatch`; pull requests do not trigger them.

## Contributing

- **Formatting is mandatory**: all C sources must be formatted with `clang-format` (using the repository's `.clang-format`) before submitting a pull request. Run:

  ```bash
  clang-format -i include/blake2.h src/*.c src/*.h test/*.c
  ```

- **Commit messages and PR titles** must follow the `xxx：content` format (prefix followed by a full-width colon and the description), e.g.:

  ```
  fix：correct blake2b_final outlen check
  docs：add streaming example to README
  test：add KAT vectors for keyed BLAKE2s
  ```

## Notes

- `blake2s_param` and `blake2b_param` are packed. The header enforces at compile time (`BLAKE2_DUMMY_*`) that their sizes equal `BLAKE2S_OUTBYTES` (32) and `BLAKE2B_OUTBYTES` (64) respectively; compilation fails if the packing attribute is unsupported.
- `outlen` must not exceed the variant's `OUTBYTES`, and `keylen` must not exceed `KEYBYTES`; otherwise the API returns an error.
- This is a portable implementation, prioritizing clarity and portability over speed. It has no platform-specific SIMD optimization. For higher performance in production, consider the official BLAKE2 SSE/AVX optimized implementations.

## License

Licensed under the Apache License 2.0. See the [LICENSE](LICENSE) file for details.