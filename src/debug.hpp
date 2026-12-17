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
inline float debug_joint_force(const cardata& car, int joint_index) {
    if (joint_index >= car.active_joints_count) return 0.0f;

    const joint_core& joint = car.joints_core[joint_index];
    const joint_extra& extra = car.joints_extra[joint_index];
    if (joint.p1 >= car.points_count || joint.p2 >= car.points_count) return 0.0f;

    const point& a = car.points[joint.p1];
    const point& b = car.points[joint.p2];
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float dz = b.z - a.z;
    const float distance = sqrtf(dx * dx + dy * dy + dz * dz);
    if (distance < 1e-6f) return 0.0f;
    if (extra.attribute == ATTRIBUTE_ICJ &&
        !(distance < joint.rest_len - joint.rest_len * extra.elastic_margin)) {
        return 0.0f;
    }

    const float relative_velocity =
        ((b.vx - a.vx) * dx + (b.vy - a.vy) * dy + (b.vz - a.vz) * dz) / distance;
    const float spring_force = joint.stiffness * (distance - joint.rest_len) * 20000.0f;
    const float damping_force = joint.damping * 300.0f * relative_velocity;
    const float force_limit = fabsf(car.force_clamp);
    const float force = fmaxf(-force_limit, fminf(spring_force + damping_force, force_limit));
    return fabsf(force);
}
inline float debug_joint_value(const cardata& car, int joint_index) {
    const float force = debug_joint_force(car, joint_index);
    if (debug.mode != DEBUG_JOINT_FORCE_PER_STIFFNESS) return force;

    const float stiffness = fabsf(car.joints_core[joint_index].stiffness);
    return stiffness > 0.0f ? force / stiffness : 0.0f;
}
inline void draw_force_debug_joints() {
    float max_value = 0.0f;
    for (const cardata& car : cars) {
        for (int joint_index = 0; joint_index < car.active_joints_count; joint_index++) {
            if (debug.hide_group[car.joints_extra[joint_index].group]){continue;}
            max_value = fmaxf(max_value, debug_joint_value(car, joint_index));
        }
    }

    for (const cardata& car : cars) {
        for (int joint_index = 0; joint_index < car.joints_count; joint_index++) {
            const joint_core& joint = car.joints_core[joint_index];
            const joint_extra& joint_e = car.joints_extra[joint_index];
            if (joint.p1 >= car.points_count || joint.p2 >= car.points_count || debug.hide_group[joint_e.group]) continue;

            const float value = debug_joint_value(car, joint_index);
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
                {car.points[joint.p1].x, car.points[joint.p1].y, car.points[joint.p1].z},
                {car.points[joint.p2].x, car.points[joint.p2].y, car.points[joint.p2].z},
                debug.joint_rendered_thickness
            );
        }
    }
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
inline void draw_car_wheels_debug(const cardata& car) {
    for (int i = 0; i < car.wheels_count; i++) {
        const wheel& w = car.wheels[i];
        if (w.p1 < 0 || w.p1 >= car.points_count ||
            w.p2 < 0 || w.p2 >= car.points_count) continue;

        // 1. VÁLEC CELÉ PNEUMATIKY (podél osy p1 -> p2 o šířce w.width a poloměru w.radius)
        Vec3 halfWidthVec = {
            w.axleDir.x * (w.width * 0.5f),
            w.axleDir.y * (w.width * 0.5f),
            w.axleDir.z * (w.width * 0.5f)
        };
        Vec3 side1 = {w.hubCenter.x - halfWidthVec.x, w.hubCenter.y - halfWidthVec.y, w.hubCenter.z - halfWidthVec.z};
        Vec3 side2 = {w.hubCenter.x + halfWidthVec.x, w.hubCenter.y + halfWidthVec.y, w.hubCenter.z + halfWidthVec.z};

        if (w.onRim) {
            debug_set_color(1.0f, 0.4f, 0.0f); // oranžová = proražená guma / jede po ráfku
        } else {
            debug_set_color(0.25f, 0.25f, 0.28f); // tmavě šedá pneumatika
        }
        debug_draw_cylinder(side1, side2, w.radius);

        // Vnitřní kovový ráfek (o malinko širší, ať nebliká Z-fighting s gumou)
        Vec3 rimSide1 = {w.hubCenter.x - halfWidthVec.x * 1.02f, w.hubCenter.y - halfWidthVec.y * 1.02f, w.hubCenter.z - halfWidthVec.z * 1.02f};
        Vec3 rimSide2 = {w.hubCenter.x + halfWidthVec.x * 1.02f, w.hubCenter.y + halfWidthVec.y * 1.02f, w.hubCenter.z + halfWidthVec.z * 1.02f};
        debug_set_color(0.75f, 0.75f, 0.8f);
        debug_draw_cylinder(rimSide1, rimSide2, w.rimRadius);

        // 2. SMĚR DOPŘEDU (modrá šipka/čára pro kontrolu orientace p1, p2, pTop)
        Vec3 fwdEnd = {
            w.hubCenter.x + w.forwardDir.x * (w.radius * 1.3f),
            w.hubCenter.y + w.forwardDir.y * (w.radius * 1.3f),
            w.hubCenter.z + w.forwardDir.z * (w.radius * 1.3f)
        };
        debug_set_color(0.1f, 0.5f, 1.0f);
        debug_draw_line(w.hubCenter, fwdEnd, 0.04f);

        // 3. RAYCAST PAPRSKY VE VĚJÍŘI
        int count = (w.rayCount < wheel::MAX_RAYS) ? w.rayCount : wheel::MAX_RAYS;
        for (int r = 0; r < count; r++) {
            const TireRayHit& hit = w.rayHits[r];

            if (hit.hit) {
                // Zásah: červená čára od středu po bod dotyku + červená kulička v bodě kontaktu
                debug_set_color(1.0f, 0.1f, 0.1f);
                debug_draw_line(w.hubCenter, hit.contactPoint, 0.03f);
                debug_draw_sphere(hit.contactPoint, 0.035f);

                // Normála povrchu v bodě dotyku (žlutá)
                Vec3 normEnd = {
                    hit.contactPoint.x + hit.normal.x * 0.25f,
                    hit.contactPoint.y + hit.normal.y * 0.25f,
                    hit.contactPoint.z + hit.normal.z * 0.25f
                };
                debug_set_color(1.0f, 1.0f, 0.0f);
                debug_draw_line(hit.contactPoint, normEnd, 0.02f);
            } else {
                // Bez zásahu: zelená čára na plný poloměr kola
                Vec3 rayEnd = {
                    w.hubCenter.x + hit.rayDir.x * w.radius,
                    w.hubCenter.y + hit.rayDir.y * w.radius,
                    w.hubCenter.z + hit.rayDir.z * w.radius
                };
                debug_set_color(0.1f, 0.9f, 0.2f);
                debug_draw_line(w.hubCenter, rayEnd, 0.02f);
            }
        }
    }
}
inline void draw_car_debug_line(int meh,int ii){
    cardata& c=cars[meh];
    joint_core& j=c.joints_core[ii];
    debug_data.push_back({DEBUG_LINE, {
        c.points[j.p1].x,
        c.points[j.p1].y,
        c.points[j.p1].z,
        c.points[j.p2].x,
        c.points[j.p2].y,
        c.points[j.p2].z,
        debug.joint_rendered_thickness
    }});
}
inline void draw_car_debug_line_amp(int meh,int ii, float amp){
    cardata& c=cars[meh];
    joint_core& j=c.joints_core[ii];
    debug_data.push_back({DEBUG_LINE, {
        c.points[j.p1].x+((c.points[j.p1].x-c.debug_last_poses[j.p1].x)*amp),
        c.points[j.p1].y+((c.points[j.p1].y-c.debug_last_poses[j.p1].y)*amp),
        c.points[j.p1].z+((c.points[j.p1].z-c.debug_last_poses[j.p1].z)*amp),
        c.points[j.p2].x+((c.points[j.p2].x-c.debug_last_poses[j.p2].x)*amp),
        c.points[j.p2].y+((c.points[j.p2].y-c.debug_last_poses[j.p2].y)*amp),
        c.points[j.p2].z+((c.points[j.p2].z-c.debug_last_poses[j.p2].z)*amp),
        debug.joint_rendered_thickness
    }});
}
inline void draw_car_debug() {
    if (debug.mode== 0) return;
    if (debug.mode== DEBUG_JOINT_FORCE || debug.mode== DEBUG_JOINT_FORCE_PER_STIFFNESS) {
        draw_force_debug_joints();
        return;
    }
    if (debug.mode== 6){
        debug_draw_road_mesh();
    }
    for (auto& chal:chaloupky){
        debug_data.push_back({DEBUG_COLOR, {0.8f,0.8f,0.2f}});
        // debug_data.push_back({DEBUG_SPHERE, {chal.y, 50.0f, chal.x, 50.0f}});
        debug_draw_cylinder({chal.y, 0.0f, chal.x}, {chal.y, 2000.0f, chal.x}, 20.0f);
    }
    for (auto& chal:major_road_points){
        debug_data.push_back({DEBUG_COLOR, {0.2f,0.2f,1.0f}});
        // debug_data.push_back({DEBUG_SPHERE, {chal.y, 50.0f, chal.x, 50.0f}});
        debug_draw_cylinder({chal.y, 0.0f, chal.x}, {chal.y, 3000.0f, chal.x}, 15.0f);
    }
    if (debug.mode==5){
        debug_set_color(1.0f, 0.0f, 0.0f);
int chunks_drawn = 10;
float chunk_sz = CHUNK_SIZE; // Nebo CHUNK_SIZE

// Vypočítáme hranice vykreslování kolem hráče
int start_x = static_cast<int>(std::floor(x_pos / chunk_sz)) * (int)chunk_sz - (int)chunk_sz * chunks_drawn;
int end_x   = static_cast<int>(std::floor(x_pos / chunk_sz)) * (int)chunk_sz + (int)chunk_sz * chunks_drawn;

int start_z = static_cast<int>(std::floor(z_pos / chunk_sz)) * (int)chunk_sz - (int)chunk_sz * chunks_drawn;
int end_z   = static_cast<int>(std::floor(z_pos / chunk_sz)) * (int)chunk_sz + (int)chunk_sz * chunks_drawn;

for (int i = start_x; i < end_x; i += (int)chunk_sz) {
    for (int j = start_z; j < end_z; j += (int)chunk_sz) {

        // 1. Převod světových souřadnic (i, j) na indexy v mřížce (cx, cz)
        int cx = get_wrapped_chunk_idx((float)i, chunk_sz, CHUNKS_SIZE);
        int cz = get_wrapped_chunk_idx((float)j, chunk_sz, CHUNKS_SIZE);

        // 2. Kontrola, zda je chunk načtený a permanentní
        bool is_permanent = false;
        if (chunks[cz][cx]->permanent) {
            is_permanent = true;
        }

        if (is_permanent && !chunks[cz][cx]->loaded) {
            // MODRÝ VÁLEC UPROSTŘED PERMANENTNÍHO CHUNKU
            if (chunks[cz][cx]->loaded==false){
                debug_set_color(1.0f, 0.0f, 1.0f); // Modrá barva
            } else {
                debug_set_color(0.0f, 0.0f, 1.0f); // Modrá barva
            }
            
            Vec3 center_start = {(float)i + (chunk_sz * 0.5f), 0.0f, (float)j + (chunk_sz * 0.5f)};
            Vec3 center_end   = {(float)i + (chunk_sz * 0.5f), 1000.0f, (float)j + (chunk_sz * 0.5f)};
            
            debug_draw_cylinder(center_start, center_end, 1.0f); // Trochu tlustší válec pro zvýraznění
        } else {
            // ČERVENÝ VÁLEC NA ROHU BĚŽNÉHO CHUNKU
            debug_set_color(1.0f, 0.0f, 0.0f); // Červená barva
            
            Vec3 start = {(float)i, 0.0f, (float)j};
            Vec3 end   = {(float)i, 1000.0f, (float)j};
            
            debug_draw_cylinder(start, end, 0.5f);
        }
    }
}
    }
    if (debug.mode!=3){
        // Nastavíme barvu pro kolizní boxy
        debug_set_color(0.0f, 1.0f, 0.0f);

        constexpr int SUBS_PER_CHUNK = CHUNK_SIZE / OBB_SUBCHUNK_FRACTION;
        int chunks_drawn = 2; // Rozsah chunků kolem hráče

        int center_cx = (int)floorf(x_pos / (float)CHUNK_SIZE);
        int center_cz = (int)floorf(z_pos / (float)CHUNK_SIZE);

        auto draw_edge = [](Vec3 s, Vec3 e) {
            debug_draw_cylinder(s, e, 0.05f);
        };

        for (int cz = center_cz - chunks_drawn; cz <= center_cz + chunks_drawn; cz++) {
            for (int cx = center_cx - chunks_drawn; cx <= center_cx + chunks_drawn; cx++) {
                if (cx < 0 || cz < 0 || cx >= CHUNKS_SIZE || cz >= CHUNKS_SIZE) continue;
                chunk* target = chunks[cz][cx];
                if (target == NULL) continue;

                for (int sub_z = 0; sub_z < SUBS_PER_CHUNK; sub_z++) {
                    for (int sub_x = 0; sub_x < SUBS_PER_CHUNK; sub_x++) {
                        obb_subchunk& sub = target->obb_subchunks[sub_z][sub_x];

                        for (auto& b:sub.collision_boxes) {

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

                                // 1. Rotace Y
                                float x1 = x * cy + z * sy;
                                float z1 = -x * sy + z * cy;
                                x = x1; z = z1;

                                // 2. Rotace X
                                float y1 = y * cx_f - z * sx;
                                float z2 = y * sx + z * cx_f;
                                y = y1; z = z2;

                                // 3. Rotace Z
                                float x2 = x * cz_f - y * sz;
                                float y2 = x * sz + y * cz_f;
                                x = x2; y = y2;

                                v[v_idx].x = x + mid_x;
                                v[v_idx].y = y + mid_y;
                                v[v_idx].z = z + mid_z;
                            }

                            // Spodní podstava
                            draw_edge(v[0], v[1]); draw_edge(v[1], v[5]);
                            draw_edge(v[5], v[4]); draw_edge(v[4], v[0]);

                            // Horní podstava
                            draw_edge(v[3], v[2]); draw_edge(v[2], v[6]);
                            draw_edge(v[6], v[7]); draw_edge(v[7], v[3]);

                            // Svislé stojny
                            draw_edge(v[0], v[3]); draw_edge(v[1], v[2]);
                            draw_edge(v[5], v[6]); draw_edge(v[4], v[7]);
                        }
                    }
                }
            }
        }
    }
    for (int meh = 0; meh < (int)cars.size(); meh++) {
        draw_car_wheels_debug(cars[meh]);
        // --- joints ---
        for (int ii = 0; ii < cars[meh].joints_count; ii++) {
            float r,g,b;
            if (debug.hide_group[cars[meh].joints_extra[ii].group]){continue;}
            if      (cars[meh].joints_extra[ii].group==0){r=0.0f;g=0.0f;b=0.4f;}
            else if (cars[meh].joints_extra[ii].group==1){r=0.8f;g=0.7f;b=0.0f;}
            else if (cars[meh].joints_extra[ii].group==2){r=0.3f;g=0.0f;b=0.3f;}
            else if (cars[meh].joints_extra[ii].group==3){r=0.0f;g=1.0f;b=1.0f;}
            else if (cars[meh].joints_extra[ii].group==4){r=0.0f;g=1.0f;b=0.0f;}
            else if (cars[meh].joints_extra[ii].group==5){r=1.0f;g=0.3f;b=0.3f;}
            else                                   {r=1.0f;g=1.0f;b=1.0f;}
            // if (cars[meh].joints[ii].clamped){r=1.0f;g=1.0f;b=1.0f;}
            if (ii>cars[meh].active_joints_count){r=1.0f;g=0.0f;b=0.0f;}

            debug_data.push_back({DEBUG_COLOR, {r,g,b}});
            if (debug.enable_motion_amp){
                draw_car_debug_line_amp(meh,ii, debug.motion_amp);
            } else {
                draw_car_debug_line(meh,ii);
            }

        }

        if (debug.mode!= 3) {
            debug_set_color(1.0f, 0.0f, 0.0f);
            // 1. Spočítáme surový vektor pohybu (rozdíl pozic)
            float dx = cars[meh].pos_x - cars[meh].oldx;
            float dy = cars[meh].pos_y - cars[meh].oldy;
            float dz = cars[meh].pos_z - cars[meh].oldz;

            // 2. Spočítáme délku tohoto vektoru (vzdálenost, kterou auto urazilo)
            float distance = sqrtf(dx*dx + dy*dy + dz*dz);

            // Výchozí koncové body (pokud auto úplně stojí, čára ukáže aspoň kousek dopředu)
            float target_x = cars[meh].pos_x;
            float target_y = cars[meh].pos_y;
            float target_z = cars[meh].pos_z;

            // Fixní délka debug čáry ve světě (např. 4 metry / jednotky)
            float line_length = 20.0f; 

            // 3. Pokud se auto hýbe, normalizujeme vektor a protáhneme ho o line_length
            if (distance > 0.0001f) {
                target_x += (dx / distance) * line_length;
                target_y += (dy / distance) * line_length;
                target_z += (dz / distance) * line_length;
            } else {
                // Nouzovka: Pokud auto absolutně stojí, můžeme čáru vykreslit 
                // ve směru, kam auto kouká (pokud máš uložený forward vektor),
                // nebo ji nechat nulovou. Nechme ji nulovou, ať je jasné, že stojí.
            }

            // 4. Poslat do debug dat
            debug_draw_line({cars[meh].pos_x, cars[meh].pos_y, cars[meh].pos_z},
                            {target_x, target_y, target_z},
                            0.05f);
            // --- collision faces ---
            for (int ii = 0; ii < cars[meh].col_faces_count; ii++) {
                face& f = cars[meh].col_faces[ii];
                bool collided = std::find(cars_collided_faces[meh].begin(),
                                          cars_collided_faces[meh].end(), ii)
                                != cars_collided_faces[meh].end();
                if (collided) debug_data.push_back({DEBUG_COLOR, {0.8f,0.2f,0.2f}});
                else          debug_data.push_back({DEBUG_COLOR, {0.2f,0.8f,0.2f}});

                point& v0 = cars[meh].points[f.vertices[0]];
                point& v1 = cars[meh].points[f.vertices[1]];
                point& v2 = cars[meh].points[f.vertices[2]];
                debug_data.push_back({DEBUG_MESH, {
                    v0.x,v0.y,v0.z,
                    v1.x,v1.y,v1.z,
                    v2.x,v2.y,v2.z
                }});
            }

            // --- volume spheres ---
            debug_data.push_back({DEBUG_COLOR, {0.1f,0.2f,1.0f}});
            for (int prd = 0; prd < cars[meh].volumes_count; prd++) {
                debug_data.push_back({DEBUG_SPHERE, {
                    cars[meh].volume_poses[prd].x,
                    cars[meh].volume_poses[prd].y,
                    cars[meh].volume_poses[prd].z,
                    0.07f
                }});
            }
        }

        // --- tetrahedra (debug.mode==4) ---
        if (debug.mode== 4) {
            debug_data.push_back({DEBUG_COLOR, {0.8f,0.3f,0.3f}});
            for (int t = 0; t < cars[meh].tetrahedra_count; t++) {
                tetrahedron& tet = cars[meh].tetrahedra[t];
                Vec3 A = {cars[meh].points[tet.idx[0]].x, cars[meh].points[tet.idx[0]].y, cars[meh].points[tet.idx[0]].z};
                Vec3 B = {cars[meh].points[tet.idx[1]].x, cars[meh].points[tet.idx[1]].y, cars[meh].points[tet.idx[1]].z};
                Vec3 C = {cars[meh].points[tet.idx[2]].x, cars[meh].points[tet.idx[2]].y, cars[meh].points[tet.idx[2]].z};
                Vec3 D = {cars[meh].points[tet.idx[3]].x, cars[meh].points[tet.idx[3]].y, cars[meh].points[tet.idx[3]].z};
                // 4 faces of the tetrahedron
                debug_data.push_back({DEBUG_MESH, {B.x,B.y,B.z, C.x,C.y,C.z, D.x,D.y,D.z}});
                debug_data.push_back({DEBUG_MESH, {A.x,A.y,A.z, C.x,C.y,C.z, D.x,D.y,D.z}});
                debug_data.push_back({DEBUG_MESH, {A.x,A.y,A.z, B.x,B.y,B.z, D.x,D.y,D.z}});
                debug_data.push_back({DEBUG_MESH, {A.x,A.y,A.z, B.x,B.y,B.z, C.x,C.y,C.z}});
            }
        }

    }
}
