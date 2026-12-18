#include "adrenoforge/navmesh_3d.hpp"

#include "Recast.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"

#include <chrono>
#include <cmath>
#include <cstring>

namespace adrenoforge {

struct NavMesh3D::Impl {
    dtNavMesh* nav_mesh = nullptr;
    dtNavMeshQuery* nav_query = nullptr;

    ~Impl() {
        if (nav_query) dtFreeNavMeshQuery(nav_query);
        if (nav_mesh) dtFreeNavMesh(nav_mesh);
    }
};

NavMesh3D::NavMesh3D() : impl_(new Impl()) {}

NavMesh3D::~NavMesh3D() {
    delete impl_;
}

namespace {

void add_box_mesh(std::vector<float>& verts, std::vector<int>& tris,
                  float cx, float cy, float cz, float hx, float hy, float hz) {
    const int base = static_cast<int>(verts.size() / 3);
    const float v[8][3] = {
        {cx - hx, cy - hy, cz - hz}, {cx + hx, cy - hy, cz - hz},
        {cx + hx, cy + hy, cz - hz}, {cx - hx, cy + hy, cz - hz},
        {cx - hx, cy - hy, cz + hz}, {cx + hx, cy - hy, cz + hz},
        {cx + hx, cy + hy, cz + hz}, {cx - hx, cy + hy, cz + hz}
    };
    for (int i = 0; i < 8; ++i) {
        verts.push_back(v[i][0]);
        verts.push_back(v[i][1]);
        verts.push_back(v[i][2]);
    }
    const int idx[36] = {
        3, 2, 6, 3, 6, 7, // top (+Y, walkable!)
        0, 5, 1, 0, 4, 5, // bottom
        4, 6, 5, 4, 7, 6, // front (+Z)
        1, 3, 0, 1, 2, 3, // back (-Z)
        0, 7, 4, 0, 3, 7, // left (-X)
        1, 5, 6, 1, 6, 2  // right (+X)
    };
    for (int i = 0; i < 36; ++i) tris.push_back(base + idx[i]);
}

} // namespace

bool NavMesh3D::build_harbor_navmesh() {
    auto t0 = std::chrono::steady_clock::now();

    if (impl_->nav_query) { dtFreeNavMeshQuery(impl_->nav_query); impl_->nav_query = nullptr; }
    if (impl_->nav_mesh)  { dtFreeNavMesh(impl_->nav_mesh);       impl_->nav_mesh = nullptr; }
    poly_count_ = 0;

    std::vector<float> verts;
    std::vector<int> tris;
    // 1. Main Neon Rain Harbor walkable concrete pier (-11..11 in X, -3.5..3.5 in Z)
    add_box_mesh(verts, tris, 0.0f, -0.25f, 0.0f, 11.0f, 0.25f, 3.5f);
    // 2. Background shipping containers & dock kiosk obstacles (carve real Detour obstacle corridors!)
    add_box_mesh(verts, tris, -6.4f, 1.35f, -2.85f, 2.2f, 1.35f, 0.95f);
    add_box_mesh(verts, tris,  6.2f, 1.35f, -2.85f, 2.2f, 1.35f, 0.95f);
    add_box_mesh(verts, tris,  3.1f, 1.15f, -2.40f, 1.1f, 1.15f, 0.75f);
    // 3. Harbor mooring bollards along front edge
    add_box_mesh(verts, tris, -3.8f, 0.45f, 2.45f, 0.35f, 0.45f, 0.35f);
    add_box_mesh(verts, tris,  1.2f, 0.45f, 2.45f, 0.35f, 0.45f, 0.35f);
    add_box_mesh(verts, tris,  6.2f, 0.45f, 2.45f, 0.35f, 0.45f, 0.35f);

    const int nverts = static_cast<int>(verts.size() / 3);
    const int ntris  = static_cast<int>(tris.size() / 3);

    rcConfig cfg{};
    cfg.cs = 0.25f;
    cfg.ch = 0.20f;
    cfg.walkableSlopeAngle = 45.0f;
    cfg.walkableHeight = static_cast<int>(std::ceil(1.8f / cfg.ch));
    cfg.walkableClimb  = static_cast<int>(std::floor(0.55f / cfg.ch));
    cfg.walkableRadius = static_cast<int>(std::ceil(0.45f / cfg.cs));
    cfg.maxEdgeLen = static_cast<int>(12.0f / cfg.cs);
    cfg.maxSimplificationError = 1.3f;
    cfg.minRegionArea = 4;
    cfg.mergeRegionArea = 16;
    cfg.maxVertsPerPoly = 6;
    cfg.detailSampleDist = 3.0f;
    cfg.detailSampleMaxError = 1.0f;

    rcCalcBounds(verts.data(), nverts, cfg.bmin, cfg.bmax);
    rcCalcGridSize(cfg.bmin, cfg.bmax, cfg.cs, &cfg.width, &cfg.height);

    rcContext ctx(false);
    rcHeightfield* solid = rcAllocHeightfield();
    if (!solid || !rcCreateHeightfield(&ctx, *solid, cfg.width, cfg.height, cfg.bmin, cfg.bmax, cfg.cs, cfg.ch)) {
        if (solid) rcFreeHeightField(solid);
        return false;
    }

    std::vector<unsigned char> triareas(static_cast<size_t>(ntris), 0);
    rcMarkWalkableTriangles(&ctx, cfg.walkableSlopeAngle, verts.data(), nverts, tris.data(), ntris, triareas.data());
    rcRasterizeTriangles(&ctx, verts.data(), nverts, tris.data(), triareas.data(), ntris, *solid, cfg.walkableClimb);
    rcFilterLowHangingWalkableObstacles(&ctx, cfg.walkableClimb, *solid);
    rcFilterLedgeSpans(&ctx, cfg.walkableHeight, cfg.walkableClimb, *solid);
    rcFilterWalkableLowHeightSpans(&ctx, cfg.walkableHeight, *solid);

    rcCompactHeightfield* chf = rcAllocCompactHeightfield();
    if (!chf || !rcBuildCompactHeightfield(&ctx, cfg.walkableHeight, cfg.walkableClimb, *solid, *chf)) {
        rcFreeHeightField(solid);
        if (chf) rcFreeCompactHeightfield(chf);
        return false;
    }
    rcFreeHeightField(solid);

    rcErodeWalkableArea(&ctx, cfg.walkableRadius, *chf);
    rcBuildDistanceField(&ctx, *chf);
    rcBuildRegions(&ctx, *chf, 0, cfg.minRegionArea, cfg.mergeRegionArea);

    rcContourSet* cset = rcAllocContourSet();
    if (!cset || !rcBuildContours(&ctx, *chf, cfg.maxSimplificationError, cfg.maxEdgeLen, *cset)) {
        rcFreeCompactHeightfield(chf);
        if (cset) rcFreeContourSet(cset);
        return false;
    }

    rcPolyMesh* pmesh = rcAllocPolyMesh();
    if (!pmesh || !rcBuildPolyMesh(&ctx, *cset, cfg.maxVertsPerPoly, *pmesh)) {
        rcFreeContourSet(cset);
        rcFreeCompactHeightfield(chf);
        if (pmesh) rcFreePolyMesh(pmesh);
        return false;
    }

    rcPolyMeshDetail* dmesh = rcAllocPolyMeshDetail();
    if (!dmesh || !rcBuildPolyMeshDetail(&ctx, *pmesh, *chf, cfg.detailSampleDist, cfg.detailSampleMaxError, *dmesh)) {
        rcFreePolyMesh(pmesh);
        rcFreeContourSet(cset);
        rcFreeCompactHeightfield(chf);
        if (dmesh) rcFreePolyMeshDetail(dmesh);
        return false;
    }
    rcFreeCompactHeightfield(chf);
    rcFreeContourSet(cset);

    for (int i = 0; i < pmesh->npolys; ++i) {
        if (pmesh->areas[i] == RC_WALKABLE_AREA) pmesh->flags[i] = 1;
    }

    dtNavMeshCreateParams params{};
    params.verts = pmesh->verts;
    params.vertCount = pmesh->nverts;
    params.polys = pmesh->polys;
    params.polyAreas = pmesh->areas;
    params.polyFlags = pmesh->flags;
    params.polyCount = pmesh->npolys;
    params.nvp = pmesh->nvp;
    params.detailMeshes = dmesh->meshes;
    params.detailVerts = dmesh->verts;
    params.detailVertsCount = dmesh->nverts;
    params.detailTris = dmesh->tris;
    params.detailTriCount = dmesh->ntris;
    params.walkableHeight = 1.8f;
    params.walkableRadius = 0.45f;
    params.walkableClimb = 0.55f;
    rcVcopy(params.bmin, pmesh->bmin);
    rcVcopy(params.bmax, pmesh->bmax);
    params.cs = cfg.cs;
    params.ch = cfg.ch;
    params.buildBvTree = true;

    unsigned char* nav_data = nullptr;
    int nav_data_size = 0;
    const bool ok = dtCreateNavMeshData(&params, &nav_data, &nav_data_size);
    poly_count_ = pmesh->npolys;
    rcFreePolyMesh(pmesh);
    rcFreePolyMeshDetail(dmesh);
    if (!ok || !nav_data) return false;

    impl_->nav_mesh = dtAllocNavMesh();
    if (!impl_->nav_mesh || dtStatusFailed(impl_->nav_mesh->init(nav_data, nav_data_size, DT_TILE_FREE_DATA))) {
        dtFree(nav_data);
        return false;
    }
    impl_->nav_query = dtAllocNavMeshQuery();
    if (!impl_->nav_query || dtStatusFailed(impl_->nav_query->init(impl_->nav_mesh, 512))) {
        return false;
    }

    auto t1 = std::chrono::steady_clock::now();
    build_time_ms_ = std::chrono::duration<float, std::milli>(t1 - t0).count();
    return poly_count_ > 0;
}

bool NavMesh3D::find_path(Vec3f start, Vec3f target, std::vector<Vec3f>& out_waypoints) const {
    out_waypoints.clear();
    if (!impl_ || !impl_->nav_query || poly_count_ <= 0) return false;

    dtQueryFilter filter;
    filter.setIncludeFlags(0xFFFF);
    filter.setExcludeFlags(0);

    const float extents[3] = {2.5f, 3.0f, 2.5f};
    const float spos[3] = {start.x, start.y, start.z};
    const float tpos[3] = {target.x, target.y, target.z};
    dtPolyRef start_ref = 0, end_ref = 0;
    float s_near[3]{}, t_near[3]{};

    impl_->nav_query->findNearestPoly(spos, extents, &filter, &start_ref, s_near);
    impl_->nav_query->findNearestPoly(tpos, extents, &filter, &end_ref, t_near);
    if (!start_ref || !end_ref) return false;

    dtPolyRef polys[64];
    int npolys = 0;
    impl_->nav_query->findPath(start_ref, end_ref, s_near, t_near, &filter, polys, &npolys, 64);
    if (npolys <= 0) return false;

    float straight[64 * 3];
    unsigned char flags[64];
    dtPolyRef spoly[64];
    int nstraight = 0;
    impl_->nav_query->findStraightPath(s_near, t_near, polys, npolys, straight, flags, spoly, &nstraight, 64);
    if (nstraight <= 0) return false;

    out_waypoints.reserve(static_cast<size_t>(nstraight));
    for (int i = 0; i < nstraight; ++i) {
        out_waypoints.push_back({straight[i * 3 + 0], straight[i * 3 + 1], straight[i * 3 + 2]});
    }
    queries_executed_++;
    return true;
}

} // namespace adrenoforge
