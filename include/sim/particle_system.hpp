#pragma once
#include <vector>
#include <random>
#include <cmath>
#include <cstddef>

//Struct of Arrays - DOD(Data Oriented Design) w
struct ParticleSystem {
    // position
    std::vector<float> pos_x,pos_y,pos_z;
    // velocity components
    std::vector<float> vx,vy,vz;
    //acceleration components ( what u accumultae from gravity each step )
    std::vector<float> ax,ay,az;
    //mass
    std::vector<float> m;

    // constructor
    ParticleSystem(std::size_t n);

    //initial condition function
    void initialState(std::size_t n , float total_mass , float radius);

    //
    void collidingGalaxies(std::size_t n , float total_mass = 2.0f, float radius = 1.5f);


};

