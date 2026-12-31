#ifndef INCLUDES
#define INCLUDES
#include "types.hpp"
#include "global_vars.hpp"
#include "constants.h"
#include "general_functions.hpp"
#endif
//sphere data: x,y,z,radius
//cylinder data: x1,y1,z1,x2,y2,z2,radius
//line data: x1,y1,z1,x2,y2,z2, thickness
//cube data: x,y,z,sx,sy,sz
//mesh data (triangles): x11,y11,z11,x12,y12,z12,x13,y13,z13,     x21,y21,z21,x22,y22,z22,x23,y23,z23, and so on for each triangle

inline void debug_set_color(float r, float g, float b) {
    debug_data.push_back({DEBUG_COLOR, {r, g, b}});
}
inline void debug_draw_sphere(Vec3 pos, float radius) {
    debug_data.push_back({DEBUG_SPHERE, {pos.x, pos.y, pos.z, radius}});
}
inline void debug_draw_line(Vec3 p1, Vec3 p2, float thickness) {
    debug_data.push_back({DEBUG_LINE, {p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, thickness}});
}
inline void debug_draw_cylinder(Vec3 p1, Vec3 p2, float radius) {
    debug_data.push_back({DEBUG_CYLINDER, {p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, radius}});
}
inline void debug_draw_cube(Vec3 pos, Vec3 size) {
    debug_data.push_back({DEBUG_CUBE, {pos.x, pos.y, pos.z, size.x, size.y, size.z}});
}
inline void debug_draw_triangle(Vec3 v1, Vec3 v2, Vec3 v3) {
    debug_data.push_back({DEBUG_MESH, {v1.x, v1.y, v1.z, v2.x, v2.y, v2.z, v3.x, v3.y, v3.z}});
}
inline void debug_draw_road_mesh() {
    if (road_debug_triangles.empty() && road_debug_segments.empty()) return;

    const float triangle_draw_dist = 100.0f;
    const float roadpart_draw_dist = 200.0f;

    debug_set_color(0.0f, 1.0f, 0.0f);
    for (const auto& tri : road_debug_triangles) {
        Vec3 center = (tri.a + tri.b + tri.c) * (1.0f / 3.0f);
        float dx = center.x - x_pos;
        float dy = center.y - y_pos;
        float dz = center.z - z_pos;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist > triangle_draw_dist) continue;

        debug_draw_triangle(tri.a, tri.b, tri.c);
        debug_draw_line(tri.a, tri.b, 0.3f);
        debug_draw_line(tri.b, tri.c, 0.3f);
        debug_draw_line(tri.c, tri.a, 0.3f);
    }

    debug_set_color(1.0f, 0.0f, 0.0f);
    for (const auto& seg : road_debug_segments) {
        float dx = seg.a.x - x_pos;
        float dy = seg.a.y - y_pos;
        float dz = seg.a.z - z_pos;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist > roadpart_draw_dist) continue;
        debug_draw_line(seg.a, seg.b, 0.5f);
    }
}
inline float debug_joint_force(const cardata& car, const carrenderdata& rdata, int joint_index) {
    if (joint_index >= car.active_joints_count) return 0.0f;

    const joint_core& joint = rdata.joints_core[joint_index];
    const joint_extra& extra = rdata.joints_extra[joint_index];
    if (joint.p1 < 0 || joint.p1 >= car.points_count ||
        joint.p2 < 0 || joint.p2 >= car.points_count) return 0.0f;

    const Vec3& a = rdata.points[joint.p1];
    const Vec3& b = rdata.points[joint.p2];
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float dz = b.z - a.z;
    const float distance = sqrtf(dx * dx + dy * dy + dz * dz);
    if (distance < 1e-6f) return 0.0f;
    if (extra.attribute == ATTRIBUTE_ICJ &&
        !(distance < joint.rest_len - joint.rest_len * extra.elastic_margin)) {
        return 0.0f;
    }

    // carrenderdata::points je Vec3 bez vx/vy/vz, takže počítáme jen sílu pružiny (100% bez data race)
    const float spring_force = joint.stiffness * (distance - joint.rest_len) * 20000.0f;
    const float force_limit = fabsf(car.force_clamp);
    const float force = fmaxf(-force_limit, fminf(spring_force, force_limit));
    return fabsf(force);
}

