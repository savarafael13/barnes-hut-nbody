#pragma once
#include <vector>
#include "sim/particle_system.hpp"
#include <cstddef>
#include <algorithm>
struct alignas(64) Node {


    // removed so node goes from 68 to 56float cx = 0.0f,cy =0.0f,cz = 0.0f; // geometric cell center
    float half_size=0.0f;
    float total_mass=0.0f;
    float com_x=0.0f, com_y=0.0f, com_z=0.0f;
    int children[8] = {-1 ,-1,-1,-1,-1,-1,-1,-1};
    int body_idx = -1;

    Node() = default;
    Node(float half_size ) : half_size(half_size) {};

};

class Octree {
private:
    std::vector<Node> nodes;
    int max_depth = 24;
    int getOrCreateChild(int node_idx , int oct);


    void insert(int p, int node_idx, int depth,float cx,  float cy , float cz,  const ParticleSystem& ps);
    void walk(int target_idx, int node_idx, ParticleSystem& ps,
              float theta, float G, float eps) const;
    void walkIterative(int target_idx , int node_idx , ParticleSystem& ps , float theta , float G , float eps) const;

public:
    void clear();
    void build(const ParticleSystem& ps, int max_depth = 24);
    void computeForce(ParticleSystem& ps, float theta, float G, float eps) const;
};