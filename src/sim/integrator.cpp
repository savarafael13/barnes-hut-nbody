#include "sim/integrator.hpp"
#include "sim/morton.hpp"

static void kick(ParticleSystem& ps , float dt ) {
    // leap frog kick drift for now
    std::size_t n =ps.pos_x.size();
    for ( std::size_t i=0;i<n;i++) {
        //kick
        ps.vx[i] += ps.ax[i] * dt;
        ps.vy[i] += ps.ay[i] *dt;
        ps.vz[i] += ps.az[i] *dt;

    }
}
static void drift(ParticleSystem& ps , float dt) {
    std::size_t n = ps.pos_x.size();
    for (std::size_t i=0;i < n; i++) {
        //drift
        ps.pos_x[i] += ps.vx[i] *dt;
        ps.pos_y[i] += ps.vy[i] *dt;
        ps.pos_z[i] += ps.vz[i] *dt;
    }

}
// dt is timestep brute force step
void step(ParticleSystem& ps , float dt) {

    std::size_t n = ps.pos_x.size();
    const float eps = 0.01f;
    const float G = 1.0f;
    // zero accelerations
    for (std::size_t i=0;i<n;i++) {
        ps.ax[i]=0.0f;
        ps.ay[i]=0.0f;
        ps.az[i]=0.0f;
    }

    for (std::size_t i=0 ; i<n ;i++) {
        for (std::size_t j=i+1;j<n;j++) {
            //force accumulation
            // d =( dx , dy,dz) vector from i to j
            float dx = ps.pos_x[j] - ps.pos_x[i] ;
            float dy = ps.pos_y[j] - ps.pos_y[i];
            float dz = ps.pos_z[j] - ps.pos_z[i];

            // |d|^2 = dx^2 + dy^2 + dz^2
            // r2 = dx^2 + dy^2 + dz^2 + ε^2 ( added softening ε so it never is 0 )
            // r2 is softened squared distance between 2 particles
            float r2 = dx*dx +dy*dy + dz*dz + eps*eps;

            // inv r3 = 1/r^3
            float inv_r3 = 1.0f / (r2*std::sqrt(r2));

            //accumulate  particle i accelerates toward j
            //gravity is constant  , m[j] the source mass pulling on i , dx direction component from i to j , inv_r3 1/r^3 falloff
            ps.ax[i] += G * ps.m[j] *dx *inv_r3;
            ps.ay[i] += G * ps.m[j] *dy *inv_r3;
            ps.az[i] += G * ps.m[j] *dz *inv_r3;

            // particle j accelerates toward i with the same magnitude but opposite direction so ps.m[i] and -
            ps.ax[j] -= G * ps.m[i] * dx * inv_r3;
            ps.ay[j] -= G* ps.m[i] *dy * inv_r3;
            ps.az[j] -= G * ps.m[i] *dz * inv_r3;

        }
    }
    kick(ps,dt);
    drift(ps,dt);
}
//barnes hut leapfrog kick drfit kick
void step(ParticleSystem& ps , Octree& tree , float dt,float theta , float G ,float eps,bool parallel , bool use_morton) {

    kick(ps , 0.5f*dt );
    drift(ps,dt);
    if (use_morton) sortParticlesByMorton(ps);
    tree.build(ps);
    tree.computeForce(ps,theta,G,eps,parallel);
    kick(ps,0.5f*dt);
}

void resetSimulation(ParticleSystem& ps, Octree& tree, int preset,
                         float theta, float G, float eps)
{
    std::size_t n = ps.pos_x.size();
    if (preset == 1) {
        ps.collidingGalaxies(n);
    } else {
        ps.initialState(n, 1.0f, 3.0f);
    }
    tree.build(ps);
    tree.computeForce(ps, theta, G, eps);
}