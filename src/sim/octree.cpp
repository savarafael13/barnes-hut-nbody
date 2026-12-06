#include "sim/octree.hpp"


static int getOctant(int p ,float cx , float cy , float cz , const ParticleSystem& ps) {
    int oct =0;
    if (ps.pos_x[p] >= cx) oct |= 1;
    if (ps.pos_y[p] >=cy) oct |=2;
    if (ps.pos_z[p] >= cz) oct |=4;
    return oct;
}

static void addParticleMass(Node& node , int p , const ParticleSystem& ps) {
    float old_mass = node.total_mass;
    float new_mass = old_mass + ps.m[p];
    if (new_mass > 0.0f) {
        node.com_x = (old_mass * node.com_x + ps.m[p] * ps.pos_x[p]) / new_mass;
        node.com_y = (old_mass * node.com_y + ps.m[p] * ps.pos_y[p]) / new_mass;
        node.com_z = (old_mass * node.com_z + ps.m[p] * ps.pos_z[p]) / new_mass;
    }
    node.total_mass = new_mass;

}

int Octree::getOrCreateChild(int node_idx, int oct) {
    int child = nodes[node_idx].children[oct];
    if (child != -1) return child;

    float child_half = nodes[node_idx].half_size * 0.5f;

    child = static_cast<int>(nodes.size());
    nodes.emplace_back(child_half);
    nodes[node_idx].children[oct] = child ;
    return child;
}


void Octree::insert(int p, int node_idx, int depth,float cx , float cy , float cz, const ParticleSystem& ps) {


    if (nodes[node_idx].body_idx == -1) {
        //drop and return since empty
        nodes[node_idx].body_idx = p; // this leaf holds particle number p
        nodes[node_idx].total_mass = ps.m[p];
        nodes[node_idx].com_x = ps.pos_x[p];
        nodes[node_idx].com_y = ps.pos_y[p];
        nodes[node_idx].com_z = ps.pos_z[p];
    }

    else if ( nodes[node_idx].body_idx >= 0 ) {
        int old_p = nodes[node_idx].body_idx;
        if (depth == max_depth) {
            nodes[node_idx].body_idx = -3; //multi particle leaf
            addParticleMass(nodes[node_idx],p,ps);

        }
        else {

            nodes[node_idx].body_idx = -2; // internal node
            // keep oldp mass and com and fold p into this internal node
            addParticleMass(nodes[node_idx],p,ps);


            //route both old p and p into their child octants
            float child_half = nodes[node_idx].half_size * 0.5f;
            int old_oct = getOctant(old_p,cx,cy,cz ,ps);
            int new_oct = getOctant(p, cx,cy,cz,ps);
            int old_child = getOrCreateChild(node_idx,old_oct);
            int new_child = getOrCreateChild(node_idx,new_oct);

            //geometric coords
            float ocx = cx + ((old_oct & 1) ? child_half : -child_half);
            float ocy = cy + (((old_oct >> 1) & 1) ? child_half : -child_half);
            float ocz = cz + (((old_oct >> 2) & 1) ? child_half : -child_half);

            float ncx = cx + ((new_oct & 1) ? child_half : -child_half);
            float ncy = cy + (((new_oct >> 1) & 1) ? child_half : -child_half);
            float ncz = cz + (((new_oct >> 2) & 1) ? child_half : -child_half);

            insert(old_p , old_child,depth + 1,ocx,ocy,ocz , ps);
            insert(p,new_child,depth+1,ncx,ncy,ncz,ps);

        }
    }
    else if ( nodes[node_idx].body_idx == -2) {
        //internal node update mass com then descned
        addParticleMass(nodes[node_idx] , p ,ps);
        float child_half = nodes[node_idx].half_size * 0.5f;
        int oct = getOctant(p,cx,cy,cz,ps);
        int child = getOrCreateChild(node_idx,oct);

        float ncx = cx + ((oct & 1) ? child_half : -child_half);
        float ncy = cy + (((oct >> 1) & 1) ? child_half : -child_half);
        float ncz = cz + (((oct >> 2) & 1) ? child_half : -child_half);


        insert(p,child,depth + 1 ,ncx,ncy,ncz,ps);
    }
    else if (nodes[node_idx].body_idx == -3) {
        //existing multi particle leaf at max depth
        addParticleMass(nodes[node_idx],p,ps);
    }
}

void Octree::clear() {
    nodes.clear();
}


