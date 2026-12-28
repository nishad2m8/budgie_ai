// SPDX-License-Identifier: Apache-2.0
//
// Large buffers: PSRAM when the board has it, internal RAM otherwise.
#pragma once

#include <stddef.h>
#include "esp_heap_caps.h"

static inline void *app_malloc_large(size_t size)
{
    return heap_caps_malloc_prefer(size, 2, MALLOC_CAP_SPIRAM, MALLOC_CAP_DEFAULT);
}

static inline void *app_calloc_large(size_t n, size_t size)
{
    return heap_caps_calloc_prefer(n, size, 2, MALLOC_CAP_SPIRAM, MALLOC_CAP_DEFAULT);
}
