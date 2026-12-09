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

#include <stddef.h>
#include <stdint.h>

#include "library.h"
#include "3rdparty/lzlib/lzlib.h"

// Reads decoded data into dst_buffer. Once dst_buffer is full, probes for one more byte: if the stream
// still produces data, the output would be truncated. Returns bytes read (>= 0) or an AARU_ERROR_* code.
static int lzip_drain(void *ctx, uint8_t *dst_buffer, int32_t dst_size, int32_t *out_pos)
{
    uint8_t probe;
    int     rd;

    if(*out_pos < dst_size)
    {
        rd = LZ_decompress_read(ctx, dst_buffer + *out_pos, dst_size - *out_pos);
        if(rd < 0) return AARU_ERROR_FAILURE;
        *out_pos += rd;
        return rd;
    }

    rd = LZ_decompress_read(ctx, &probe, 1);
    if(rd < 0) return AARU_ERROR_FAILURE;
    if(rd > 0) return AARU_ERROR_BUFFER_TOO_SMALL;
    return 0;
}

// Returns the number of decoded bytes, or a negative AARU_ERROR_* code.
static int32_t lzip_decode(uint8_t *dst_buffer, int32_t dst_size, const uint8_t *src_buffer, int32_t src_size)
{
    int           max_in_size;
    void         *ctx;
    enum LZ_Errno lz_err;
    int32_t       in_pos = 0, out_pos = 0, in_size;
    int           rd;

    // Initialize the decoder
    ctx    = LZ_decompress_open();
    lz_err = LZ_decompress_errno(ctx);

    if(lz_err != LZ_ok)
    {
        // Ensure freed
        LZ_decompress_close(ctx);
        return lz_err == LZ_mem_error ? AARU_ERROR_NO_MEMORY : AARU_ERROR_FAILURE;
    }

    // Check maximum lzip buffer input size
    max_in_size = LZ_decompress_write_size(ctx);
    if(src_size < max_in_size) max_in_size = src_size;

    // Feed all the input, draining decoded data as it becomes available
    while(in_pos < src_size)
    {
        if(src_size - in_pos < max_in_size) max_in_size = src_size - in_pos;

        in_size = LZ_decompress_write(ctx, src_buffer + in_pos, max_in_size);

        if(in_size < 0)
        {
            LZ_decompress_close(ctx);
            return AARU_ERROR_FAILURE;
        }

        in_pos += in_size;

        rd = lzip_drain(ctx, dst_buffer, dst_size, &out_pos);

        if(rd < 0)
        {
            LZ_decompress_close(ctx);
            return rd;
        }

        // Neither input accepted nor output produced: the decoder cannot make progress
        if(in_size == 0 && rd == 0)
        {
            LZ_decompress_close(ctx);
            return AARU_ERROR_FAILURE;
        }
    }

    LZ_decompress_finish(ctx);

    // Drain what is left until the decoder reports the whole stream has been read
    while(LZ_decompress_finished(ctx) != 1)
    {
        rd = lzip_drain(ctx, dst_buffer, dst_size, &out_pos);

        if(rd < 0)
        {
            LZ_decompress_close(ctx);
            return rd;
        }

        // No more data but not finished: the compressed stream is incomplete
        if(rd == 0 && LZ_decompress_finished(ctx) != 1)
        {
            LZ_decompress_close(ctx);
            return AARU_ERROR_FAILURE;
        }
    }

    // Free buffers
    LZ_decompress_close(ctx);

    return out_pos;
}

static int32_t lzip_encode(uint8_t *dst_buffer, int32_t dst_size, const uint8_t *src_buffer, int32_t src_size,
                           int32_t dictionary_size, int32_t match_len_limit)
{
    int           max_in_size;
    void         *ctx;
    enum LZ_Errno lz_err;
    int32_t       in_pos = 0, out_pos = 0, in_size;
    int           rd;

    // Initialize the decoder
    // The last parameter is the size limit of the compressed member, not the size of the input
    ctx    = LZ_compress_open(dictionary_size, match_len_limit, INT64_MAX);
    lz_err = LZ_compress_errno(ctx);

    if(lz_err != LZ_ok)
    {
        // Ensure freed
        LZ_compress_close(ctx);
        return 0;
    }

    // Check maximum lzip buffer input size
    max_in_size = LZ_compress_write_size(ctx);
    if(src_size < max_in_size) max_in_size = src_size;

    // Compress buffer
    while(in_pos < src_size && out_pos < dst_size)
    {
        if(src_size - in_pos < max_in_size) max_in_size = src_size - in_pos;

        in_size = LZ_compress_write(ctx, src_buffer + in_pos, max_in_size);

        if(in_size < 0)
        {
            LZ_compress_close(ctx);
            return 0;
        }

        in_pos += in_size;

        rd = LZ_compress_read(ctx, dst_buffer + out_pos, dst_size - out_pos);

        if(rd < 0)
        {
            LZ_compress_close(ctx);
            return 0;
        }

        out_pos += rd;

        if(LZ_compress_finished(ctx) == 1) break;
    }

    LZ_compress_finish(ctx);

    if(out_pos < dst_size)
    {
        do {
            rd = LZ_compress_read(ctx, dst_buffer + out_pos, dst_size - out_pos);

            if(rd < 0)
            {
                LZ_compress_close(ctx);
                return 0;
            }

            out_pos += rd;

            if(LZ_compress_finished(ctx) == 1) break;
        } while(rd > 0 && out_pos < dst_size);
    }

    // Free buffers
    LZ_compress_close(ctx);

    return out_pos;
}

AARU_EXPORT int32_t AARU_CALL AARU_lzip_decode_buffer(const uint8_t *src_buffer, size_t src_size, uint8_t *dst_buffer,
                                                      size_t *dst_size)
{
    int32_t written;

    if(!src_buffer || !dst_buffer || !dst_size) return AARU_ERROR_INVALID_ARGUMENT;

    written = lzip_decode(dst_buffer, (int32_t)*dst_size, src_buffer, (int32_t)src_size);

    if(written < 0) return written;
    if(written == 0) return AARU_ERROR_FAILURE;

    *dst_size = (size_t)written;
    return AARU_ERROR_NONE;
}

AARU_EXPORT int32_t AARU_CALL AARU_lzip_encode_buffer(const uint8_t *src_buffer, size_t src_size, uint8_t *dst_buffer,
                                                      size_t *dst_size, int32_t dictionary_size,
                                                      int32_t match_len_limit)
{
    int32_t written;

    if(!src_buffer || !dst_buffer || !dst_size) return AARU_ERROR_INVALID_ARGUMENT;

    written = lzip_encode(dst_buffer, (int32_t)*dst_size, src_buffer, (int32_t)src_size, dictionary_size,
                          match_len_limit);

    if(written <= 0) return AARU_ERROR_FAILURE;

    *dst_size = (size_t)written;
    return AARU_ERROR_NONE;
}
