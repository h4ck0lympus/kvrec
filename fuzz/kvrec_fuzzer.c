/* A libFuzzer harness for kvrec: every input is parsed as a KVR buffer. */
#include <stddef.h>
#include <stdint.h>

#include "kvrec.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct kvrec_settings settings;

    kvrec_parse(data, size, &settings);
    return 0;
}
