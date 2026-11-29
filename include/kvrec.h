/* kvrec: a reader for KVR, a small length-prefixed key/value settings format.
 *
 * A KVR buffer is:
 *   - the magic "KVR1" (4 bytes);
 *   - a record count (1 byte);
 *   - that many records, each a key length (1 byte), the key, a value length (1 byte) and the value.
 *
 * Keys are matched without regard to case. The reader knows four keys: "width", "height", "channels" and
 * "frame-rate". Their values are unsigned decimal numbers of 1 to 9 digits. Records with other keys are
 * counted and skipped. A known key may appear at most once, and no bytes may follow the last record.
 */
#ifndef KVREC_H
#define KVREC_H

#include <stddef.h>
#include <stdint.h>

enum kvrec_status {
    KVREC_OK = 0,
    KVREC_ERR_MAGIC,      /* the buffer does not start with the magic and a record count */
    KVREC_ERR_TRUNCATED,  /* a record runs past the end of the buffer */
    KVREC_ERR_VALUE,      /* a known key's value is not 1 to 9 decimal digits */
    KVREC_ERR_DUPLICATE,  /* a known key appears twice */
    KVREC_ERR_TRAILING,   /* bytes follow the last record */
};

struct kvrec_settings {
    uint32_t width;
    uint32_t height;
    uint32_t channels;
    uint32_t frame_rate;
    uint32_t unknown_keys;  /* records whose key is not one of the four above */
};

/* Reads the `len` bytes at `buf` into `out`. Returns KVREC_OK, or the first error found, in which case
 * `out` is left unchanged. A known key that does not appear leaves its setting 0. */
enum kvrec_status kvrec_parse(const uint8_t *buf, size_t len, struct kvrec_settings *out);

/* A short English description of `status`. */
const char *kvrec_status_text(enum kvrec_status status);

#endif