inline float debug_joint_value(const cardata& car, const carrenderdata& rdata, int joint_index) {
    const float force = debug_joint_force(car, rdata, joint_index);
    if (debug.mode != DEBUG_JOINT_FORCE_PER_STIFFNESS) return force;

    const float stiffness = fabsf(rdata.joints_core[joint_index].stiffness);
    return stiffness > 0.0f ? force / stiffness : 0.0f;
}

inline void draw_force_debug_joints() {
    int ridx = carb.render_idx;
    int car_count = std::min((int)cars.size(), (int)carb.cars[ridx].size());

    float max_value = 0.0f;
    for (int meh = 0; meh < car_count; meh++) {
        const cardata& car = cars[meh];
        const carrenderdata& rdata = carb.cars[ridx][meh];
        for (int joint_index = 0; joint_index < car.active_joints_count; joint_index++) {
            if (debug.hide_group[rdata.joints_extra[joint_index].group]) continue;
            max_value = fmaxf(max_value, debug_joint_value(car, rdata, joint_index));
        }
    }

    for (int meh = 0; meh < car_count; meh++) {
        const cardata& car = cars[meh];
        const carrenderdata& rdata = carb.cars[ridx][meh];
        for (int joint_index = 0; joint_index < car.joints_count; joint_index++) {
            const joint_core& joint = rdata.joints_core[joint_index];
            const joint_extra& joint_e = rdata.joints_extra[joint_index];
            if (joint.p1 < 0 || joint.p1 >= car.points_count ||
                joint.p2 < 0 || joint.p2 >= car.points_count ||
                debug.hide_group[joint_e.group]) continue;

            const float value = debug_joint_value(car, rdata, joint_index);
            const float normalized_force = max_value > 0.0f ? value / max_value : 0.0f;
            float r, g, b;
            if (normalized_force < 1.0f / 3.0f) {
                r = 0.0f;
                g = normalized_force * 3.0f;
                b = 1.0f;
            } else if (normalized_force < 2.0f / 3.0f) {
                const float t = normalized_force * 3.0f - 1.0f;
                r = t;
                g = 1.0f;
                b = 1.0f - t;
            } else {
                r = 1.0f;
                g = 1.0f - (normalized_force * 3.0f - 2.0f);
                b = 0.0f;
            }

            debug_set_color(r, g, b);
            debug_draw_line(
                rdata.points[joint.p1],
                rdata.points[joint.p2],
                debug.joint_rendered_thickness
            );
        }
    }
}

inline void draw_car_wheels_debug(const cardata& car, const carrenderdata& rdata) {
    for (int i = 0; i < car.wheels_count; i++) {
        const wheel& w = car.wheels[i];
        if (w.p1 < 0 || w.p1 >= car.points_count ||
            w.p2 < 0 || w.p2 >= car.points_count) continue;

        // Střed kola bereme ze snapshotu, aby seděl přesně s deformací kastle
        const Vec3& p1 = rdata.points[w.p1];
        const Vec3& p2 = rdata.points[w.p2];
        Vec3 hubCenter = {
            (p1.x + p2.x) * 0.5f,
            (p1.y + p2.y) * 0.5f,
            (p1.z + p2.z) * 0.5f
        };

        // 1. VÁLEC CELÉ PNEUMATIKY
        Vec3 halfWidthVec = {
            w.axleDir.x * (w.width * 0.5f),
            w.axleDir.y * (w.width * 0.5f),
            w.axleDir.z * (w.width * 0.5f)
        };
        Vec3 side1 = {hubCenter.x - halfWidthVec.x, hubCenter.y - halfWidthVec.y, hubCenter.z - halfWidthVec.z};
        Vec3 side2 = {hubCenter.x + halfWidthVec.x, hubCenter.y + halfWidthVec.y, hubCenter.z + halfWidthVec.z};

        if (w.onRim) {
            debug_set_color(1.0f, 0.4f, 0.0f);
        } else {
            debug_set_color(0.25f, 0.25f, 0.28f);
        }
        debug_draw_cylinder(side1, side2, w.radius);

        Vec3 rimSide1 = {hubCenter.x - halfWidthVec.x * 1.02f, hubCenter.y - halfWidthVec.y * 1.02f, hubCenter.z - halfWidthVec.z * 1.02f};
        Vec3 rimSide2 = {hubCenter.x + halfWidthVec.x * 1.02f, hubCenter.y + halfWidthVec.y * 1.02f, hubCenter.z + halfWidthVec.z * 1.02f};
        debug_set_color(0.75f, 0.75f, 0.8f);
        debug_draw_cylinder(rimSide1, rimSide2, w.rimRadius);

        // 2. SMĚR DOPŘEDU
        Vec3 fwdEnd = {
            hubCenter.x + w.forwardDir.x * (w.radius * 1.3f),
            hubCenter.y + w.forwardDir.y * (w.radius * 1.3f),
            hubCenter.z + w.forwardDir.z * (w.radius * 1.3f)
        };
        debug_set_color(0.1f, 0.5f, 1.0f);
        debug_draw_line(hubCenter, fwdEnd, 0.04f);

        // 3. RAYCAST PAPRSKY VE VĚJÍŘI
        int count = (w.rayCount < wheel::MAX_RAYS) ? w.rayCount : wheel::MAX_RAYS;
        for (int r = 0; r < count; r++) {
            const TireRayHit& hit = w.rayHits[r];

            if (hit.hit) {
                debug_set_color(1.0f, 0.1f, 0.1f);
                debug_draw_line(hubCenter, hit.contactPoint, 0.03f);
                debug_draw_sphere(hit.contactPoint, 0.035f);

                Vec3 normEnd = {
                    hit.contactPoint.x + hit.normal.x * 0.25f,
                    hit.contactPoint.y + hit.normal.y * 0.25f,
                    hit.contactPoint.z + hit.normal.z * 0.25f
                };
                debug_set_color(1.0f, 1.0f, 0.0f);
                debug_draw_line(hit.contactPoint, normEnd, 0.02f);
            } else {
                Vec3 rayEnd = {
                    hubCenter.x + hit.rayDir.x * w.radius,
                    hubCenter.y + hit.rayDir.y * w.radius,
                    hubCenter.z + hit.rayDir.z * w.radius
                };
                debug_set_color(0.1f, 0.9f, 0.2f);
                debug_draw_line(hubCenter, rayEnd, 0.02f);
            }
        }
    }
}

