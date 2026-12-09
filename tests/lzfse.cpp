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

#include "../library.h"
#include "crc32.h"
#include "gtest/gtest.h"

#define EXPECTED_CRC32 0xc64059c0

static const uint8_t *buffer;

class lzfseFixture : public ::testing::Test
{
public:
    lzfseFixture()
    {
        // initialization;
        // can also be done in SetUp()
    }

protected:
    void SetUp()
    {
        char path[PATH_MAX];
        char filename[PATH_MAX];

        getcwd(path, PATH_MAX);
        snprintf(filename, PATH_MAX, "%s/data/lzfse.bin", path);

        FILE *file = fopen(filename, "rb");
        buffer     = (const uint8_t *)malloc(1059299);
        fread((void *)buffer, 1, 1059299, file);
        fclose(file);
    }

    void TearDown() { free((void *)buffer); }

    ~lzfseFixture()
    {
        // resources cleanup, no exceptions allowed
    }

    // shared user data
};

TEST_F(lzfseFixture, lzfse)
{
    auto *outBuf = (uint8_t *)malloc(1048576);

    size_t decoded = 1048576;

    EXPECT_EQ(AARU_lzfse_decode_buffer(buffer, 1059299, outBuf, &decoded, nullptr), 0);

    EXPECT_EQ(decoded, 1048576);

    auto crc = crc32_data(outBuf, 1048576);

    free(outBuf);

    EXPECT_EQ(crc, EXPECTED_CRC32);
}

TEST_F(lzfseFixture, lzfseCompress)
{
    size_t         original_len = 8388608;
    size_t         cmp_len      = original_len;
    size_t         decmp_len    = original_len;
    char           path[PATH_MAX];
    char           filename[PATH_MAX * 2];
    FILE          *file;
    uint32_t       original_crc, decmp_crc;
    const uint8_t *original;
    uint8_t       *cmp_buffer;
    uint8_t       *decmp_buffer;
    size_t         newSize;

    // Allocate buffers
    original     = (const uint8_t *)malloc(original_len);
    cmp_buffer   = (uint8_t *)malloc(cmp_len);
    decmp_buffer = (uint8_t *)malloc(decmp_len);

    // Read the file
    getcwd(path, PATH_MAX);
    snprintf(filename, PATH_MAX, "%s/data/data.bin", path);

    file = fopen(filename, "rb");
    fread((void *)original, 1, original_len, file);
    fclose(file);

    // Calculate the CRC
    original_crc = crc32_data(original, original_len);

    // Compress
    newSize = cmp_len;
    EXPECT_EQ(AARU_lzfse_encode_buffer(original, original_len, cmp_buffer, &newSize, nullptr), 0);
    cmp_len = newSize;

    // Decompress
    newSize = decmp_len;
    EXPECT_EQ(AARU_lzfse_decode_buffer(cmp_buffer, cmp_len, decmp_buffer, &newSize, nullptr), 0);
    decmp_len = newSize;

    EXPECT_EQ(decmp_len, original_len);

    decmp_crc = crc32_data(decmp_buffer, decmp_len);

    // Free buffers
    free((void *)original);
    free(cmp_buffer);
    free(decmp_buffer);

    EXPECT_EQ(decmp_crc, original_crc);
}

// LZVN round trip: everything that goes into the encoder must come back out of the decoder
static void lzvn_round_trip(const uint8_t *original, size_t original_len)
{
    size_t  cmp_len      = original_len * 2 + 4096;
    auto   *cmp_buffer   = (uint8_t *)malloc(cmp_len);
    auto   *decmp_buffer = (uint8_t *)malloc(original_len + 4096);
    auto   *scratch      = malloc(1048576);
    size_t  decmp_len    = original_len + 4096;

    ASSERT_EQ(AARU_lzvn_encode_buffer(original, original_len, cmp_buffer, &cmp_len, scratch), 0);
    ASSERT_EQ(AARU_lzvn_decode_buffer(cmp_buffer, cmp_len, decmp_buffer, &decmp_len), 0);

    EXPECT_EQ(decmp_len, original_len);
    if(decmp_len == original_len) { EXPECT_EQ(memcmp(original, decmp_buffer, original_len), 0); }

    free(cmp_buffer);
    free(decmp_buffer);
    free(scratch);
}

TEST(lzvn, roundTripText)
{
    const size_t len      = 65536;
    auto        *original = (uint8_t *)malloc(len);
    const char  *phrase   = "The quick brown fox jumps over the lazy dog. ";
    const size_t plen     = strlen(phrase);

    for(size_t i = 0; i < len; i++) original[i] = (uint8_t)(phrase[i % plen] + (i / 4096));

    lzvn_round_trip(original, len);
    free(original);
}

TEST(lzvn, roundTripSector)
{
    uint8_t  original[512];
    uint32_t seed = 0x12345678;

    // Half pseudo-random, half repeated, like a sector with a small directory in it
    for(size_t i = 0; i < 256; i++)
    {
        seed        = seed * 1664525 + 1013904223;
        original[i] = (uint8_t)(seed >> 24);
    }

    for(size_t i = 256; i < 512; i++) original[i] = (uint8_t)(i & 7);

    lzvn_round_trip(original, sizeof(original));
}
