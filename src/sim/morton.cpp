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
    const std::size_t n = ps.pos_x.size();
    if (n<=1 ) return;

    //find the axis aligned bounding box of all particels
    float min_x = ps.pos_x[0] , max_x = ps.pos_x[0];
    float min_y = ps.pos_y[0] , max_y = ps.pos_y[0];
    float min_z = ps.pos_z[0] , max_z = ps.pos_z[0];

    for (std::size_t i=0 ; i<n ; ++i) {
        min_x = std::min(min_x , ps.pos_x[i]);
        min_y = std::min(min_y , ps.pos_y[i]);
        min_z = std::min(min_z , ps.pos_z[i]);

        max_x = std::max(max_x , ps.pos_x[i]);
        max_y = std::max(max_y , ps.pos_y[i]);
        max_z = std::max(max_z , ps.pos_z[i]);
    }
    //turn it into the exact same bounding cube used by octree::build
    //so morton prefixes lineup 1 to 1 with octree octant splits
    const float cx = 0.5f * (min_x + max_x);
    const float cy = 0.5f  *(min_y + max_y);
    const float cz = 0.5f * (min_z + max_z);

    float half_size = std::max({
        0.5f * (max_x - min_x),
        0.5f * (max_y - min_y),
        0.5f * (max_z - min_z)
    });
    half_size *= 1.01f; // tiny margin so max particles stay strictly < 1.0
    half_size = std::max(half_size , 1e-4f);//avoid vision by zero if all particles coincide

    const float box_min_x = cx - half_size;
    const float box_min_y = cy - half_size;
    const float box_min_z = cz - half_size;
    const float inv_span = 1.0f / (2.0f * half_size);

    //static scratch buffers so we reuse memory across frames ( no maloc every step)
    static std::vector<MortonEntry> entries;
    static std::vector<float> tmp;
    entries.resize(n);
    tmp.resize(n);

    //pair each particles 30 bit morton key with its original array index
    for (std::size_t i=0; i<n ; ++i) {
        entries[i] = {
            morton3D(ps.pos_x[i],ps.pos_y[i],ps.pos_z[i],box_min_x,box_min_y,box_min_z,inv_span),
            static_cast<std::uint32_t>(i)
        };
    }

    /// sort only he lightweight 8 byte {code idx } entries instead of all 10 soa arrays
    std::sort(entries.begin(),entries.end(),
        [](const MortonEntry& a , const MortonEntry& b) {
            return a.code < b.code;
        });

    // apply the sorted index permutation to each soa vector with one shared buffer
    // v.swap(tmp) is 0(1) swaps internal vector pointers
    auto apply_perm = [&](std::vector<float>& v) {
        for (std::size_t i =0;i<n; ++i) {
            tmp[i] = v[entries[i].idx];
        }
        v.swap(tmp);
    };

    apply_perm(ps.pos_x);
    apply_perm(ps.pos_y);
    apply_perm(ps.pos_z);
    apply_perm(ps.vx);
    apply_perm(ps.vy);
    apply_perm(ps.vz);
    apply_perm(ps.m);

    // ax ay az are overwritten by octree compute force
}
