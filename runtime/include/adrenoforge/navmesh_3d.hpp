#pragma once

#include "adrenoforge/physics_3d.hpp"
#include <cstdint>
#include <vector>

namespace adrenoforge {

class NavMesh3D {
public:
    NavMesh3D();
    ~NavMesh3D();

    NavMesh3D(const NavMesh3D&) = delete;
    NavMesh3D& operator=(const NavMesh3D&) = delete;

    // Builds a real 3D Recast & Detour NavMesh for the Neon Rain Harbor arena + obstacles.
    bool build_harbor_navmesh();

    // Queries a real Detour NavMesh straight-line corridor path from start to target.
    bool find_path(Vec3f start, Vec3f target, std::vector<Vec3f>& out_waypoints) const;

    bool ready() const { return poly_count_ > 0; }
    int poly_count() const { return poly_count_; }
    float build_time_ms() const { return build_time_ms_; }
    uint64_t queries_executed() const { return queries_executed_; }

private:
    struct Impl;
    Impl* impl_ = nullptr;
    int poly_count_ = 0;
    float build_time_ms_ = 0.0f;
    mutable uint64_t queries_executed_ = 0;
};

} // namespace adrenoforge
