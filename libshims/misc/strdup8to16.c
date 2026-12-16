/* libs/cutils/strdup8to16.c
**
** Copyright 2006, The Android Open Source Project
**
** Licensed under the Apache License, Version 2.0 (the "License");
** you may not use this file except in compliance with the License.
** You may obtain a copy of the License at
**
**     http://www.apache.org/licenses/LICENSE-2.0
**
** Unless required by applicable law or agreed to in writing, software
** distributed under the License is distributed on an "AS IS" BASIS,
** WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
** See the License for the specific language governing permissions and
** limitations under the License.
*/

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <uchar.h>

// Decode modified UTF-8 used by the legacy RIL. Preserve surrogate code units
// and accept four-byte UTF-8 sequences as a pair of UTF-16 code units.
static uint32_t nextCodePoint(const unsigned char **input)
{
    const unsigned char *cursor = *input;
    unsigned char lead = *cursor++;
    *input = cursor;
    if ((lead & 0xc0) == 0x80) return 0xfffd;

    // Match the sequence lengths and invalid-byte handling in libcutils.
    unsigned length = ((0xe5000000u >> ((lead >> 3) & 0x1e)) & 3) + 1;
    const unsigned char masks[] = {0xff, 0x1f, 0x0f, 0x07};
    uint32_t codePoint = lead & masks[length - 1];
    for (unsigned i = 1; i < length; ++i) {
        if ((*cursor & 0xc0) != 0x80) return 0xfffd;
        codePoint = (codePoint << 6) | (*cursor++ & 0x3f);
        *input = cursor;
    }
    return codePoint;
}

char16_t *strdup8to16(const char *input, size_t *outLength)
{
    if (!input || !outLength) return NULL;
    *outLength = 0;

    // The number of input bytes bounds the number of UTF-16 code units.
    size_t size = strlen(input);
    if (size > SIZE_MAX / sizeof(char16_t)) return NULL;
    char16_t *result = malloc((size ? size : 1) * sizeof(char16_t));
    if (!result) return NULL;

    char16_t *output = result;
    const unsigned char *cursor = (const unsigned char *)input;
    while (*cursor) {
        uint32_t codePoint = nextCodePoint(&cursor);
        if (codePoint <= 0xffff) {
            *output++ = (char16_t)codePoint;
        } else if (codePoint <= 0x10fffd) {
            *output++ = 0xd800 | ((codePoint - 0x10000) >> 10);
            *output++ = 0xdc00 | ((codePoint - 0x10000) & 0x3ff);
        } else {
            *output++ = 0xfffd;
        }
    }
    // The legacy API returns an explicit length, with no terminator.
    *outLength = output - result;
    return result;
}
