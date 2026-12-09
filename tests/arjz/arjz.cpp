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
#include <unistd.h>

#include "../../library.h"
#include "../crc32.h"
#include "gtest/gtest.h"

#define EXPECTED_CRC32    0x66007DBA
#define EXPECTED_ORIGSIZE 152089

static const uint8_t *buffer_arjz;

class arjz_defaultFixture : public ::testing::Test
{
protected:
    void SetUp()
    {
        char path[PATH_MAX];
        char filename[PATH_MAX];
        getcwd(path, PATH_MAX);
        snprintf(filename, PATH_MAX, "%s/data/arjz_default.bin", path);
        FILE *file = fopen(filename, "rb");
        buffer_arjz = (const uint8_t *)malloc(52577);
        fread((void *)buffer_arjz, 1, 52577, file);
        fclose(file);
    }
    void TearDown() { free((void *)buffer_arjz); }
};

TEST_F(arjz_defaultFixture, arjz_default)
{
    size_t destLen = EXPECTED_ORIGSIZE;
    auto  *outBuf  = (uint8_t *)malloc(EXPECTED_ORIGSIZE);

    auto err = arjz_decompress_method1(buffer_arjz, 52577, outBuf, &destLen);

    EXPECT_EQ(err, 0);
    EXPECT_EQ(destLen, (size_t)EXPECTED_ORIGSIZE);

    auto crc = crc32_data(outBuf, EXPECTED_ORIGSIZE);
    free(outBuf);
    EXPECT_EQ(crc, EXPECTED_CRC32);
}

/* ---- ARJZ v55 (custom extended DEFLATE) ---- */

static const uint8_t *buffer_arjz_v55;

class arjz_v55Fixture : public ::testing::Test
{
protected:
    void SetUp()
    {
        char path[PATH_MAX];
        char filename[PATH_MAX];
        getcwd(path, PATH_MAX);
        snprintf(filename, PATH_MAX, "%s/data/arjz_v55_new.bin", path);
        FILE *file = fopen(filename, "rb");
        buffer_arjz_v55 = (const uint8_t *)malloc(52010);
        fread((void *)buffer_arjz_v55, 1, 52010, file);
        fclose(file);
    }
    void TearDown() { free((void *)buffer_arjz_v55); }
};

TEST_F(arjz_v55Fixture, arjz_v55_deflatez)
{
    size_t destLen = EXPECTED_ORIGSIZE;
    auto  *outBuf  = (uint8_t *)malloc(EXPECTED_ORIGSIZE);

    auto err = arjz_decompress_buffer(buffer_arjz_v55, 52010, outBuf, &destLen, EXPECTED_ORIGSIZE);

    EXPECT_EQ(err, 0);
    EXPECT_EQ(destLen, (size_t)EXPECTED_ORIGSIZE);

    auto crc = crc32_data(outBuf, EXPECTED_ORIGSIZE);
    free(outBuf);
    EXPECT_EQ(crc, EXPECTED_CRC32);
}

/* ---- ARJZ v55 preprocessing: samples made with ARJZ 0.50 and checked to extract with UNARJZ 0.50 ---- */

typedef int (AARU_CALL *arjz_v55_decoder)(const uint8_t *, size_t, uint8_t *, size_t *, size_t);

static void arjz_v55_check(const char *name, size_t src_len, size_t orig_len, uint32_t expected_crc,
                           arjz_v55_decoder decode)
{
    char path[PATH_MAX];
    char filename[PATH_MAX];
    getcwd(path, PATH_MAX);
    snprintf(filename, PATH_MAX, "%s/data/%s", path, name);

    FILE *file = fopen(filename, "rb");
    ASSERT_NE(file, nullptr);
    auto *buffer = (uint8_t *)malloc(src_len);
    ASSERT_EQ(fread(buffer, 1, src_len, file), src_len);
    fclose(file);

    size_t destLen = orig_len;
    auto  *outBuf  = (uint8_t *)malloc(orig_len);

    auto err = decode(buffer, src_len, outBuf, &destLen, orig_len);

    EXPECT_EQ(err, 0);
    EXPECT_EQ(destLen, orig_len);

    auto crc = crc32_data(outBuf, orig_len);
    free(buffer);
    free(outBuf);
    EXPECT_EQ(crc, expected_crc);
}

/* Text mixed with 8 bit mono, 16 bit stereo and 24 bit mono samples: multimedia blocks of 1, 2 and 3 byte items */
TEST(arjz_v55Preprocess, arjz_v55_multimedia)
{ arjz_v55_check("arjz_v55_multimedia.bin", 39438, 126381, 0x1e25d51c, arjz_decompress_buffer); }

/* A Win32 DLL: the file header flags it as a 32 bit executable, so CALL and JMP targets are stored absolute */
TEST(arjz_v55Preprocess, arjz_v55_exe32)
{ arjz_v55_check("arjz_v55_exe32.bin", 19809, 42496, 0xfdd61fb0, arjz_decompress_buffer_exe32); }

/* A DOS executable packed with -mva: its relocation table is stored as differences */
TEST(arjz_v55Preprocess, arjz_v55_exediff)
{ arjz_v55_check("arjz_v55_exediff.bin", 335, 31520, 0x066d5699, arjz_decompress_buffer); }