inline void draw_car_debug_line(const carrenderdata& rdata, int ii) {
    const joint_core& j = rdata.joints_core[ii];
    debug_data.push_back({DEBUG_LINE, {
        rdata.points[j.p1].x,
        rdata.points[j.p1].y,
        rdata.points[j.p1].z,
        rdata.points[j.p2].x,
        rdata.points[j.p2].y,
        rdata.points[j.p2].z,
        debug.joint_rendered_thickness
    }});
}

inline void draw_car_debug_line_amp(const cardata& c, const carrenderdata& rdata, int ii, float amp) {
    const joint_core& j = rdata.joints_core[ii];
    debug_data.push_back({DEBUG_LINE, {
        rdata.points[j.p1].x + ((rdata.points[j.p1].x - c.debug_last_poses[j.p1].x) * amp),
        rdata.points[j.p1].y + ((rdata.points[j.p1].y - c.debug_last_poses[j.p1].y) * amp),
        rdata.points[j.p1].z + ((rdata.points[j.p1].z - c.debug_last_poses[j.p1].z) * amp),
        rdata.points[j.p2].x + ((rdata.points[j.p2].x - c.debug_last_poses[j.p2].x) * amp),
        rdata.points[j.p2].y + ((rdata.points[j.p2].y - c.debug_last_poses[j.p2].y) * amp),
        rdata.points[j.p2].z + ((rdata.points[j.p2].z - c.debug_last_poses[j.p2].z) * amp),
        debug.joint_rendered_thickness
    }});
}
void get_editor_selected_indices(std::vector<int>& out);

inline Vec3 debug_rotate_euler(Vec3 p, float rx, float ry, float rz) {
    float sx = sinf(rx), cx = cosf(rx);
    float sy = sinf(ry), cy = cosf(ry);
    float sz = sinf(rz), cz = cosf(rz);

    // Stejné pořadí rotací (Y -> X -> Z) jako u OBB vykreslování v draw_car_debug
    float x1 = p.x * cy + p.z * sy;
    float z1 = -p.x * sy + p.z * cy;
    p.x = x1; p.z = z1;

    float y1 = p.y * cx - p.z * sx;
    float z2 = p.y * sx + p.z * cx;
    p.y = y1; p.z = z2;

    float x2 = p.x * cz - p.y * sz;
    float y2 = p.x * sz + p.y * cz;
    p.x = x2; p.y = y2;

    return p;
}

