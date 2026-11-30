/*
 * This file is part of the Aaru Data Preservation Suite.
 * Copyright (c) 2019-2026 Natalia Portillo.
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

/*
 * SEA ARC 7.x method 10 ("Trimmed"), reverse engineered from XARC.EXE 7.10 (October 1990).
 *
 * It is LZHUF (Okumura), the same coding as LHA -lh1-:
 *  - a 314 symbol adaptive Huffman code for literals and match lengths, rebuilt when the root weight reaches 0x8000;
 *  - match positions within a 4096 byte window, as a static Huffman coded upper 6 bits plus 6 raw bits;
 *  - bits are read most significant first.
 * It differs from -lh1- in that symbol 256 marks the end of the stream (so a match length is symbol - 254),
 * and the window holds 58 spaces just before the first output byte instead of the LArc pattern.
 *
 * The LZHUF output is then expanded with ARC's non-repeat packing (RLE90), as in methods 3, 6 and 7.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "../library.h"
#include "../lha/lh1.h"
#include "pack.h"

AARU_EXPORT int32_t AARU_CALL arc_decompress_trimmed(const uint8_t *src_buffer, size_t src_size, uint8_t *dst_buffer,
                                                     size_t *dst_size)
{
    uint8_t *packed;
    size_t   packed_size;
    int      result;

    if(!src_buffer || !dst_buffer || !dst_size || src_size == 0) return AARU_ERROR_INVALID_ARGUMENT;

    /* RLE90 never shrinks by more than half (a literal 0x90 is stored as 90 00), so twice the output plus a
     * pending escape is enough for any stream that fits; anything longer cannot fit either. */
    if(*dst_size > (SIZE_MAX - 2) / 2) return AARU_ERROR_INVALID_ARGUMENT;

    packed_size = *dst_size * 2 + 2;
    packed      = (uint8_t *)malloc(packed_size);

    if(!packed) return AARU_ERROR_NO_MEMORY;

    result = lh1_decode(src_buffer, src_size, packed, &packed_size, LH1_VARIANT_ARC7);

    if(result == AARU_ERROR_NONE)
        result = arc_unpack_ncr(packed, packed_size, dst_buffer, dst_size);
    else
        *dst_size = 0;

    free(packed);
    return result;
}
