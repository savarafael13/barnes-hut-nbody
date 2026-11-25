#pragma once
#include <vector>
#include "sim/particle_system.hpp"
#include <cstddef>

struct Node {


    float cx = 0.0f,cy =0.0f,cz = 0.0f; // geometric cell center
    float half_size=0.0f;
    float total_mass=0.0f;
    float com_x=0.0f, com_y=0.0f, com_z=0.0f;
    int children[8] = {-1 ,-1,-1,-1,-1,-1,-1,-1};
    int body_idx = -1;

    Node(float cx , float cy , float cz , float half_size ) : cx(cx) , cy(cy), cz(cz ), half_size(half_size) {};

};

class Octree {
private:
    std::vector<Node> nodes;

public:
    //build , insert , walk , clear
    void build(const ParticleSystem& ps);

    void insert(std::size_t p , int node_idx , int depth );

    void computeForce(ParticleSystem& ps , float theta);

    void clear();

};