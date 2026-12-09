/*
 * This file is part of the Aaru Data Preservation Suite.
 * Copyright (c) 2019-2026 Natalia Portillo.
 * Copyright © 2018-2019 David Ryskalczyk
 *
 * This library is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2.1 of the
 * License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../library.h"
#include "apple_rle.h"

static int32_t apple_rle_decode(uint8_t *dst_buffer, int32_t dst_size, const uint8_t *src_buffer, int32_t src_size)
{
    // Kept per call: a buffer is always a whole number of chunks, and static state would be shared between threads
    int32_t count         = 0;
    bool    nextA         = true;  // true if A, false if B
    uint8_t repeatedByteA = 0, repeatedByteB = 0;
    bool    repeatMode = false;  // true if we're repeating, false if we're just copying
    int32_t in_pos = 0, out_pos = 0;

    while(in_pos <= src_size && out_pos < dst_size)
    {
        if(repeatMode && count > 0)
        {
            (count)--;

            if(nextA)
            {
                nextA = false;

                dst_buffer[out_pos++] = repeatedByteA;
                continue;
            }

            nextA = true;

            dst_buffer[out_pos++] = repeatedByteB;
            continue;
        }

        if(!repeatMode && count > 0)
        {
            count--;

            dst_buffer[out_pos++] = src_buffer[in_pos++];
            continue;
        }

        if(in_pos == src_size) break;

        while(true)
        {
            uint8_t b1 = src_buffer[in_pos++];
            uint8_t b2 = src_buffer[in_pos++];
            int16_t s  = (int16_t)((b1 << 8) | b2);

            if(s == 0 || s >= DART_CHUNK || s <= -DART_CHUNK) continue;

            if(s < 0)
            {
                repeatMode    = true;
                repeatedByteA = src_buffer[in_pos++];
                repeatedByteB = src_buffer[in_pos++];
                count         = (-s * 2) - 1;
                nextA         = false;

                dst_buffer[out_pos++] = repeatedByteA;
                break;
            }

            repeatMode = false;
            count      = (s * 2) - 1;

            dst_buffer[out_pos++] = src_buffer[in_pos++];
            break;
        }
    }

    return out_pos;
}

AARU_EXPORT int32_t AARU_CALL AARU_apple_rle_decode_buffer(const uint8_t *src_buffer, size_t src_size,
                                                           uint8_t *dst_buffer, size_t *dst_size)
{
    int32_t written;

    if(!src_buffer || !dst_buffer || !dst_size) return AARU_ERROR_INVALID_ARGUMENT;

    written = apple_rle_decode(dst_buffer, (int32_t)*dst_size, src_buffer, (int32_t)src_size);

    if(written < 0) return AARU_ERROR_FAILURE;

    *dst_size = (size_t)written;
    return AARU_ERROR_NONE;
}
