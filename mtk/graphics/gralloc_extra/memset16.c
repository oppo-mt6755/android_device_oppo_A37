/* SPDX-License-Identifier: Apache-2.0 */

#include <stddef.h>
#include <stdint.h>

/* Legacy libcutils ABI used by gralloc. The length is in bytes. */
void android_memset16(uint16_t *dst, uint16_t value, size_t size)
{
    for (size_t i = 0; i < size / sizeof(*dst); ++i)
        dst[i] = value;
}
