# kvrec

## What the code does

`kvrec` reads KVR, a small length-prefixed key/value settings format:

- the magic `KVR1` (4 bytes);
- a record count (1 byte);
- that many records, each a key length (1 byte), the key, a value length (1 byte) and the value.

The reader knows four keys, `width`, `height`, `channels` and `frame-rate`, and matches them without regard to case.
Their values are unsigned decimal numbers of 1 to 9 digits. Records with other keys are counted and skipped.

| Path | What it is |
|---|---|
| `include/kvrec.h` | the API and a description of the format |
| `src/kvrec.c` | the reader |
| `fuzz/kvrec_fuzzer.c` | a libFuzzer harness (`LLVMFuzzerTestOneInput`) that parses each input |
| `fuzz/corpus/` | two sample KVR files to seed the fuzzer |
| `.formallabs/build.json` | the build recipe FormalLabs reads |
| `.github/workflows/formallabs.yml` | the workflow that asks FormalLabs to check each push |

## Build and fuzz locally

You need clang with libFuzzer, AddressSanitizer and UndefinedBehaviorSanitizer.

```sh
make CC=clang          # builds build/kvrec_fuzzer
make CC=clang fuzz     # fuzzes for 60 seconds, starting from fuzz/corpus
```

## FormalLabs

On every push, `.github/workflows/formallabs.yml` calls the FormalLabs reusable workflow. FormalLabs builds the
sources named in `.formallabs/build.json` at the pushed commit and checks them. It lists each place it cannot prove
safe as "unproven", by file and line. An unproven place is not a confirmed bug: only a sanitizer report from the
harness shows that one exists.

The workflow pins the FormalLabs reusable workflow to its release commit,
`6b464cb6d3f26e910c8c12f1257df51a79a8c1b9`.
