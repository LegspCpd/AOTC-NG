/* SPDX-License-Identifier: GPL-3.0-or-later
   Copyright 2026 the ScarletNX contributors */
#ifndef SNX_ANDROID_GLES2_PACK_H
#define SNX_ANDROID_GLES2_PACK_H
/* The pack layout of a read of width x height pixels of 4 bytes: the bytes of a row, the stride between rows, the
   offset of the first row and the bytes the layout ends at. False for a negative pack state or a layout past
   SIZE_MAX, which the guest could not have set through glPixelStorei. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t row, stride, offset, end;
} G2PackLayout;

static inline bool g2_pack_layout(int32_t row_length, int32_t skip_rows, int32_t skip_pixels, int32_t alignment,
                                  int width, int height, G2PackLayout* out) {
    *out = (G2PackLayout){0};
    if (row_length < 0 || skip_rows < 0 || skip_pixels < 0 || alignment <= 0) return false;
    if (width <= 0 || height <= 0) return true;
    size_t align = (size_t)alignment;
    size_t row = (size_t)width * 4;
    size_t length = (size_t)(row_length ? row_length : width) * 4;
    if (length > SIZE_MAX - (align - 1)) return false;
    size_t stride = (length + align - 1) / align * align;
    size_t offset = (size_t)skip_pixels * 4;
    if (stride && (size_t)skip_rows > (SIZE_MAX - offset) / stride) return false;
    offset += (size_t)skip_rows * stride;
    size_t end = offset;
    if (height > 1) {
        if (stride > (SIZE_MAX - end) / (size_t)(height - 1)) return false;
        end += stride * (size_t)(height - 1);
    }
    if (row > SIZE_MAX - end) return false;
    end += row;
    out->row = row, out->stride = stride, out->offset = offset, out->end = end;
    return true;
}

#endif
