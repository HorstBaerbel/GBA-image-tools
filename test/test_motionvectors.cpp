#include "testmacros.h"

#include "exception.h"
#include "processing/bitstream.h"
#include "processing/motionvectors.h"

#include <cstdint>
#include <random>
#include <set>
#include <vector>

using namespace MotionVectors;
using namespace Bitstream;

TEST_SUITE("MotionVectors")

// =============================================================================
// DeltaVectors table tests
// =============================================================================

TEST_CASE("DeltaVectors has correct number of entries")
{
    CATCH_REQUIRE(sizeof(DeltaVectors) / sizeof(DeltaVector) == DeltaNrOfVectors);
    CATCH_REQUIRE(DeltaNrOfVectors == 1 + (1 << 3) + (1 << 5) + (1 << 8));
}

TEST_CASE("DeltaVectors spot check known entries")
{
    // Zero vector
    CATCH_REQUIRE(DeltaVectors[0].dx == 0);
    CATCH_REQUIRE(DeltaVectors[0].dy == 0);
    // 3-bit range: indices 1-8
    CATCH_REQUIRE(DeltaVectors[1].dx == -1);
    CATCH_REQUIRE(DeltaVectors[1].dy == 0);
    CATCH_REQUIRE(DeltaVectors[8].dx == 1);
    CATCH_REQUIRE(DeltaVectors[8].dy == 1);
    // 5-bit range: indices 9-40
    CATCH_REQUIRE(DeltaVectors[9].dx == -2);
    CATCH_REQUIRE(DeltaVectors[9].dy == 0);
    CATCH_REQUIRE(DeltaVectors[40].dx == -2);
    CATCH_REQUIRE(DeltaVectors[40].dy == 3);
    // 8-bit range: indices 41-296
    CATCH_REQUIRE(DeltaVectors[41].dx == 2);
    CATCH_REQUIRE(DeltaVectors[41].dy == -3);
    CATCH_REQUIRE(DeltaVectors[DeltaNrOfVectors - 1].dx == -4);
    CATCH_REQUIRE(DeltaVectors[DeltaNrOfVectors - 1].dy == 9);
}

TEST_CASE("DeltaVectors components within bounds")
{
    for (uint32_t i = 0; i < DeltaNrOfVectors; ++i)
    {
        CATCH_REQUIRE(DeltaVectors[i].dx >= DeltaMinComponent);
        CATCH_REQUIRE(DeltaVectors[i].dx <= DeltaMaxComponent);
        CATCH_REQUIRE(DeltaVectors[i].dy >= DeltaMinComponent);
        CATCH_REQUIRE(DeltaVectors[i].dy <= DeltaMaxComponent);
    }
}

TEST_CASE("DeltaVectors are all distinct")
{
    std::set<std::pair<int8_t, int8_t>> uniqueVectors;
    for (uint32_t i = 0; i < DeltaNrOfVectors; ++i)
    {
        uniqueVectors.emplace(DeltaVectors[i].dx, DeltaVectors[i].dy);
    }
    CATCH_REQUIRE(uniqueVectors.size() == DeltaNrOfVectors);
}

// =============================================================================
// writeMotionDelta tests
// =============================================================================

TEST_CASE("writeMotionDelta throws for out-of-range index")
{
    Writer writer;
    CATCH_CHECK_THROWS_AS(writeMotionDelta(writer, DeltaNrOfVectors), std::runtime_error);
    CATCH_CHECK_THROWS_AS(writeMotionDelta(writer, DeltaNrOfVectors + 1), std::runtime_error);
    CATCH_CHECK_THROWS_AS(writeMotionDelta(writer, 100000), std::runtime_error);
}

TEST_CASE("writeMotionDelta bit lengths per prefix range")
{
    // Prefix zero: 2 bits
    {
        Writer writer;
        writeMotionDelta(writer, 0);
        CATCH_REQUIRE(writer.bitsPushed() == 2);
    }
    // 3-bit range: 2 + 3 = 5 bits
    {
        Writer writer;
        writeMotionDelta(writer, 1);
        CATCH_REQUIRE(writer.bitsPushed() == 5);
        Writer writer2;
        writeMotionDelta(writer2, 8);
        CATCH_REQUIRE(writer2.bitsPushed() == 5);
    }
    // 5-bit range: 2 + 5 = 7 bits
    {
        Writer writer;
        writeMotionDelta(writer, 9);
        CATCH_REQUIRE(writer.bitsPushed() == 7);
        Writer writer2;
        writeMotionDelta(writer2, 40);
        CATCH_REQUIRE(writer2.bitsPushed() == 7);
    }
    // 8-bit range: 2 + 8 = 10 bits
    {
        Writer writer;
        writeMotionDelta(writer, 41);
        CATCH_REQUIRE(writer.bitsPushed() == 10);
        Writer writer2;
        writeMotionDelta(writer2, DeltaNrOfVectors - 1);
        CATCH_REQUIRE(writer2.bitsPushed() == 10);
    }
    // Maximum code length is never exceeded
    {
        for (uint32_t i = 0; i < DeltaNrOfVectors; ++i)
        {
            Writer writer;
            writeMotionDelta(writer, i);
            CATCH_REQUIRE(writer.bitsPushed() <= DeltaMaxCodeLength);
        }
    }
}

