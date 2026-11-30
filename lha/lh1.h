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

#ifndef AARU_COMPRESSION_NATIVE__LHA_LH1_H_
#define AARU_COMPRESSION_NATIVE__LHA_LH1_H_

#include <stdint.h>
#include <stddef.h>
#include "../library.h"

AARU_EXPORT int AARU_CALL lha_decompress_lh1(const uint8_t *in_buf, size_t in_len, uint8_t *out_buf, size_t *out_len);

/* LZHUF variants sharing the -lh1- adaptive Huffman decoder */
typedef enum
{
    LH1_VARIANT_LHA  = 0, /* LHA -lh1-: stops at the expected size, LArc-style window preset */
    LH1_VARIANT_ARC7 = 1  /* SEA ARC 7 method 10: symbol 256 ends the stream, 58 spaces preset */
} lh1_variant;

/* Returns AARU_ERROR_NONE or an AARU_ERROR_* code. *out_len is the capacity on entry, the bytes written on return. */
AARU_LOCAL int lh1_decode(const uint8_t *in_buf, size_t in_len, uint8_t *out_buf, size_t *out_len,
                          lh1_variant variant);

#endif /* AARU_COMPRESSION_NATIVE__LHA_LH1_H_ */
