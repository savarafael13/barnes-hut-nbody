#pragma once
#include "particle_system.hpp"
#include "octree.hpp"
void step(ParticleSystem& ps , float dt);
void step(ParticleSystem& ps , Octree& tree , float dt , float theta = 0.5f , float G =1.0f,float eps = 0.01f , bool parallel = true , bool use_morton = true);
void resetSimulation(ParticleSystem& ps, Octree& tree, int preset,
                        float theta = 0.5f, float G = 1.0f, float eps = 0.01f);
