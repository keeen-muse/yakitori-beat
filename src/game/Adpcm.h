#pragma once
// IMA ADPCM, 4 bits a sample, low nibble first. tools/make_song.mjs has the encoder.
#include <cstddef>
#include <cstdint>

namespace sd {

constexpr int16_t kImaStep[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
    130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
    1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
constexpr int8_t kImaIndex[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

/// Decodes `n` samples and returns their FNV-1a hash, to compare with the encoder's.
inline uint32_t adpcmDecode(const uint8_t* in, int16_t* out, size_t n) {
    int32_t  pred = 0, idx = 0;
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < n; ++i) {
        const int     c    = (in[i >> 1] >> (i & 1 ? 4 : 0)) & 15;
        const int32_t step = kImaStep[idx];
        int32_t       d    = step >> 3;
        if (c & 4) d += step;
        if (c & 2) d += step >> 1;
        if (c & 1) d += step >> 2;
        pred += c & 8 ? -d : d;
        pred = pred > 32767 ? 32767 : pred < -32768 ? -32768 : pred;
        idx += kImaIndex[c & 7];
        idx    = idx < 0 ? 0 : idx > 88 ? 88 : idx;
        out[i] = static_cast<int16_t>(pred);
        hash   = (hash ^ static_cast<uint16_t>(pred)) * 16777619u;
    }
    return hash;
}

}  // namespace sd