TEST_CASE("writeMotionDelta writes correct prefix bits")
{
    struct PrefixCheck
    {
        uint32_t index;
        uint32_t expectedPrefix;
    };
    const std::vector<PrefixCheck> checks = {
        {0, DeltaPrefixZero},
        {1, DeltaPrefix3bit},
        {8, DeltaPrefix3bit},
        {9, DeltaPrefix5bit},
        {40, DeltaPrefix5bit},
        {41, DeltaPrefix8bit},
        {DeltaNrOfVectors - 1, DeltaPrefix8bit},
    };
    for (const auto &[index, expectedPrefix] : checks)
    {
        Writer writer;
        writeMotionDelta(writer, index);
        writer.flush();
        Reader reader(writer.data(), writer.bitsPushed());
        CATCH_REQUIRE(reader.peek(2, false) == expectedPrefix);
    }
}

// =============================================================================
// readMotionDelta tests
// =============================================================================

TEST_CASE("readMotionDelta decodes handcrafted stream")
{
    // Build a stream with one entry per prefix and verify the decoded vectors
    Writer writer;
    // Prefix zero -> vector 0
    writer.push(DeltaPrefixZero, 2);
    // Prefix 3bit, payload 0 -> vector 1
    writer.push(DeltaPrefix3bit, 2);
    writer.push(0, 3);
    // Prefix 5bit, payload 0 -> vector 9
    writer.push(DeltaPrefix5bit, 2);
    writer.push(0, 5);
    // Prefix 8bit, payload 0 -> vector 41
    writer.push(DeltaPrefix8bit, 2);
    writer.push(0, 8);
    writer.flush();

    Reader reader(writer.data(), writer.bitsPushed());
    CATCH_REQUIRE(reader.pop(2) == DeltaPrefixZero);
    CATCH_REQUIRE(reader.pop(2) == DeltaPrefix3bit);
    CATCH_REQUIRE(reader.pop(3) == 0);
    CATCH_REQUIRE(reader.pop(2) == DeltaPrefix5bit);
    CATCH_REQUIRE(reader.pop(5) == 0);
    CATCH_REQUIRE(reader.pop(2) == DeltaPrefix8bit);
    CATCH_REQUIRE(reader.pop(8) == 0);

    Reader reader2(writer.data(), writer.bitsPushed());
    const auto v0 = readMotionDelta(reader2);
    CATCH_REQUIRE(v0.dx == DeltaVectors[0].dx);
    CATCH_REQUIRE(v0.dy == DeltaVectors[0].dy);
    const auto v1 = readMotionDelta(reader2);
    CATCH_REQUIRE(v1.dx == DeltaVectors[1].dx);
    CATCH_REQUIRE(v1.dy == DeltaVectors[1].dy);
    const auto v9 = readMotionDelta(reader2);
    CATCH_REQUIRE(v9.dx == DeltaVectors[9].dx);
    CATCH_REQUIRE(v9.dy == DeltaVectors[9].dy);
    const auto v41 = readMotionDelta(reader2);
    CATCH_REQUIRE(v41.dx == DeltaVectors[41].dx);
    CATCH_REQUIRE(v41.dy == DeltaVectors[41].dy);
}

// =============================================================================
// Round-trip tests (writeMotionDelta -> readMotionDelta)
// =============================================================================

TEST_CASE("RoundTrip all delta vectors")
{
    for (uint32_t i = 0; i < DeltaNrOfVectors; ++i)
    {
        Writer writer;
        writeMotionDelta(writer, i);
        writer.flush();
        Reader reader(writer.data(), writer.bitsPushed());
        const auto decoded = readMotionDelta(reader);
        CATCH_REQUIRE(decoded.dx == DeltaVectors[i].dx);
        CATCH_REQUIRE(decoded.dy == DeltaVectors[i].dy);
    }
}

TEST_CASE("RoundTrip sequence of multiple deltas")
{
    const std::vector<uint32_t> indices = {0, 5, 1, 9, 40, 41, 100, 296, 2, 8, 39, 42, 0, 255};
    Writer writer;
    for (const auto index : indices)
    {
        writeMotionDelta(writer, index);
    }
    writer.flush();
    Reader reader(writer.data(), writer.bitsPushed());
    for (const auto index : indices)
    {
        const auto decoded = readMotionDelta(reader);
        CATCH_REQUIRE(decoded.dx == DeltaVectors[index].dx);
        CATCH_REQUIRE(decoded.dy == DeltaVectors[index].dy);
    }
}

TEST_CASE("RoundTrip random delta indices")
{
    std::mt19937 rng(42);
    std::uniform_int_distribution<uint32_t> dist(0, DeltaNrOfVectors - 1);

    Writer writer;
    const int numDeltas = 500;
    std::vector<uint32_t> written;
    written.reserve(numDeltas);
    for (int i = 0; i < numDeltas; ++i)
    {
        const auto index = dist(rng);
        writeMotionDelta(writer, index);
        written.push_back(index);
    }
    writer.flush();

    Reader reader(writer.data(), writer.bitsPushed());
    for (const auto index : written)
    {
        const auto decoded = readMotionDelta(reader);
        CATCH_REQUIRE(decoded.dx == DeltaVectors[index].dx);
        CATCH_REQUIRE(decoded.dy == DeltaVectors[index].dy);
    }
    CATCH_REQUIRE(reader.bitsAvailable() == 0);
}