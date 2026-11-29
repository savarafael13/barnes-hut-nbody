#include "sim/octree.hpp"


void Octree::insert(int p, int node_idx, int depth, const ParticleSystem& ps) {
    Node& node = nodes[node_idx];

    if (nodes[node_idx].body_idx == -1) {
        //drop and return since empty
        node.body_idx = p; // this leaf holds particle number p
        node.total_mass = ps.m[p];
        node.com_x = ps.pos_x[p];
        node.com_y = ps.pos_y[p];
        node.com_z = ps.pos_z[p];
    }

    else if ( nodes[node_idx].body_idx >= 0 ) {
        int old_p = node.body_idx;
        if (depth == max_depth) {
            node.body_idx = -3; //multi particle leaf
            node.total_mass += ps.m[p];
            node.total_mass += ps.m[old_p];
            node.com_x = ps.m[p] * ps.pos_x[p];
            node.com_y = ps.m[p] * ps.pos_y[p];
            node.com_z = ps.m[p] * ps.pos_z[p];

            node.com_x /= node.total_mass;
            node.com_y /= node.total_mass;
            node.com_z /= node.total_mass;
        }
        else {

            node.body_idx = -2;
            //reset mass and com
            node.total_mass = 0.0f;
            node.com_x = 0.0f;
            node.com_y = 0.0f;
            node.com_z = 0.0f;

            int node.children[8];
            for (int i=0; i< 8; ++i) {

            }

        }
    }
}