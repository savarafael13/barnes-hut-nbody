#include "sim/octree.hpp"


static int getOctant(int p , const Node& node , const ParticleSystem& ps) {
    int oct =0;
    if (ps.pos_x[p] >= node.cx) oct |= 1;
    if (ps.pos_y[p] >=node.cy) oct |=2;
    if (ps.pos_z[p] >= node.cz) oct |=4;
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


void Octree::insert(int p, int node_idx, int depth, const ParticleSystem& ps) {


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

            float cx = nodes[node_idx].cx;
            float cy = nodes[node_idx].cy;
            float cz = nodes[node_idx].cz;
            float child_half = nodes[node_idx].half_size * 0.5f;

            for (int i=0; i< 8; ++i) {

                float child_cx = cx + ((i & 1) ? child_half : -child_half);
                float child_cy = cy + (((i>>1) & 1) ? child_half : -child_half);
                float child_cz = cz + (((i>>2) & 1) ? child_half : -child_half);
                int child_idx = static_cast<int>(nodes.size());
                nodes.emplace_back(child_cx , child_cy,child_cz,child_half);
                nodes[node_idx].children[i] = child_idx;

            }
            //route both old p and p into their child octants
            int old_oct = getOctant(old_p, nodes[node_idx],ps);
            int new_oct = getOctant(p, nodes[node_idx],ps);
            insert(old_p , nodes[node_idx].children[old_oct],depth + 1 , ps);
            insert(p,nodes[node_idx].children[new_oct],depth+1,ps);

        }
    }
    else if ( nodes[node_idx].body_idx == -2) {
        //internal node update mass com then descned
        addParticleMass(nodes[node_idx] , p ,ps);
        int oct = getOctant(p,nodes[node_idx],ps);
        insert(p,nodes[node_idx].children[oct],depth + 1 ,ps);
    }
    else if (nodes[node_idx].body_idx == -3) {
        //existing multi particle leaf at max depth
        addParticleMass(nodes[node_idx],p,ps);
    }
}