inline void debug_draw_box_mesh_orange(const Vec3 v[8]) {
    // Lehce odlišené odstíny oranžové podle osy stěny, aby byly vidět hrany i bez stínování
    // Horní (+Y) a spodní (-Y)
    debug_set_color(1.0f, 0.62f, 0.12f);
    debug_draw_triangle(v[3], v[2], v[6]);
    debug_draw_triangle(v[3], v[6], v[7]);
    debug_draw_triangle(v[4], v[5], v[1]);
    debug_draw_triangle(v[4], v[1], v[0]);

    // Přední (+Z) a zadní (-Z)
    debug_set_color(1.0f, 0.48f, 0.0f);
    debug_draw_triangle(v[0], v[1], v[2]);
    debug_draw_triangle(v[0], v[2], v[3]);
    debug_draw_triangle(v[5], v[4], v[7]);
    debug_draw_triangle(v[5], v[7], v[6]);

    // Pravá (+X) a levá (-X)
    debug_set_color(0.85f, 0.36f, 0.0f);
    debug_draw_triangle(v[1], v[5], v[6]);
    debug_draw_triangle(v[1], v[6], v[2]);
    debug_draw_triangle(v[4], v[0], v[3]);
    debug_draw_triangle(v[4], v[3], v[7]);
}

inline void debug_draw_editor_box(Vec3 center, Vec3 half_extents, Vec3 rot_deg) {
    const float d2r = PI / 180.0f;
    const float rx = rot_deg.x * d2r;
    const float ry = rot_deg.y * d2r;
    const float rz = rot_deg.z * d2r;

    const float hx = fabsf(half_extents.x);
    const float hy = fabsf(half_extents.y);
    const float hz = fabsf(half_extents.z);

    const float vx[8] = {-hx,  hx,  hx, -hx, -hx,  hx,  hx, -hx};
    const float vy[8] = {-hy, -hy,  hy,  hy, -hy, -hy,  hy,  hy};
    const float vz[8] = { hz,  hz,  hz,  hz, -hz, -hz, -hz, -hz};

    Vec3 v[8];
    for (int i = 0; i < 8; i++) {
        Vec3 p = debug_rotate_euler({vx[i], vy[i], vz[i]}, rx, ry, rz);
        v[i] = {p.x + center.x, p.y + center.y, p.z + center.z};
    }
    debug_draw_box_mesh_orange(v);
}

inline void debug_draw_editor_obb_nested(
    Vec3 parent_pos, Vec3 parent_rot_deg,
    Vec3 local_center, Vec3 half_extents, Vec3 local_rot_deg
) {
    const float d2r = PI / 180.0f;
    const float lrx = local_rot_deg.x * d2r;
    const float lry = local_rot_deg.y * d2r;
    const float lrz = local_rot_deg.z * d2r;

    const float prx = parent_rot_deg.x * d2r;
    const float pry = parent_rot_deg.y * d2r;
    const float prz = parent_rot_deg.z * d2r;

    const float hx = fabsf(half_extents.x);
    const float hy = fabsf(half_extents.y);
    const float hz = fabsf(half_extents.z);

    const float vx[8] = {-hx,  hx,  hx, -hx, -hx,  hx,  hx, -hx};
    const float vy[8] = {-hy, -hy,  hy,  hy, -hy, -hy,  hy,  hy};
    const float vz[8] = { hz,  hz,  hz,  hz, -hz, -hz, -hz, -hz};

    Vec3 v[8];
    for (int i = 0; i < 8; i++) {
        Vec3 p = debug_rotate_euler({vx[i], vy[i], vz[i]}, lrx, lry, lrz);
        p.x += local_center.x;
        p.y += local_center.y;
        p.z += local_center.z;
        p = debug_rotate_euler(p, prx, pry, prz);
        v[i] = {p.x + parent_pos.x, p.y + parent_pos.y, p.z + parent_pos.z};
    }
    debug_draw_box_mesh_orange(v);
}

