/* kvrec.c: the KVR reader. The format is described in include/kvrec.h. */
#include "kvrec.h"

#include <stdbool.h>
#include <string.h>

enum field { FIELD_WIDTH, FIELD_HEIGHT, FIELD_CHANNELS, FIELD_FRAME_RATE, FIELD_COUNT };

#define KEY_BUF_SIZE 16  /* the longest key the reader compares, and its terminating NUL */
#define MAX_DIGITS 9     /* 999999999 fits in a uint32_t */

/* The known keys, in field order. */
static const char field_names[FIELD_COUNT][KEY_BUF_SIZE] = {
    "width", "height", "channels", "frame-rate",
};

static const uint8_t magic[4] = {'K', 'V', 'R', '1'};

/* The byte at `pos`, or 0 past the end of the buffer. Every read of the input goes through here. */
static uint8_t byte_at(const uint8_t *buf, size_t len, size_t pos)
{
    return pos < len ? buf[pos] : 0;
}

static char lower_ascii(uint8_t c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : (char)c;
}

/* The field named by the `key_len`-byte key at `pos`, or FIELD_COUNT if the key is not a known one.
 * The key is copied into a NUL-terminated buffer, lower-cased, and compared with each known name,
 * terminator included, so a known name followed by more bytes does not match. */
static size_t field_of_key(const uint8_t *buf, size_t len, size_t pos, size_t key_len)
{
    char key[KEY_BUF_SIZE];

    if (key_len >= sizeof key)  /* too long to be a known key */
        return FIELD_COUNT;
    key[key_len] = '\0';
    for (size_t i = 0; i < key_len; i++)
        key[i] = lower_ascii(byte_at(buf, len, pos + i));
    for (size_t field = 0; field < FIELD_COUNT; field++) {
        if (memcmp(key, field_names[field], key_len + 1) == 0)
            return field;
    }
    return FIELD_COUNT;
}

/* The value of the `n` decimal digits at `pos`, or -1 unless they are 1 to MAX_DIGITS digits. */
static int64_t decimal_at(const uint8_t *buf, size_t len, size_t pos, size_t n)
{
    uint32_t value = 0;

    if (n == 0 || n > MAX_DIGITS)
        return -1;
    for (size_t i = 0; i < n; i++) {
        uint8_t c = byte_at(buf, len, pos + i);
        if (c < '0' || c > '9')
            return -1;
        value = value * 10u + (uint32_t)(c - '0');
    }
    return value;
}

enum kvrec_status kvrec_parse(const uint8_t *buf, size_t len, struct kvrec_settings *out)
{
    uint32_t values[FIELD_COUNT] = {0};
    bool seen[FIELD_COUNT] = {false};
    uint32_t unknown_keys = 0;
    size_t pos = sizeof magic + 1;  /* the first record follows the magic and the count */

    if (len < pos)
        return KVREC_ERR_MAGIC;
    for (size_t i = 0; i < sizeof magic; i++) {
        if (byte_at(buf, len, i) != magic[i])
            return KVREC_ERR_MAGIC;
    }
    size_t count = byte_at(buf, len, sizeof magic);

    for (size_t record = 0; record < count; record++) {
        if (len - pos < 1)
            return KVREC_ERR_TRUNCATED;
        size_t key_len = byte_at(buf, len, pos);
        pos += 1;
        if (len - pos < key_len + 1)  /* the key and the value length after it */
            return KVREC_ERR_TRUNCATED;
        size_t field = field_of_key(buf, len, pos, key_len);
        pos += key_len;
        size_t value_len = byte_at(buf, len, pos);
        pos += 1;
        if (len - pos < value_len)
            return KVREC_ERR_TRUNCATED;
        if (field < FIELD_COUNT) {
            int64_t value = decimal_at(buf, len, pos, value_len);
            if (value < 0)
                return KVREC_ERR_VALUE;
            if (seen[field])
                return KVREC_ERR_DUPLICATE;
            seen[field] = true;
            values[field] = (uint32_t)value;
        } else {
            unknown_keys += 1;
        }
        pos += value_len;
    }
    if (pos != len)
        return KVREC_ERR_TRAILING;

    struct kvrec_settings result = {
        .width = values[FIELD_WIDTH],
        .height = values[FIELD_HEIGHT],
        .channels = values[FIELD_CHANNELS],
        .frame_rate = values[FIELD_FRAME_RATE],
        .unknown_keys = unknown_keys,
    };
    *out = result;
    return KVREC_OK;
}

const char *kvrec_status_text(enum kvrec_status status)
{
    switch (status) {
    case KVREC_OK:
        return "ok";
    case KVREC_ERR_MAGIC:
        return "not a KVR buffer";
    case KVREC_ERR_TRUNCATED:
        return "a record runs past the end of the buffer";
    case KVREC_ERR_VALUE:
        return "a value is not 1 to 9 decimal digits";
    case KVREC_ERR_DUPLICATE:
        return "a known key appears twice";
    case KVREC_ERR_TRAILING:
        return "bytes follow the last record";
    }
    return "unknown status";
}
