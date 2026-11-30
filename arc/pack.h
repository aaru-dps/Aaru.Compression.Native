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

#ifndef AARU_COMPRESSION_NATIVE__ARC_PACK_H_
#define AARU_COMPRESSION_NATIVE__ARC_PACK_H_

#include <stddef.h>
#include "../library.h"

/* ARC non-repeat packing (RLE90) shared by the ARC methods that apply it after another stage.
 * *out_len is the capacity on entry and the bytes written on return.
 * Returns AARU_ERROR_BUFFER_TOO_SMALL if the output did not fit, AARU_ERROR_NONE otherwise. */
AARU_LOCAL int arc_unpack_ncr(const unsigned char *in_buf, size_t in_len, unsigned char *out_buf, size_t *out_len);

#endif /* AARU_COMPRESSION_NATIVE__ARC_PACK_H_ */
