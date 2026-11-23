#include "sim/particle_system.hpp"

//constructor
ParticleSystem::ParticleSystem(std::size_t n) : pos_x(n),pos_y(n),pos_z(n),vx(n),vy(n),vz(n),ax(n),ay(n),az(n),m(n) {}

// initial state function
/* positions( disk ) : pick random angle theta in [ 0 ,2pi]
 * pick random radius r in [0 , radius ] use sqrt(rand01()) if u want uniform area density not uniform radius
 * pos_x = r * cos(theta) , pos_y = r * sin(theta) , pos_z = small random value ( think disk)
 *
 * mass = equal mass per particle m_i = total_mass / n
 *
 * velocity ( circular orbit):
 * for a particle at radius r te mass inside its orbit is M_enc = total_mass  * (r / radius)^2 if mass is spread uniformly in the disk
 * orbital speed v = sqrt(G * M_enc / r)
 * direction is tangential vel_x = -v * sin(theta) , vel_y = v* cos(theta)  vel_z = 0
 *
 * G is chosen constant e.g 1.0f
 */
void ParticleSystem::initialState(std::size_t n,float total_mass , float radius) {

    float G=1.0f;
    // Mersenne Twister engine seeded for reproducibility
    // rng is a faucet of random bits
    std::mt19937 rng(1234); // seed once
    //maps the engine output to a uniform float in [2 , 2pi]
    // didst is a mold tat shapes them into the range
    std::uniform_real_distribution<float> dist(0.0f,2.0f * 3.14159265f);



    /*
    * u = dist01(rng) where dist01 is uniform in [0,1]
    * r = radius * sqrt(u)
    */
    std::uniform_real_distribution<float> dist01(0.0f,1.0f);


    std::uniform_real_distribution<float> z_dist(-0.1f,0.1f);

    for (std::size_t i=0;i<n;i++) {


        //draw one random angle
        float theta = dist(rng) ;
        //r distance from 0 to radius
        float r = radius * std::sqrt(dist01(rng));
        // if r is 0 or close to 0 ensure it doenst break 1e-4 = 1* 10^-4 = 0.0001
        if (r < 1e-4f) r= 1e-4f;

        //positions
        pos_x[i] = r * std::cos(theta) ;
        pos_y[i] = r * std::sin(theta);
        pos_z[i] = z_dist(rng);

        // mass - equal per particle
        m[i] = total_mass / n;

        //velocity circular orbit

        float M_enc = total_mass * (r / radius) * (r / radius);
        float v = std::sqrt(G * M_enc / r) ;
        vx[i] = -v * std::sin(theta);
        vy[i] = v * std::cos(theta);
        vz[i] = 0.0f;

        //acc is 0 at first

    }
}
