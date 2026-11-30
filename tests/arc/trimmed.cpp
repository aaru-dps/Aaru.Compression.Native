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

#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "../../library.h"
#include "../crc32.h"
#include "gtest/gtest.h"

// Raw ARC 7.10 method 10 ("Trimmed") payloads cut from the ARC 7.10 test corpus.
// ALICE29.TXT from 1FILE/DEFAULTS.ARC, OBJ1 and PIC from CORPUS/DEFAULTS.ARC (CALGARY subdirectory).
#define ALICE_SRC_SIZE 62007
#define ALICE_DST_SIZE 152089
#define ALICE_CRC32    0x66007dba

#define OBJ1_SRC_SIZE 10472
#define OBJ1_DST_SIZE 21504
#define OBJ1_CRC32    0xc7b0cd26

#define PIC_SRC_SIZE 50511
#define PIC_DST_SIZE 513216
#define PIC_CRC32    0x4b17e59c

static uint8_t *load_trimmed_fixture(const char *name, size_t size)
{
    char path[PATH_MAX];
    char filename[PATH_MAX];

    getcwd(path, PATH_MAX);
    snprintf(filename, PATH_MAX, "%s/data/%s", path, name);

    FILE *file = fopen(filename, "rb");
    if(!file) return nullptr;

    auto *buffer = (uint8_t *)malloc(size);
    if(buffer && fread(buffer, 1, size, file) != size)
    {
        free(buffer);
        buffer = nullptr;
    }

    fclose(file);
    return buffer;
}

static void check_trimmed(const char *name, size_t src_size, size_t dst_size, uint32_t expected_crc)
{
    uint8_t *src = load_trimmed_fixture(name, src_size);
    ASSERT_NE(src, nullptr);

    size_t destLen = dst_size;
    auto  *outBuf  = (uint8_t *)malloc(dst_size);

    auto err = arc_decompress_trimmed(src, src_size, outBuf, &destLen);

    EXPECT_EQ(err, 0);
    EXPECT_EQ(destLen, dst_size);
    EXPECT_EQ(crc32_data(outBuf, dst_size), expected_crc);

    free(outBuf);
    free(src);
}

TEST(trimmed, alice29) { check_trimmed("arctrimmed.bin", ALICE_SRC_SIZE, ALICE_DST_SIZE, ALICE_CRC32); }

TEST(trimmed, obj1) { check_trimmed("arctrimmed_obj1.bin", OBJ1_SRC_SIZE, OBJ1_DST_SIZE, OBJ1_CRC32); }

TEST(trimmed, pic) { check_trimmed("arctrimmed_pic.bin", PIC_SRC_SIZE, PIC_DST_SIZE, PIC_CRC32); }

TEST(trimmed, buffer_too_small)
{
    uint8_t *src = load_trimmed_fixture("arctrimmed.bin", ALICE_SRC_SIZE);
    ASSERT_NE(src, nullptr);

    size_t destLen = ALICE_DST_SIZE - 1;
    auto  *outBuf  = (uint8_t *)malloc(ALICE_DST_SIZE - 1);

    auto err = arc_decompress_trimmed(src, ALICE_SRC_SIZE, outBuf, &destLen);

    EXPECT_EQ(err, AARU_ERROR_BUFFER_TOO_SMALL);
    EXPECT_LE(destLen, (size_t)(ALICE_DST_SIZE - 1));

    free(outBuf);
    free(src);
}

TEST(trimmed, truncated_input)
{
    uint8_t *src = load_trimmed_fixture("arctrimmed.bin", ALICE_SRC_SIZE);
    ASSERT_NE(src, nullptr);

    size_t destLen = ALICE_DST_SIZE;
    auto  *outBuf  = (uint8_t *)malloc(ALICE_DST_SIZE);

    // Without the end of stream symbol the data is incomplete
    auto err = arc_decompress_trimmed(src, ALICE_SRC_SIZE / 2, outBuf, &destLen);

    EXPECT_NE(err, 0);

    free(outBuf);
    free(src);
}

TEST(trimmed, invalid_arguments)
{
    uint8_t in[1] = {0};
    uint8_t out[1];
    size_t  outLen = sizeof(out);

    EXPECT_EQ(arc_decompress_trimmed(nullptr, 1, out, &outLen), AARU_ERROR_INVALID_ARGUMENT);
    EXPECT_EQ(arc_decompress_trimmed(in, 0, out, &outLen), AARU_ERROR_INVALID_ARGUMENT);
    EXPECT_EQ(arc_decompress_trimmed(in, 1, nullptr, &outLen), AARU_ERROR_INVALID_ARGUMENT);
    EXPECT_EQ(arc_decompress_trimmed(in, 1, out, nullptr), AARU_ERROR_INVALID_ARGUMENT);
}