bool get_editor_ab_world_points(Vec3& outA, Vec3& outB);
inline void draw_editor_selection_debug() {
    if (!editor_mode || debug.mode == 0) return;

    std::vector<int> selected;
    get_editor_selected_indices(selected);
    if (selected.empty()) return;

    for (int idx : selected) {
        if (idx < 0 || idx >= static_cast<int>(editorObjects.size())) continue;
        const editorObject& eo = editorObjects[idx];

        if (eo.type == "cube") {
            debug_draw_editor_box(
                eo.pos,
                {eo.size.x * 0.5f, eo.size.y * 0.5f, eo.size.z * 0.5f},
                eo.rot
            );
        } else if (eo.type == "model") {
            if (eo.obbs.empty()) {
                // Záložní box 1×1×1, pokud model ještě nemá žádné OBB
                debug_draw_editor_box(eo.pos, {0.5f, 0.5f, 0.5f}, eo.rot);
            } else {
                for (const collision_box& b : eo.obbs) {
                    debug_draw_editor_obb_nested(
                        eo.pos,
                        eo.rot,
                        {b.cx, b.cy, b.cz},
                        {b.hx * 0.5f, b.hy * 0.5f, b.hz * 0.5f},
                        {b.rx, b.ry, b.rz}
                    );
                }
            }
        } else if (eo.type == "tree_rect" || eo.type == "bush_rect") {
            float min_x = fminf((float)eo.start.x, (float)eo.end.x);
            float max_x = fmaxf((float)eo.start.x, (float)eo.end.x);
            float min_z = fminf((float)eo.start.y, (float)eo.end.y);
            float max_z = fmaxf((float)eo.start.y, (float)eo.end.y);
            debug_draw_editor_box(
                {(min_x + max_x) * 0.5f, eo.pos.y + 1.0f, (min_z + max_z) * 0.5f},
                {fmaxf((max_x - min_x) * 0.5f, 0.5f), 1.0f, fmaxf((max_z - min_z) * 0.5f, 0.5f)},
                {0.0f, 0.0f, 0.0f}
            );
        } else if (eo.type == "slope") {
            float min_y = fminf((float)eo.slope_y.x, (float)eo.slope_y.y);
            float max_y = fmaxf((float)eo.slope_y.x, (float)eo.slope_y.y);
            debug_draw_editor_box(
                {eo.pos.x + eo.size.x * 0.5f, (min_y + max_y) * 0.5f, eo.pos.z + eo.size.z * 0.5f},
                {fmaxf(fabsf(eo.size.x) * 0.5f, 0.5f), fmaxf((max_y - min_y) * 0.5f, 0.25f), fmaxf(fabsf(eo.size.z) * 0.5f, 0.5f)},
                {0.0f, 0.0f, 0.0f}
            );
        } else if (eo.type == "ramp") {
            debug_draw_editor_box(
                eo.pos,
                {eo.size.x * 0.5f, eo.size.y * 0.5f, eo.size.z * 0.5f},
                {0.0f, eo.rot.y, 0.0f}
            );
        } else if (eo.type == "loop") {
            debug_draw_editor_box(
                eo.pos,
                {fmaxf(eo.width * 0.5f, 0.5f), fmaxf(eo.thickness * 0.5f, 0.5f), fmaxf(eo.length * 0.5f, 0.5f)},
                {0.0f, 0.0f, 0.0f}
            );
        } else {
            // klady, retarder, stopsign apod.
            debug_draw_editor_box(eo.pos, {0.75f, 0.75f, 0.75f}, {0.0f, eo.rot.y, 0.0f});
        }
    }

}
inline void debug_draw_ab_marker(Vec3 c, float r) {
    Vec3 t  = { c.x,     c.y + r, c.z     };
    Vec3 b  = { c.x,     c.y - r, c.z     };
    Vec3 px = { c.x + r, c.y,     c.z     };
    Vec3 nx = { c.x - r, c.y,     c.z     };
    Vec3 pz = { c.x,     c.y,     c.z + r };
    Vec3 nz = { c.x,     c.y,     c.z - r };

    // Horní polovina
    debug_draw_triangle(pz, px, t);
    debug_draw_triangle(px, nz, t);
    debug_draw_triangle(nz, nx, t);
    debug_draw_triangle(nx, pz, t);

    // Dolní polovina
    debug_draw_triangle(px, pz, b);
    debug_draw_triangle(nz, px, b);
    debug_draw_triangle(nx, nz, b);
    debug_draw_triangle(pz, nx, b);
}

