#pragma once

#include "processing/bitstream.h"

#include <cstdint>

/// @brief Reads and write delta motion vectors using a lookup table:
/// Contains the closest pixels in a radius of about +-9 pixels
/// '00'        : vector #0        [ 0,0]
/// '01' + 3 bit: Vectors #1-8     [-1,1]
/// '10' + 5 bit: Vectors #9-40   ~[-3,3]
/// '11' + 8 bit: Vectors #41-296 ~[-9,9]
namespace MotionVectors
{
    static constexpr int32_t DeltaMinComponent = -9; // Absolute min. component value for x and y
    static constexpr int32_t DeltaMaxComponent = 9;  // Absolute max. component value for x and y

    static constexpr uint32_t DeltaPrefixZero = 0b00;                                // Prefix for zero delta vector
    static constexpr uint32_t DeltaPrefix3bit = 0b01;                                // Prefix for 3-bit delta vectors
    static constexpr uint32_t DeltaPrefix5bit = 0b10;                                // Prefix for 5-bit delta vectors
    static constexpr uint32_t DeltaPrefix8bit = 0b11;                                // Prefix for 8-bit delta vectors
    static constexpr uint32_t DeltaMaxCodeLength = 10;                               // Maximum delta vector code length
    static constexpr uint32_t DeltaNrOfVectors = 1 + (1 << 3) + (1 << 5) + (1 << 8); // Number of delta vectors

    struct DeltaVector
    {
        int8_t dx = 0;
        int8_t dy = 0;
    };

    /// @brief Decode table that maps an index to a delta vector
    extern const DeltaVector DeltaVectors[DeltaNrOfVectors];

    /// Writes the a motion vector delta to the bit stream
    auto writeMotionDelta(Bitstream::Writer &bw, uint32_t index) -> void;

    /// Reads and decodes a motion vector delta from the bit stream
    auto readMotionDelta(Bitstream::Reader &br) -> DeltaVector;
}
