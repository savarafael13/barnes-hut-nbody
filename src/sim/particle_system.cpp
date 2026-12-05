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

//builds one tiled disk galaxy at center cx cy cz moving with bulk velocity bvx bvy bvz
// offset..offset+count is the slice of partiSystem arrays belonging to gthis galaxy
static void spawnGalaxy(ParticleSystem& ps , std::size_t offset , std::size_t count , float total_mass , float radius , float cx , float cy , float cz , float bvx , float bvy , float bvz , float tilt_x , float tilt_y , float G , std::mt19937& rng) {
    if (count == 0 ) return;
    //put 45% of galaxy mass into one central core particle
    //without heavy central mass uniform disk stars near the center have enclosed mass
    //and scatter instead of holdnig clear structure
    float core_mass = (count ==1) ? total_mass : total_mass * 0.45f;

    ps.pos_x[offset] = cx;
    ps.pos_y[offset] = cy;
    ps.pos_z[offset] = cz;
    ps.vx[offset] = bvx;
    ps.vy[offset] = bvy;
    ps.vz[offset]=bvz;
    ps.ax[offset] = 0.0f;
    ps.ay[offset] = 0.0f;
    ps.az[offset] = 0.0f;
    ps.m[offset] = core_mass;

    if (count ==1) return ;

    std::size_t disk_count = count -1;
    float star_mass = (total_mass - core_mass) / static_cast<float>(disk_count);

    //keep disk stars outside min so stars near core dont get huge initial velocities
    float r_min = 0.08f*radius;

    std::uniform_real_distribution<float> angle_dist(0.0f, 2.0f *3.14159265f);
    std::uniform_real_distribution<float > u_dist(0.0f,1.0f);
    std::uniform_real_distribution<float> z_dist(-0.03f *radius , 0.03f * radius);

    //precompute trig for 3d disk tilt (rotate around x then y
    const float ctx = std::cos(tilt_x) , stx = std::sin(tilt_x);
    const float cty = std::cos(tilt_y) , sty = std::sin(tilt_y);

    //same rotation applied to local position and velocity keeps disk aligned
    auto applyTilt = [&](float x , float y , float z , float& ox , float& oy , float& oz) {
        //rotate around x
        float y1 = y*ctx - z * stx;
        float z1 = y * stx + z * ctx;
        //rotate around y
        ox = x * cty + z1 * sty;
        oy = y1;
        oz = -x * sty + z1 * cty;
    };

    for (std::size_t k =0; k< disk_count;++k) {
        std::size_t i = offset+1+k;
        float theta = angle_dist(rng);
        float u = u_dist(rng);

        //sampling r linearly in u produces aprox 1/r surface density and makes enclosed disk mass proportional to u
        float r = r_min + (radius - r_min) * u;

        float lx = r* std::cos(theta);
        float ly = r*std::sin(theta);
        float lz = z_dist(rng);

        //enclosed mass inside r = central core + fraction u of disk mass
        float M_enc = core_mass + (total_mass - core_mass) * u;
        float v = std::sqrt(G* M_enc /r);

        //counter clock wise ciruclar velocity in galaxy local xyp plane
        float lvx = -v * std::sin(theta);
        float lvy = v*std::cos(theta);
        float lvz = 0.0f;

        float px , py  , pz;
        float vrx , vry , vrz ;
        applyTilt(lx,ly,lz , px,py,pz);
        applyTilt(lvx,lvy,lvz,vrx,vry,vrz);

        ps.pos_x[i] = cx+px;
        ps.pos_y[i] = cy+py;
        ps.pos_z[i] = cz+pz;

        ps.vx[i] = bvx + vrx;
        ps.vy[i] = bvy + vry;
        ps.vz[i] = bvz + vrz;

        ps.ax[i] = 0.0f;
        ps.ay[i] =0.0f;
        ps.az[i] = 0.0f;
        ps.m[i] = star_mass;

    }
}

void ParticleSystem::collidingGalaxies(std::size_t n, float total_mass, float radius) {
    if ( n==0) return;

    //ensure SoA buffers match n in case caller didint presize to n
    if (pos_x.size() != n) {
        pos_x.resize(n); pos_y.resize(n) , pos_z.resize(n);
        vx.resize(n);    vy.resize(n);    vz.resize(n);
        ax.resize(n);    ay.resize(n);    az.resize(n);
        m.resize(n);
    }

    const float G = 1.0f;
    std::mt19937 rng(1234);

    //slight mass asymetri 58 vs 42 . matching particle counts to mass ratios keeps indv star masses eqaul across both galaxies
    const float ratio = 0.58f;
    const std::size_t n1 = static_cast<std::size_t>(n*ratio);
    const std::size_t n2 = n-n1;
    const float m1= total_mass*ratio;
    const float m2 = total_mass - m1;

    //separation vector form galaxy to g2 gazing offset in y so they dont hit deadon
    const float sep_x = 3.2f;
    const float sep_y=1.1f;
    const float sep_z = 0.2f;

    //relative veolocity of galay 2 wrt gal 1 . slower than escape speed so stay bound and merge after 2passes
    //sep_x rel v> 0 coutner clockwise orbit
    const float rel_vx = -0.68f;
    const float rel_vy = -0.05f;
    const float rel_vz = 0.0f;

    //place both galaxies at center of mass frame ( m1*p1 + m2*p2 =0, m1*v1 +m2*v2 =0
    //colision stays centred at 0 0 0 in viewcamera
    const float f1 = m2/ total_mass;
    const float f2 = m1 / total_mass;

    spawnGalaxy(*this, 0, n1, m1, radius,
                    -f1 * sep_x, -f1 * sep_y, -f1 * sep_z,
                    -f1 * rel_vx, -f1 * rel_vy, -f1 * rel_vz,
                    0.45f, 0.20f, // ~26 deg X tilt, ~11 deg Y tilt
                    G, rng);

    spawnGalaxy(*this, n1, n2, m2, radius * 0.85f,
                f2 * sep_x, f2 * sep_y, f2 * sep_z,
                f2 * rel_vx, f2 * rel_vy, f2 * rel_vz,
                -0.60f, -0.25f, // tilted the opposite way for a 3D encounter
                G, rng);
}