inline void debug_draw_ab_beam(Vec3 a, Vec3 b, float r) {
    Vec3 d = { b.x - a.x, b.y - a.y, b.z - a.z };
    float len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (len < 1e-4f) return;
    d.x /= len; d.y /= len; d.z /= len;

    Vec3 up = (fabsf(d.y) < 0.9f) ? Vec3{ 0.0f, 1.0f, 0.0f } : Vec3{ 1.0f, 0.0f, 0.0f };
    Vec3 u = {
        d.y * up.z - d.z * up.y,
        d.z * up.x - d.x * up.z,
        d.x * up.y - d.y * up.x
    };
    float ulen = sqrtf(u.x * u.x + u.y * u.y + u.z * u.z);
    if (ulen < 1e-4f) return;
    u.x = (u.x / ulen) * r; u.y = (u.y / ulen) * r; u.z = (u.z / ulen) * r;

    Vec3 v = {
        d.y * u.z - d.z * u.y,
        d.z * u.x - d.x * u.z,
        d.x * u.y - d.y * u.x
    };

    Vec3 qa[4] = {
        { a.x + u.x, a.y + u.y, a.z + u.z },
        { a.x + v.x, a.y + v.y, a.z + v.z },
        { a.x - u.x, a.y - u.y, a.z - u.z },
        { a.x - v.x, a.y - v.y, a.z - v.z }
    };
    Vec3 qb[4] = {
        { b.x + u.x, b.y + u.y, b.z + u.z },
        { b.x + v.x, b.y + v.y, b.z + v.z },
        { b.x - u.x, b.y - u.y, b.z - u.z },
        { b.x - v.x, b.y - v.y, b.z - v.z }
    };

    for (int i = 0; i < 4; ++i) {
        int n = (i + 1) & 3;
        debug_draw_triangle(qa[i], qa[n], qb[n]);
        debug_draw_triangle(qa[i], qb[n], qb[i]);
    }
}

