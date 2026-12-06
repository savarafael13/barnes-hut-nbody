#include "sim/bench.hpp"
#include "sim/particle_system.hpp"
#include "sim/octree.hpp"
#include "sim/integrator.hpp"

#include <chrono>
#include <cstdio>
#include <omp.h>

enum class BenchMode {
    Naive,
    BH_Single,
    BH_OmpNoMorton,
    BH_OmpMorton
};

//times one simulation mode at particle count n
//uses a fresh colliding galaxies state per mode so morton rendering from one run does not bias next
static double timeMode(std::size_t n , BenchMode mode , int warmup , int iters , float dt , float theta) {
    ParticleSystem ps(n);
    ps.collidingGalaxies(n);

    Octree tree;
    if ( mode != BenchMode::Naive) {
        tree.build(ps);
        tree.computeForce(ps,theta,1.0f,0.01f, mode != BenchMode::BH_Single);
    }
    auto runOne = [&]() {
        switch (mode) {
            case BenchMode::Naive:
                step(ps,dt);
                break;
            case BenchMode::BH_Single:
                step(ps,tree,dt,theta,1.0f,0.01f , false , true);
                break;
            case BenchMode::BH_OmpNoMorton:
                step(ps , tree , dt , theta , 1.0f , 0.01f,true , false);
                break;
            case BenchMode::BH_OmpMorton:
                step(ps , tree , dt , theta , 1.0f , 0.01f, true ,true);
        }
    };

    //warm up openmp thread pool and static buffers before timing
    for (int i=0;i<warmup;++i) runOne();

    auto t0 = std::chrono::steady_clock::now();
    for ( int i=0; i <iters ; ++i) runOne();
    auto t1 = std::chrono::steady_clock::now();

    double total_ms = std::chrono::duration<double , std::milli>(t1-t0).count();
    return total_ms / static_cast<double>(iters);
}


int runBenchmark() {
    #ifndef NDEBUG
    std::printf("warning running debug build , switch to release -03\n\n");
    #endif

    const float dt = 0.005f;
    const float theta = 0.75f;
    const std::size_t counts[] = {1000,2500,5000,10000,25000,50000,100000};

    std::printf("Barnes-Hut N-Body Benchmark (theta = %.2f, OpenMP threads = %d)\n\n",
                    theta, omp_get_max_threads());

    std::printf("| N | Naive (ms/step) | BH 1-Thread (ms/step) | BH OpenMP No-Morton (ms/step) | BH OpenMP +   Morton (ms/step) | Speedup vs Naive |\n");
    std::printf("|---:|---:|---:|---:|---:|---:|\n");

    for (std::size_t n : counts) {
        int bh_iters = (n<=25000) ? 16: 8 ;

        double bh_1t = timeMode(n,BenchMode::BH_Single , 2 , bh_iters , dt , theta);
        double bh_nom = timeMode(n,BenchMode::BH_OmpNoMorton , 2 ,bh_iters,dt,theta);
        double bh_full =timeMode(n,BenchMode::BH_OmpMorton,2,bh_iters,dt,theta);

        //cap naive at 25k so benchmark is finished in secs
        if (n<=25000) {
            int naive_iters = (n<=10000) ? 5:3;
            double naive_ms = timeMode(n,BenchMode::Naive , 1 , naive_iters , dt , theta);
            double speedup = naive_ms / bh_full;
            std::printf("| %zu | %.2f | %.2f | %.2f | %.2f | %.1fx |\n",
                            n, naive_ms, bh_1t, bh_nom, bh_full, speedup);
        } else {
            std::printf("| %zu | - | %.2f | %.2f | %.2f | - |\n",
                            n, bh_1t, bh_nom, bh_full);

        }
        std::fflush(stdout);//print each row immediatly as finish

    }
    return 0;
}
