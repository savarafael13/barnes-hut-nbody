#include "sim/morton.hpp"
#include <algorithm>
#include <cstddef>

std::uint32_t expandBits10(std::uint32_t v) {
    v &= 0x000003FFu;
    v = (v ^ (v << 16)) & 0xFF0000FFu;
    v= (v ^( v<< 8)) & 0x0300F00Fu;
    v = (v ^ (v << 4))  & 0x030C30C3u;
    v = (v ^ (v << 2))  & 0x09249249u;
    return v;
}

std::uint32_t morton3D(float x, float y, float z, float min_x, float min_y, float min_z, float inv_span) {

    //map normalized coordinate in [0,1] to an integer in grid index in [0 1234] 10 bits per axis
    // clamp protects against floating point edge cases on the upper boundary
    auto quantize = [](float norm) -> std::uint32_t {
        float scaled = std::clamp(norm * 1024.0f , 0.0f , 1023.0f);
        return static_cast<std::uint32_t>(scaled);
    };

    const std::uint32_t ix = quantize((x-min_x) * inv_span);
    const std::uint32_t iy = quantize((y-min_y) * inv_span);
    const std::uint32_t iz = quantize((z-min_z) * inv_span);


    //interleave bits z goes to 2 5 8 .. , y goes to 1 4 7 ... x goes to 0 3 6 ...
    //results : [z9 y9 x9 | z8 y8 x8 | .. | z0 y0 x0
    //each 3 bit group ( z k y k x k) is literally the octant index at octree depth (9-k)!
    return (expandBits10(iz) << 2) | (expandBits10(iy) << 1) | expandBits10(ix);
}


void sortParticlesByMorton(ParticleSystem &ps) {

}