inline void draw_editor_ab_debug() {
    if (!editor_mode) return;

    Vec3 abA, abB;
    if (!get_editor_ab_world_points(abA, abB)) return;

    debug_set_color(0.1f, 1.0f, 0.3f);   // A = zelená
    debug_draw_ab_marker(abA, 0.35f);

    debug_set_color(1.0f, 0.15f, 0.25f); // B = červená
    debug_draw_ab_marker(abB, 0.35f);

    debug_set_color(1.0f, 1.0f, 0.0f);   // spojnice A–B
    debug_draw_ab_beam(abA, abB, 0.05f);
}
inline void draw_car_debug() {
    draw_editor_ab_debug();
    if (debug.mode == 0) return;
draw_editor_selection_debug();
    if (debug.mode == DEBUG_JOINT_FORCE || debug.mode == DEBUG_JOINT_FORCE_PER_STIFFNESS) {
        draw_force_debug_joints();
        return;
    }
    if (debug.mode == 6) {
        debug_draw_road_mesh();
    }
    for (auto& chal : chaloupky) {
        debug_data.push_back({DEBUG_COLOR, {0.8f, 0.8f, 0.2f}});
        debug_draw_cylinder({chal.y, 0.0f, chal.x}, {chal.y, 2000.0f, chal.x}, 20.0f);
    }
    for (auto& chal : major_road_points) {
        debug_data.push_back({DEBUG_COLOR, {0.2f, 0.2f, 1.0f}});
        debug_draw_cylinder({chal.y, 0.0f, chal.x}, {chal.y, 3000.0f, chal.x}, 15.0f);
    }

    if (debug.mode == 5) {
        debug_set_color(1.0f, 0.0f, 0.0f);
        int chunks_drawn = 10;
        float chunk_sz = CHUNK_SIZE;

        int start_x = static_cast<int>(std::floor(x_pos / chunk_sz)) * (int)chunk_sz - (int)chunk_sz * chunks_drawn;
        int end_x   = static_cast<int>(std::floor(x_pos / chunk_sz)) * (int)chunk_sz + (int)chunk_sz * chunks_drawn;

        int start_z = static_cast<int>(std::floor(z_pos / chunk_sz)) * (int)chunk_sz - (int)chunk_sz * chunks_drawn;
        int end_z   = static_cast<int>(std::floor(z_pos / chunk_sz)) * (int)chunk_sz + (int)chunk_sz * chunks_drawn;

        for (int i = start_x; i < end_x; i += (int)chunk_sz) {
            for (int j = start_z; j < end_z; j += (int)chunk_sz) {
                int cx = get_wrapped_chunk_idx((float)i, chunk_sz, CHUNKS_SIZE);
                int cz = get_wrapped_chunk_idx((float)j, chunk_sz, CHUNKS_SIZE);

                bool is_permanent = chunks[cz][cx]->permanent;

                if (is_permanent && !chunks[cz][cx]->loaded) {
                    if (!chunks[cz][cx]->loaded) {
                        debug_set_color(1.0f, 0.0f, 1.0f);
                    } else {
                        debug_set_color(0.0f, 0.0f, 1.0f);
                    }
                    Vec3 center_start = {(float)i + (chunk_sz * 0.5f), 0.0f, (float)j + (chunk_sz * 0.5f)};
                    Vec3 center_end   = {(float)i + (chunk_sz * 0.5f), 1000.0f, (float)j + (chunk_sz * 0.5f)};
                    debug_draw_cylinder(center_start, center_end, 1.0f);
                } else {
                    debug_set_color(1.0f, 0.0f, 0.0f);
                    Vec3 start = {(float)i, 0.0f, (float)j};
                    Vec3 end   = {(float)i, 1000.0f, (float)j};
                    debug_draw_cylinder(start, end, 0.5f);
                }
            }
        }
    }

    if (debug.mode != 3) {
        debug_set_color(0.0f, 1.0f, 0.0f);

        constexpr int SUBS_PER_CHUNK = CHUNK_SIZE / OBB_SUBCHUNK_FRACTION;
        int chunks_drawn = 2;

        int center_cx = (int)floorf(x_pos / (float)CHUNK_SIZE);
        int center_cz = (int)floorf(z_pos / (float)CHUNK_SIZE);

        auto draw_edge = [](Vec3 s, Vec3 e) {
            debug_draw_cylinder(s, e, debug.obb_rendered_thickness);
        };

        for (int cz = center_cz - chunks_drawn; cz <= center_cz + chunks_drawn; cz++) {
            for (int cx = center_cx - chunks_drawn; cx <= center_cx + chunks_drawn; cx++) {
                if (cx < 0 || cz < 0 || cx >= CHUNKS_SIZE || cz >= CHUNKS_SIZE) continue;
                chunk* target = chunks[cz][cx];
                if (target == NULL) continue;

                for (int sub_z = 0; sub_z < SUBS_PER_CHUNK; sub_z++) {
                    for (int sub_x = 0; sub_x < SUBS_PER_CHUNK; sub_x++) {
                        obb_subchunk& sub = target->obb_subchunks[sub_z][sub_x];

                        for (auto& b : sub.collision_boxes) {
                            float mid_x = (b.sx + b.ex) * 0.5f;
                            float mid_y = (b.sy + b.ey) * 0.5f;
                            float mid_z = (b.sz + b.ez) * 0.5f;

                            float hx = (b.ex - b.sx) * 0.5f;
                            float hy = (b.ey - b.sy) * 0.5f;
                            float hz = (b.ez - b.sz) * 0.5f;

                            float sx = sinf(b.rx), cx_f = cosf(b.rx);
                            float sy = sinf(b.ry), cy = cosf(b.ry);
                            float sz = sinf(b.rz), cz_f = cosf(b.rz);

                            float vx[8] = {-hx,  hx,  hx, -hx, -hx,  hx,  hx, -hx};
                            float vy[8] = {-hy, -hy,  hy,  hy, -hy, -hy,  hy,  hy};
                            float vz[8] = { hz,  hz,  hz,  hz, -hz, -hz, -hz, -hz};

                            Vec3 v[8];
                            for (int v_idx = 0; v_idx < 8; v_idx++) {
                                float x = vx[v_idx];
                                float y = vy[v_idx];
                                float z = vz[v_idx];

                                float x1 = x * cy + z * sy;
                                float z1 = -x * sy + z * cy;
                                x = x1; z = z1;

                                float y1 = y * cx_f - z * sx;
                                float z2 = y * sx + z * cx_f;
                                y = y1; z = z2;

                                float x2 = x * cz_f - y * sz;
                                float y2 = x * sz + y * cz_f;
                                x = x2; y = y2;

                                v[v_idx].x = x + mid_x;
                                v[v_idx].y = y + mid_y;
                                v[v_idx].z = z + mid_z;
                            }

                            draw_edge(v[0], v[1]); draw_edge(v[1], v[5]);
                            draw_edge(v[5], v[4]); draw_edge(v[4], v[0]);

                            draw_edge(v[3], v[2]); draw_edge(v[2], v[6]);
                            draw_edge(v[6], v[7]); draw_edge(v[7], v[3]);

                            draw_edge(v[0], v[3]); draw_edge(v[1], v[2]);
                            draw_edge(v[5], v[6]); draw_edge(v[4], v[7]);
                        }
                    }
                }
            }
        }
    }

    int ridx = carb.render_idx;
    int car_count = std::min((int)cars.size(), (int)carb.cars[ridx].size());

    for (int meh = 0; meh < car_count; meh++) {
        const cardata& car = cars[meh];
        const carrenderdata& rdata = carb.cars[ridx][meh];

        draw_car_wheels_debug(car, rdata);

        // --- joints ---
        for (int ii = 0; ii < car.joints_count; ii++) {
            float r, g, b;
            const int group = rdata.joints_extra[ii].group;
            if (debug.hide_group[group]) continue;

            if      (group == 0) { r = 0.0f; g = 0.0f; b = 0.4f; }
            else if (group == 1) { r = 0.8f; g = 0.7f; b = 0.0f; }
            else if (group == 2) { r = 0.3f; g = 0.0f; b = 0.3f; }
            else if (group == 3) { r = 0.0f; g = 1.0f; b = 1.0f; }
            else if (group == 4) { r = 0.0f; g = 1.0f; b = 0.0f; }
            else if (group == 5) { r = 1.0f; g = 0.3f; b = 0.3f; }
            else                 { r = 1.0f; g = 1.0f; b = 1.0f; }

            if (ii > car.active_joints_count) { r = 1.0f; g = 0.0f; b = 0.0f; }

            debug_data.push_back({DEBUG_COLOR, {r, g, b}});
            if (debug.enable_motion_amp) {
                draw_car_debug_line_amp(car, rdata, ii, debug.motion_amp);
            } else {
                draw_car_debug_line(rdata, ii);
            }
        }

        if (debug.mode != 3) {
            debug_set_color(1.0f, 0.0f, 0.0f);
            float dx = rdata.pos_x - car.oldx;
            float dy = rdata.pos_y - car.oldy;
            float dz = rdata.pos_z - car.oldz;

            float distance = sqrtf(dx * dx + dy * dy + dz * dz);

            float target_x = rdata.pos_x;
            float target_y = rdata.pos_y;
            float target_z = rdata.pos_z;
            float line_length = 20.0f;

            if (distance > 0.0001f) {
                target_x += (dx / distance) * line_length;
                target_y += (dy / distance) * line_length;
                target_z += (dz / distance) * line_length;
            }

            debug_draw_line({rdata.pos_x, rdata.pos_y, rdata.pos_z},
                            {target_x, target_y, target_z},
                            0.05f);

            // --- collision faces ---
            for (int ii = 0; ii < car.col_faces_count; ii++) {
                const face& f = car.col_faces[ii];
                debug_data.push_back({DEBUG_COLOR, {0.2f, 0.8f, 0.2f}});

                const Vec3& v0 = rdata.points[f.vertices[0]];
                const Vec3& v1 = rdata.points[f.vertices[1]];
                const Vec3& v2 = rdata.points[f.vertices[2]];
                debug_data.push_back({DEBUG_MESH, {
                    v0.x, v0.y, v0.z,
                    v1.x, v1.y, v1.z,
                    v2.x, v2.y, v2.z
                }});
            }

            debug_data.push_back({DEBUG_SPHERE, {
                rdata.pos_x,
                rdata.pos_y,
                rdata.pos_z,
                0.07f
            }});
        }

        // --- tetrahedra (debug.mode == 4) ---
        if (debug.mode == 4) {
            debug_data.push_back({DEBUG_COLOR, {0.8f, 0.3f, 0.3f}});
            for (int t = 0; t < car.tetrahedra_count; t++) {
                const tetrahedron& tet = car.tetrahedra[t];
                const Vec3& A = rdata.points[tet.idx[0]];
                const Vec3& B = rdata.points[tet.idx[1]];
                const Vec3& C = rdata.points[tet.idx[2]];
                const Vec3& D = rdata.points[tet.idx[3]];

                debug_data.push_back({DEBUG_MESH, {B.x, B.y, B.z, C.x, C.y, C.z, D.x, D.y, D.z}});
                debug_data.push_back({DEBUG_MESH, {A.x, A.y, A.z, C.x, C.y, C.z, D.x, D.y, D.z}});
                debug_data.push_back({DEBUG_MESH, {A.x, A.y, A.z, B.x, B.y, B.z, D.x, D.y, D.z}});
                debug_data.push_back({DEBUG_MESH, {A.x, A.y, A.z, B.x, B.y, B.z, C.x, C.y, C.z}});
            }
        }
    }
}