void Octree::build(const ParticleSystem &ps, int max_depth) {
    this->max_depth = max_depth;
    clear();
    if (ps.pos_x.size() == 0) return ;
    std::size_t n =ps.pos_x.size();
    nodes.reserve(8* n); // for emplaceback so no potential error

    float min_x = ps.pos_x[0], max_x = ps.pos_x[0];
    float min_y = ps.pos_y[0], max_y = ps.pos_y[0];
    float min_z = ps.pos_z[0], max_z = ps.pos_z[0];

    for ( std::size_t i=1;i < n; ++i) {
        min_x = std::min(min_x, ps.pos_x[i]);
        min_y = std::min(min_y, ps.pos_y[i]);
        min_z = std::min(min_z, ps.pos_z[i]);
        max_x = std::max(max_x, ps.pos_x[i]);
        max_y = std::max(max_y, ps.pos_y[i]);
        max_z = std::max(max_z, ps.pos_z[i]);
    }

    root_cx = (min_x + max_x) /2;
    root_cy = (min_y + max_y ) / 2;
    root_cz = (min_z + max_z ) /2;
    float he_x = (max_x - min_x) /2 ;//half extent
    float he_y = (max_y - min_y) /2 ;
    float he_z = (max_z - min_z) /2;
    float half_size = std::max({he_x, he_y, he_z});
    half_size *= 1.01;
    half_size = std::max(half_size, 1e-4f);// ensure it isnt 0
    nodes.emplace_back(half_size);

    for (std::size_t i = 0 ;i<n;++i) {
        insert (i,0,0,root_cx,root_cy,root_cz,ps);
    }
}


void Octree::walk(int target_idx, int node_idx, ParticleSystem &ps, float theta, float G, float eps) const {
    if (nodes[node_idx].body_idx == -1) return; // leaf return
    if (nodes[node_idx].body_idx >=0 and nodes[node_idx].body_idx == target_idx) return ;//particle doesnt pull on itself

    if (nodes[node_idx].body_idx >=0 or nodes[node_idx].body_idx == -3) {
        float dx = nodes[node_idx].com_x -ps.pos_x[target_idx];
        float dy = nodes[node_idx].com_y -ps.pos_y[target_idx];
        float dz = nodes[node_idx].com_z -ps.pos_z[target_idx];

        float r2 = dx*dx + dy*dy + dz*dz + eps*eps;
        float inv_r3 = 1.0f / (r2* std::sqrt(r2));

        ps.ax[target_idx] += G * nodes[node_idx].total_mass * dx * inv_r3;
        ps.ay[target_idx] += G * nodes[node_idx].total_mass * dy * inv_r3;
        ps.az[target_idx] += G * nodes[node_idx].total_mass * dz * inv_r3;
    }

    else if (nodes[node_idx].body_idx == -2) {
        float s = 2* nodes[node_idx].half_size;
        float dx = nodes[node_idx].com_x - ps.pos_x[target_idx];
        float dy = nodes[node_idx].com_y - ps.pos_y[target_idx];
        float dz = nodes[node_idx].com_z - ps.pos_z[target_idx];
        float dist2 = dx*dx+dy*dy+dz*dz;

        if (s*s < theta * theta * dist2) { // s/d< theta


            float r2 = dist2 + eps*eps;
            float inv_r3 = 1.0f / (r2* std::sqrt(r2));

            ps.ax[target_idx] += G * nodes[node_idx].total_mass * dx * inv_r3;
            ps.ay[target_idx] += G * nodes[node_idx].total_mass * dy * inv_r3;
            ps.az[target_idx] += G * nodes[node_idx].total_mass * dz * inv_r3;
        }
        else {
            for (std::size_t i=0;i<8;++i) {
                if (nodes[node_idx].children[i] != -1) {
                    walk(target_idx,nodes[node_idx].children[i] , ps , theta , G ,eps);
                }
            }
        }
    }
}

void Octree::walkIterative(int target_idx, int node_idx, ParticleSystem &ps, float theta, float G, float eps) const {
    const float px = ps.pos_x[target_idx];
    const float py = ps.pos_y[target_idx];
    const float pz = ps.pos_z[target_idx];
    const float theta2 = theta * theta;
    const float eps2 = eps * eps;

    float acc_x = 0.0f;
    float acc_y = 0.0f;
    float acc_z = 0.0f;

    int stack[256];
    int sp = 0;
    stack[sp++] = node_idx;

    while ( sp > 0) {
        const Node& node = nodes[stack[--sp]]; // pop top node

        if (node.body_idx == -1 || node.body_idx == target_idx) continue; // skip self or empty

        float dx = node.com_x - px;
        float dy = node.com_y - py;
        float dz = node.com_z - pz;
        float dist2 = dx *dx + dy*dy+dz*dz;

        bool is_leaf = (node.body_idx >= 0 || node.body_idx == -3);
        float s= 2.0f * node.half_size;

        if (is_leaf || ( s*s < theta2 * dist2)) {
            float r2 = dist2 + eps2;
            float inv_r3 = 1.0f / (r2 * std::sqrt(r2));
            float f = G *node.total_mass * inv_r3;
            acc_x += f *dx;
            acc_y += f*dy;
            acc_z += f*dz;
        }
        else { // internal
            for (int i=0;i<8; ++i) {
                if (node.children[i] != -1 && sp <256) {
                    stack[sp++] = node.children[i];
                }
            }
        }
    }
    ps.ax[target_idx] = acc_x;
    ps.ay[target_idx] = acc_y;
    ps.az[target_idx] = acc_z;
}


void Octree::computeForce(ParticleSystem &ps, float theta, float G, float eps,bool parallel) const {
    std::size_t n = ps.pos_x.size();
    #pragma omp parallel for schedule(dynamic,64) if(parallel)// multithreading
    for (std::size_t i=0;i<n;i++) {
        walkIterative(i,0,ps,theta,G,eps);
    }
}
