#pragma once

#include "particle_system.hpp"
#include <vector>
#include <cstdint>

struct MortonEntry {
    std::uint32_t code;
    std::uint32_t idx;
};


//expands a 10 bit integer (0..1023) so its bits sit at positions 0 , 3 , 6 , ... , 27
std::uint32_t expandBits10(std::uint32_t v);

//interleaves 10bit quantized coodinates in (z , y, x) order to match octree::getOctant
std::uint32_t morton3D(float x , float y , float z ,float min_x , float min_y , float min_z , float inv_span);

//reoders particleSystem SOA arrays in place along the 3D Z-Order CUrve
//pass reusable buffers to avoid per step allocation

void sortParticlesByMorton(ParticleSystem& ps);