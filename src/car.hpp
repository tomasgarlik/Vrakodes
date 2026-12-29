#ifndef INCLUDES
#define INCLUDES
#include <SDL_opengl.h>
#include <SDL_video.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits>
#include <vector>
#include <cstdio>
#include <cstring>
#include <SDL.h>
#include <time.h>
#include <math.h>
#include <SDL.h>
#include <SDL_ttf.h>
#include <OpenGL/gl.h>
#include "constants.h"
#include "general_functions.hpp"
#include "types.hpp"
#include "global_vars.hpp"
#endif
float get_car_rotation_y(cardata& car, int car_ind) {
    // 1. Získáme pozice kol
    Vec3 &pLF = carb.cars[carb.render_idx][car_ind].points[car.wheel_LF];
    Vec3 &pRF = carb.cars[carb.render_idx][car_ind].points[car.wheel_RF];
    Vec3 &pLB = carb.cars[carb.render_idx][car_ind].points[car.wheel_LB];
    Vec3 &pRB = carb.cars[carb.render_idx][car_ind].points[car.wheel_RB];

    // 2. Spočítáme střed přední nápravy (Front Center)
    float frontX = (pLF.x + pRF.x) * 0.5f;
    float frontZ = (pLF.z + pRF.z) * 0.5f;

    // 3. Spočítáme střed zadní nápravy (Back Center)
    float backX = (pLB.x + pRB.x) * 0.5f;
    float backZ = (pLB.z + pRB.z) * 0.5f;

    // 4. Vektor směru od zadku k předku
    float dirX = frontX - backX;
    float dirZ = frontZ - backZ;

    // 5. Výpočet úhlu v radiánech
    // atan2f(x, z) vrátí úhel od osy Z. 
    // Pokud chceš úhel od osy X, prohoď parametry na atan2f(z, x).
    float angle = atan2f(dirX, dirZ);

    return angle; // Výsledek v radiánech (-PI až PI)
}
void group_icj_joints(cardata& c) {
    int icj_idx = 0;

    for (int i = 0; i < c.active_joints_count; i++) {
        if (c.joints_extra[i].attribute == ATTRIBUTE_ICJ) {
            if (i != icj_idx) {
                joint_core tempc = c.joints_core[i];
                joint_extra tempe = c.joints_extra[i];
                for (int k = i; k > icj_idx; k--) {
                    c.joints_core[k] = c.joints_core[k - 1];
                    c.joints_extra[k] = c.joints_extra[k - 1];
                }
                c.joints_core[icj_idx] = tempc;
                c.joints_extra[icj_idx] = tempe;
            }
            icj_idx++;
        }
    }

    c.icj_count = icj_idx;
}
struct CarAngles {
    float yaw;
    float pitch;
    float roll;
};

inline Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return { a.x - b.x, a.y - b.y, a.z - b.z };
}

inline Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline Vec3 vec3_normalize(Vec3 v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len > 0.0001f) {
        return { v.x / len, v.y / len, v.z / len };
    }
    return { 0.0f, 0.0f, 0.0f };
}

inline float wrap_angle_deg(float angle) {
    while (angle < -180.0f) angle += 360.0f;
    while (angle >  180.0f) angle -= 360.0f;
    return angle;
}

// Exponenciální dolní propust (odfiltruje vysokofrekvenční otřesy)
inline float smooth_angle_deg(float current, float target, float cutoff_hz, float dt) {
    float alpha = 1.0f - expf(-cutoff_hz * dt);
    float diff = wrap_angle_deg(target - current);
    return current + diff * alpha;
}
struct CarPose {
    Vec3 right;
    Vec3 up;
    Vec3 fwd;
    CarAngles angles;
};

CarPose get_car_pose(cardata& car, int car_index) {
    Vec3 &pLF = carb.cars[carb.render_idx][car_index].points[car.wheel_LF];
    Vec3 &pRF = carb.cars[carb.render_idx][car_index].points[car.wheel_RF];
    Vec3 &pLB = carb.cars[carb.render_idx][car_index].points[car.wheel_LB];
    Vec3 &pRB = carb.cars[carb.render_idx][car_index].points[car.wheel_RB];
    Vec3 &pUp = carb.cars[carb.render_idx][car_index].points[car.up_point];

    Vec3 front  = { (pLF.x + pRF.x) * 0.5f, (pLF.y + pRF.y) * 0.5f, (pLF.z + pRF.z) * 0.5f };
    Vec3 back   = { (pLB.x + pRB.x) * 0.5f, (pLB.y + pRB.y) * 0.5f, (pLB.z + pRB.z) * 0.5f };
    Vec3 center = { (front.x + back.x) * 0.5f, (front.y + back.y) * 0.5f, (front.z + back.z) * 0.5f };
    Vec3 rawUp  = { pUp.x - center.x, pUp.y - center.y, pUp.z - center.z };

    // 1. Ortogonální báze auta (right míří skutečně doprava)
    Vec3 fwd   = vec3_normalize(vec3_sub(front, back));
    Vec3 right = vec3_normalize(vec3_cross(rawUp, fwd));
    Vec3 up    = vec3_cross(fwd, right);

    CarPose pose;
    pose.right = right;
    pose.up    = up;
    pose.fwd   = fwd;

    // 2. Úhly pro OpenGL
    pose.angles.yaw   = -get_car_rotation_y(car,car_index) * RAD_DEG - 270.0f;
    pose.angles.pitch =  atan2f(fwd.y, sqrtf(fwd.x * fwd.x + fwd.z * fwd.z)) * RAD_DEG;
    pose.angles.roll  =  atan2f(right.y, up.y) * RAD_DEG; // Bez mínusu -> naklání se s autem

    return pose;
}
inline Vec3 vec3_lerp(Vec3 a, Vec3 b, float t) {
    return {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t
    };
}

// Místo float smooth_x_rot, smooth_y_rot, smooth_z_rot si drž stav:
// Vec3 smooth_fwd = {0, 0, 1};
// Vec3 smooth_up  = {0, 1, 0};

void update_first_person_camera(
    float fps,
    Vec3& smooth_fwd, Vec3& smooth_up,
    float& x_rot, float& y_rot, float& z_rot,
    float& x_pos, float& y_pos, float& z_pos
) {
    float dt = 1.0f / fmaxf(fps, 1.0f);
    if (dt < 0.001f) dt = 0.001f;
    if (dt > 0.05f)  dt = 0.05f;
    cardata& car=cars[driving_car];
    CarPose pose = get_car_pose(car,driving_car);

    float cutoff_hz = 10.0f; // vyšší hodnota = ostřejší reakce
    float alpha = 1.0f - expf(-cutoff_hz * dt);

    // 1. Filtrace přímo v 3D prostoru (žádné skoky o 180°)
    smooth_fwd = vec3_normalize(vec3_lerp(smooth_fwd, pose.fwd, alpha));
    smooth_up  = vec3_normalize(vec3_lerp(smooth_up,  pose.up,  alpha));

    // Re-ortogonalizace, aby vektory zůstaly přesně kolmé
    Vec3 smooth_right = vec3_normalize(vec3_cross(smooth_up, smooth_fwd));
    smooth_up = vec3_cross(smooth_fwd, smooth_right);

    // 2. Extrakce Eulerových úhlů až ze společné vyfiltrované báze
    float horiz = sqrtf(smooth_fwd.x * smooth_fwd.x + smooth_fwd.z * smooth_fwd.z);
    x_rot = -atan2f(smooth_fwd.x, smooth_fwd.z) * RAD_DEG - 270.0f;
    y_rot =  atan2f(smooth_fwd.y, horiz) * RAD_DEG;
    z_rot =  atan2f(smooth_right.y, smooth_up.y) * RAD_DEG;

    // 3. Cílová ideální pozice hlavy v autě
    float side_offset    =  car.vcab.x;
    float up_offset      =  car.vcab.y;
    float forward_offset = -car.vcab.z;

    Vec3 target_pos = {
        carb.cars[carb.render_idx][driving_car].pos_x + pose.right.x * side_offset + pose.up.x * up_offset + pose.fwd.x * forward_offset,
        carb.cars[carb.render_idx][driving_car].pos_y + pose.right.y * side_offset + pose.up.y * up_offset + pose.fwd.y * forward_offset,
        carb.cars[carb.render_idx][driving_car].pos_z + pose.right.z * side_offset + pose.up.z * up_offset + pose.fwd.z * forward_offset
    };

    // 4. Stav kamery (setrvačnost buzená vyfiltrovaným zrychlením)
    static Vec3 prev_target     = { 0.0f, 0.0f, 0.0f };
    static Vec3 smooth_vel      = { 0.0f, 0.0f, 0.0f };
    static Vec3 prev_smooth_vel = { 0.0f, 0.0f, 0.0f };
    static Vec3 smooth_accel    = { 0.0f, 0.0f, 0.0f };
    static Vec3 cam_offset      = { 0.0f, 0.0f, 0.0f };
    static Vec3 cam_offset_vel  = { 0.0f, 0.0f, 0.0f };
    static const cardata* prev_car = nullptr;
    static bool cam_initialized = false;
    static bool vel_initialized = false;

    // --- Ladicí parametry (tvrdší a klidnější) ---
    const float limit            = 0.2f;   // Maximální posun od hlavy (20 cm)
    const float base_k           = 85.0f;  // Tvrdší pružina (bylo 40.0f)
    const float damping_ratio    = 1.0f;   // 1.0 = kritické tlumení (bez dokmitávání)
    const float barrier_strength = 0.18f;  // Síla exponenciálního tuhnutí před 0.2f
    const float vel_cutoff       = 10.0f;  // Filtrace rychlosti (nižší = míň chvění)
    const float accel_cutoff     = 12.0f;  // Filtrace zrychlení (hladí rázy i nesoulad FPS)
    const float max_accel        = 250.0f; // Strop proti špičkám (~25 G)
    const float max_sub_dt       = 0.001f; // Krok integrace (1 ms)

    float dx_jump = target_pos.x - prev_target.x;
    float dy_jump = target_pos.y - prev_target.y;
    float dz_jump = target_pos.z - prev_target.z;
    float jump_sq = dx_jump * dx_jump + dy_jump * dy_jump + dz_jump * dz_jump;

    if (!cam_initialized || prev_car != &car || jump_sq > 100.0f) {
        prev_target = target_pos;
        smooth_vel.x = smooth_vel.y = smooth_vel.z = 0.0f;
        prev_smooth_vel.x = prev_smooth_vel.y = prev_smooth_vel.z = 0.0f;
        smooth_accel.x = smooth_accel.y = smooth_accel.z = 0.0f;
        cam_offset.x = cam_offset.y = cam_offset.z = 0.0f;
        cam_offset_vel.x = cam_offset_vel.y = cam_offset_vel.z = 0.0f;
        prev_car = &car;
        cam_initialized = true;
        vel_initialized = false;
    } else {
        Vec3 raw_vel = {
            dx_jump / dt,
            dy_jump / dt,
            dz_jump / dt
        };

        if (!vel_initialized) {
            // První platný frame po spawnu/resetu bez cuknutí
            smooth_vel = raw_vel;
            prev_smooth_vel = raw_vel;
            smooth_accel.x = smooth_accel.y = smooth_accel.z = 0.0f;
            vel_initialized = true;
        } else {
            // Dvojitá dolní propust (vel -> accel) odstraní rychlé klepání
            float alpha_v = 1.0f - expf(-vel_cutoff * dt);
            smooth_vel.x += (raw_vel.x - smooth_vel.x) * alpha_v;
            smooth_vel.y += (raw_vel.y - smooth_vel.y) * alpha_v;
            smooth_vel.z += (raw_vel.z - smooth_vel.z) * alpha_v;

            Vec3 raw_accel = {
                (smooth_vel.x - prev_smooth_vel.x) / dt,
                (smooth_vel.y - prev_smooth_vel.y) / dt,
                (smooth_vel.z - prev_smooth_vel.z) / dt
            };
            prev_smooth_vel = smooth_vel;

            float a_len_sq = raw_accel.x * raw_accel.x + raw_accel.y * raw_accel.y + raw_accel.z * raw_accel.z;
            if (a_len_sq > max_accel * max_accel) {
                float inv_len = max_accel / sqrtf(a_len_sq);
                raw_accel.x *= inv_len;
                raw_accel.y *= inv_len;
                raw_accel.z *= inv_len;
            }

            float alpha_a = 1.0f - expf(-accel_cutoff * dt);
            smooth_accel.x += (raw_accel.x - smooth_accel.x) * alpha_a;
            smooth_accel.y += (raw_accel.y - smooth_accel.y) * alpha_a;
            smooth_accel.z += (raw_accel.z - smooth_accel.z) * alpha_a;
        }

        prev_target = target_pos;

        // Integrace pružiny s asymptotickou bariérou v lokální odchylce od hlavy
        int steps = (int)ceilf(dt / max_sub_dt);
        if (steps < 1) steps = 1;
        float sub_dt = dt / (float)steps;

        const float max_safe = limit * 0.995f;
        const float max_safe_sq = max_safe * max_safe;

        for (int i = 0; i < steps; i++) {
            float dist_sq = cam_offset.x * cam_offset.x + cam_offset.y * cam_offset.y + cam_offset.z * cam_offset.z;
            float dist = sqrtf(dist_sq);

            // Strop u = 0.95 pro k_barrier zabrání odskakování přímo u stěny
            float u = dist / limit;
            if (u > 0.95f) u = 0.95f;
            float margin = 1.0f - u;

            float k_barrier = base_k * barrier_strength * (u * u) / (margin * margin);
            float k_eff = base_k + k_barrier;
            float c_eff = 2.0f * damping_ratio * sqrtf(k_eff);

            float denom = 1.0f + c_eff * sub_dt + k_eff * sub_dt * sub_dt;
            cam_offset_vel.x = (cam_offset_vel.x - sub_dt * (smooth_accel.x + k_eff * cam_offset.x)) / denom;
            cam_offset_vel.y = (cam_offset_vel.y - sub_dt * (smooth_accel.y + k_eff * cam_offset.y)) / denom;
            cam_offset_vel.z = (cam_offset_vel.z - sub_dt * (smooth_accel.z + k_eff * cam_offset.z)) / denom;

            cam_offset.x += cam_offset_vel.x * sub_dt;
            cam_offset.y += cam_offset_vel.y * sub_dt;
            cam_offset.z += cam_offset_vel.z * sub_dt;

            // Poslední pojistka (při běžné jízdě ani nárazu se nespustí)
            float new_dist_sq = cam_offset.x * cam_offset.x + cam_offset.y * cam_offset.y + cam_offset.z * cam_offset.z;
            if (new_dist_sq > max_safe_sq) {
                float new_dist = sqrtf(new_dist_sq);
                float nx = cam_offset.x / new_dist;
                float ny = cam_offset.y / new_dist;
                float nz = cam_offset.z / new_dist;

                cam_offset.x = nx * max_safe;
                cam_offset.y = ny * max_safe;
                cam_offset.z = nz * max_safe;

                float v_out = cam_offset_vel.x * nx + cam_offset_vel.y * ny + cam_offset_vel.z * nz;
                if (v_out > 0.0f) {
                    cam_offset_vel.x -= v_out * nx;
                    cam_offset_vel.y -= v_out * ny;
                    cam_offset_vel.z -= v_out * nz;
                }
            }
        }
    }

    x_pos = target_pos.x + cam_offset.x;
    y_pos = target_pos.y + cam_offset.y;
    z_pos = target_pos.z + cam_offset.z;

    float min_h = get_heightmap_height(x_pos, z_pos) + 0.2f;
    if (y_pos < min_h) y_pos = min_h;
}
static inline Vec3 get_volant_node_pos(const cardata& car, int idx) {
    return { car.points[idx].x, car.points[idx].y, car.points[idx].z };
}

// Sestaví pravotočivou ortonormální bázi z p1 (spodek sloupku), p2 (střed volantu) a pRef (palubka)
static bool build_volant_basis(
    const Vec3& p_base,
    const Vec3& p_hub,
    const Vec3& p_ref,
    Vec3& out_right,
    Vec3& out_up,
    Vec3& out_axis
) {
    Vec3 axis = { p_hub.x - p_base.x, p_hub.y - p_base.y, p_hub.z - p_base.z };
    float axis_len_sq = axis.x * axis.x + axis.y * axis.y + axis.z * axis.z;
    if (axis_len_sq < 1e-6f) return false;
    float inv_axis_len = 1.0f / sqrtf(axis_len_sq);
    axis.x *= inv_axis_len;
    axis.y *= inv_axis_len;
    axis.z *= inv_axis_len;

    // Odečte složku rovnoběžnou s osou hřídele (Gram-Schmidt), aby posun pRef dopředu/dozadu netočil volantem
    Vec3 ref = { p_ref.x - p_hub.x, p_ref.y - p_hub.y, p_ref.z - p_hub.z };
    float proj = ref.x * axis.x + ref.y * axis.y + ref.z * axis.z;
    Vec3 up = {
        ref.x - axis.x * proj,
        ref.y - axis.y * proj,
        ref.z - axis.z * proj
    };
    float up_len_sq = up.x * up.x + up.y * up.y + up.z * up.z;
    if (up_len_sq < 1e-6f) return false;
    float inv_up_len = 1.0f / sqrtf(up_len_sq);
    up.x *= inv_up_len;
    up.y *= inv_up_len;
    up.z *= inv_up_len;

    out_right = vec3_normalize(vec3_cross(up, axis));
    out_up    = up;
    out_axis  = axis;
    return true;
}
void init_car_volant(cardata& car) {
    if (!car.volant.exists) return;

    int count = car.volant.vertex_last - car.volant.vertex_first + 1;
    if (car.volant.vertex_last <= car.volant.vertex_first || count <= 1) {
        printf("[VOLANT INIT] Mesh volantu neni nacteny! range=[%d..%d]\n",
               car.volant.vertex_first, car.volant.vertex_last);
        car.volant.exists = false;
        return;
    }

    Vec3 p1   = get_volant_node_pos(car, car.volant.p1);   // spodek sloupku
    Vec3 p2   = get_volant_node_pos(car, car.volant.p2);   // střed náboje volantu (pivot)
    Vec3 pRef = get_volant_node_pos(car, car.volant.pRef); // referenční uzel na palubce

    Vec3 right0, up0, axis0;
    if (!build_volant_basis(p1, p2, pRef, right0, up0, axis0)) {
        printf("[VOLANT INIT] Degenerate volant nodes (p1=%d, p2=%d, pRef=%d)!\n",
               car.volant.p1, car.volant.p2, car.volant.pRef);
        car.volant.exists = false;
        return;
    }

    Vec3 avg = { 0.0f, 0.0f, 0.0f };

    for (int i = car.volant.vertex_first; i <= car.volant.vertex_last; i++) {
        car_vertex& cv = car.vertices[i];

        float vx = cv.weights[0];
        float vy = cv.weights[1];
        float vz = cv.weights[2];

        avg.x += vx;
        avg.y += vy;
        avg.z += vz;

        float dx = vx - p2.x;
        float dy = vy - p2.y;
        float dz = vz - p2.z;

        cv.weights[0] = dx * right0.x + dy * right0.y + dz * right0.z;
        cv.weights[1] = dx * up0.x    + dy * up0.y    + dz * up0.z;
        cv.weights[2] = dx * axis0.x  + dy * axis0.y  + dz * axis0.z;
    }

    avg.x /= (float)count;
    avg.y /= (float)count;
    avg.z /= (float)count;
    float ex = avg.x - p2.x, ey = avg.y - p2.y, ez = avg.z - p2.z;
    float dist = sqrtf(ex * ex + ey * ey + ez * ez);

    printf("[VOLANT INIT] range=[%d..%d] count=%d avg=(%.3f, %.3f, %.3f) p2=(%.3f, %.3f, %.3f) dist=%.3f m\n",
           car.volant.vertex_first, car.volant.vertex_last, count,
           avg.x, avg.y, avg.z, p2.x, p2.y, p2.z, dist);
}

// Zavolej každý frame po fyzice (před vykreslením / uploadem vertex bufferu)
void update_car_volant_mesh(cardata& car, const carrenderdata& rdata) {
    if (!car.volant.exists) return;
    if (car.volant.vertex_last < car.volant.vertex_first) return;
    if (car.volant.p1 < 0 || car.volant.p1 >= car.points_count ||
        car.volant.p2 < 0 || car.volant.p2 >= car.points_count ||
        car.volant.pRef < 0 || car.volant.pRef >= car.points_count) {
        return;
    }

    const Vec3& p1   = rdata.points[car.volant.p1];
    const Vec3& p2   = rdata.points[car.volant.p2];
    const Vec3& pRef = rdata.points[car.volant.pRef];

    Vec3 right, up, axis;
    if (!build_volant_basis(p1, p2, pRef, right, up, axis)) {
        return; // při extrémní deformaci nechá poslední platnou polohu místo NaN
    }

    constexpr float TWO_PI = 6.28318530718f;
    float angle = car.volant_pos * TWO_PI * car.volant.sensetivity;

    float cs = cosf(angle);
    float sn = sinf(angle);

    Vec3 r_rot = {
        right.x * cs + up.x * sn,
        right.y * cs + up.y * sn,
        right.z * cs + up.z * sn
    };
    Vec3 u_rot = {
        -right.x * sn + up.x * cs,
        -right.y * sn + up.y * cs,
        -right.z * sn + up.z * cs
    };

    for (int i = car.volant.vertex_first; i <= car.volant.vertex_last; i++) {
        car_vertex& cv = car.vertices[i];
        float a = cv.weights[0];
        float b = cv.weights[1];
        float c = cv.weights[2];

        cv.x = p2.x + r_rot.x * a + u_rot.x * b + axis.x * c;
        cv.y = p2.y + r_rot.y * a + u_rot.y * b + axis.y * c;
        cv.z = p2.z + r_rot.z * a + u_rot.z * b + axis.z * c;
    }
}

void init_wheels(cardata& car) {
    for (int i=0;i<car.wheels_count;i++){
        wheel& w=car.wheels[i];
        // Bezpečnostní kontrola indexů, ať nespadneš mimo pole
        if (w.p1 < 0 || w.p1 >= car.points_count ||
            w.p2 < 0 || w.p2 >= car.points_count ||
            w.pTop < 0 || w.pTop >= car.points_count) {
            printf("[ERROR] Neplatne indexy uzlu kola (p1=%d, p2=%d, pTop=%d)\n", w.p1, w.p2, w.pTop);
            return;
        }

        point& pt1   = car.points[w.p1];
        point& pt2   = car.points[w.p2];
        point& ptTop = car.points[w.pTop];

        // 1. Šířka a klidová délka osy mezi p1 a p2
        float dx = pt2.x - pt1.x;
        float dy = pt2.y - pt1.y;
        float dz = pt2.z - pt1.z;
        float len = std::sqrt(dx * dx + dy * dy + dz * dz);

        w.restHubLength = (len > 1e-4f) ? len : 0.24f;
        w.width         = w.restHubLength;

        // 2. Moment setrvačnosti plného válce: I = 0.5 * m * r^2
        w.inertia = 0.5f * w.mass * w.radius * w.radius;
        if (w.inertia < 0.05f) w.inertia = 0.05f;

        // 3. Převod poměrného tlumení (0..1) na fyzikální [N*s/m]: c = 2 * zeta * sqrt(k * m)
        float effStiffness = w.tireStiffness * (w.pressure / std::max(w.refPressure, 1.0f));
        w.tireDampingAbs = 2.0f * w.damping * std::sqrt(std::max(effStiffness, 1000.0f) * w.mass);

        // 4. Rozdělení hmotnosti kola do 3 uzlů těhlice (neodpružená hmotnost)
        float massPerNode = w.mass / 3.0f;
        pt1.mass   += massPerNode;
        pt2.mass   += massPerNode;
        ptTop.mass += massPerNode;

        // Vynulování živého stavu
        w.angularVelocity = 0.0f;
        w.rotationAngle   = 0.0f;
        w.brakeTorque     = 0.0f;
        w.activeContacts  = 0;
        w.currentLoad     = 0.0f;
        w.slipRatio       = 0.0f;
        w.slipAngle       = 0.0f;
        w.onRim           = false;
    }
}
void smooth_normals_car(cardata& car) {
    // 1. vynuluj normály vertexů
    for (int i = 0; i < car.vertices_count; i++) {
        car.vertices[i].nx = 0.0f;
        car.vertices[i].ny = 0.0f;
        car.vertices[i].nz = 0.0f;
    }

    // 2. přičti normálu každého facu jeho třem vertexům
    for (int i = 0; i < car.faces_count; i++) {
        face &f = car.faces[i];
        int i0 = f.vertices[0], i1 = f.vertices[1], i2 = f.vertices[2];
        if (i0 < 0 || i0 >= car.vertices_count ||
            i1 < 0 || i1 >= car.vertices_count ||
            i2 < 0 || i2 >= car.vertices_count) continue;

        car_vertex &v0 = car.vertices[i0];
        car_vertex &v1 = car.vertices[i1];
        car_vertex &v2 = car.vertices[i2];

        float ax = v1.x - v0.x, ay = v1.y - v0.y, az = v1.z - v0.z;
        float bx = v2.x - v0.x, by = v2.y - v0.y, bz = v2.z - v0.z;

        float nx = ay * bz - az * by;
        float ny = az * bx - ax * bz;
        float nz = ax * by - ay * bx;

        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        if (len < 1e-8f) continue;          // degenerovaný face nic nepřičte
        nx /= len; ny /= len; nz /= len;

        v0.nx += nx; v0.ny += ny; v0.nz += nz;
        v1.nx += nx; v1.ny += ny; v1.nz += nz;
        v2.nx += nx; v2.ny += ny; v2.nz += nz;
    }

    // 3. normalizuj (součet normál -> průměrný směr)
    for (int i = 0; i < car.vertices_count; i++) {
        car_vertex &v = car.vertices[i];
        float l = sqrtf(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz);
        if (l > 1e-8f) {
            v.nx /= l; v.ny /= l; v.nz /= l;
        } else {
            v.nx = 0.0f; v.ny = 1.0f; v.nz = 0.0f;   // vertex bez použitelných facu
        }
        // v.nx=0.0f; v.ny=1.0f; v.nz=0.0f; // debug
    }
}
void recalculate_normals() {
    for (int mlem=0;mlem<cars.size();mlem++){
        cardata& car=cars[mlem];
        // car.flat_shading=false; //debug
        for (int i = 0; i < car.faces_count; i++) {
            face &f = car.faces[i];

            // Získáme aktuální pozice vrcholů trojúhelníku
            car_vertex &v0 = car.vertices[f.vertices[0]];
            car_vertex &v1 = car.vertices[f.vertices[1]];
            car_vertex &v2 = car.vertices[f.vertices[2]];

            // Vektor A = v1 - v0
            float ax = v1.x - v0.x;
            float ay = v1.y - v0.y;
            float az = v1.z - v0.z;

            // Vektor B = v2 - v0
            float bx = v2.x - v0.x;
            float by = v2.y - v0.y;
            float bz = v2.z - v0.z;

            // Vektorový součin (Cross Product) - výpočet kolmice k ploše
            float nx = ay * bz - az * by;
            float ny = az * bx - ax * bz;
            float nz = ax * by - ay * bx;

            // Normalizace (převedení na délku 1.0)
            float length = sqrt(nx * nx + ny * ny + nz * nz);
            
            if (length > 0.0001f) {
                f.nx = nx / length;
                f.ny = ny / length;
                f.nz = nz / length;
            } else {
                // Pokud je trojúhelník zdegenerovaný (má nulovou plochu)
                f.nx = 0.0f;
                f.ny = 1.0f;
                f.nz = 0.0f;
            }
        }










        if (car.flat_shading){continue;} // Pokud je flat shading, nemusíme počítat vertex normály
        smooth_normals_car(car);
    }
}
void reset_vehicle(cardata& car){
    printf("reseting vehicle\n");
    for (i=0;i<MAX_PARTS-1;i++){
        car.points[i].x=0.0f;
        car.points[i].y=0.0f;
        car.points[i].z=0.0f;
        car.points[i].vx=0.0f;
        car.points[i].vy=0.0f;
        car.points[i].vz=0.0f;
        car.points[i].oldx=0.0f;
        car.points[i].oldy=0.0f;
        car.points[i].oldz=0.0f;
        car.joints_core[i].p1=-1;
        car.joints_core[i].p2=-1;
        car.joints_core[i].stiffness=0.0f;
        car.faces[i].group=0;
        car.faces[i].vertices[0]=0;
        car.faces[i].vertices[1]=0;
        car.faces[i].vertices[2]=0;
        car.debug_last_poses[i]={0.0f,0.0f,0.0f};
    }
    for (int i=0;i<MAX_WHEELS;i++){
        car.wheels[i]={};
    }
    car.wheels_count=0;
    printf("reset vehicle done\n");
}
void find_volume_count(cardata& car) {
    printf("find volume count\n");
    int max_group = -1;

    for (int j = 0; j < car.col_faces_count; j++) {
        if (car.col_faces[j].group > max_group) {
            max_group = car.col_faces[j].group;
        }
    }

    // Pokud jsme nenašli žádnou groupu, vrátíme 0, jinak max + 1
    car.volumes_count=max_group + 1;
    printf("    found %d volumes\n", car.volumes_count);
}
void init_vehicle(cardata& car, float spawnz, float spawnx, float spawny){


	for (int i = 0; i < car.joints_count; i++) {

		joint_core &j = car.joints_core[i];
		joint_extra &je = car.joints_extra[i];
		point &a = car.points[j.p1];
		point &b = car.points[j.p2];

		float dx = b.x - a.x;
		float dy = b.y - a.y;
		float dz = b.z - a.z;

		j.rest_len = sqrtf(dx*dx + dy*dy + dz*dz);
		je.default_rest_len = j.rest_len;
        if (je.attribute==ATTRIBUTE_ICJ){
            je.snap=false;
        }
	}



	for (i=0;i<car.points_count;i++){
		if (car.points[i].attribute==1){
			car.wheel_LB=i;
		} else if (car.points[i].attribute==2){
			car.wheel_RB=i;
		} else if (car.points[i].attribute==3){
			car.wheel_LF=i;
		} else if (car.points[i].attribute==4){
			car.wheel_RF=i;
		} else if (car.points[i].attribute==7){
			car.up_point=i;
		}
		car.points[i].velocity=0;
		car.points[i].vx=0;
		car.points[i].vy=0;
		car.points[i].vz=0;
	}


	for (i=0;i<car.points_count;i++){
		// float y=car.points[i].z;
		// float x=car.points[i].y;
		// car.points[i].y=y;
		// car.points[i].z=x;

        if (car.spawn_type==0){
		    car.points[i].y+=get_heightmap_height(spawnx,spawnz)+1.0f;
        } else {
		    car.points[i].y+=spawny;
        }
		car.points[i].x+=spawnx;
		car.points[i].z+=spawnz;
		car.points[i].oldx=car.points[i].x;
		car.points[i].oldy=car.points[i].y;
		car.points[i].oldz=car.points[i].z;
	}
    find_volume_count(car);
}
void change_driving_car_vars(){
    engine_power=cars[driving_car].engine_power;
	steering_type=cars[driving_car].steering_type;
	max_steer=cars[driving_car].max_steer;
	steer_speed=cars[driving_car].steer_speed;
    niceni=cars[driving_car].niceni;
    return;
}
Vec3 rotate_vector_by_car(cardata& car, Vec3 v) {
    // 1. Směr DOPŘEDU (otočený o 180 - prohozeno back a front)
    Vec3 fwd = {
        ((car.points[car.wheel_LB].x + car.points[car.wheel_RB].x) * 0.5f) - ((car.points[car.wheel_LF].x + car.points[car.wheel_RF].x) * 0.5f),
        ((car.points[car.wheel_LB].y + car.points[car.wheel_RB].y) * 0.5f) - ((car.points[car.wheel_LF].y + car.points[car.wheel_RF].y) * 0.5f),
        ((car.points[car.wheel_LB].z + car.points[car.wheel_RB].z) * 0.5f) - ((car.points[car.wheel_LF].z + car.points[car.wheel_RF].z) * 0.5f)
    };
    fwd = normalize(fwd);

    // 2. Směr DOPRAVA (otočený o 180 - prohozeno RF a LF)
    Vec3 side = {
        car.points[car.wheel_LF].x - car.points[car.wheel_RF].x,
        car.points[car.wheel_LF].y - car.points[car.wheel_RF].y,
        car.points[car.wheel_LF].z - car.points[car.wheel_RF].z
    };
    side = normalize(side);

    // 3. Směr NAHORU (Zůstává stejný, protože (-fwd) x (-side) = fwd x side)
    Vec3 up = {
        fwd.y * side.z - fwd.z * side.y,
        fwd.z * side.x - fwd.x * side.z,
        fwd.x * side.y - fwd.y * side.x
    };
    up = normalize(up);

    // 4. Finální transformace
    Vec3 result;
    result.x = v.x * side.x + v.y * up.x + v.z * fwd.x;
    result.y = v.x * side.y + v.y * up.y + v.z * fwd.y;
    result.z = v.x * side.z + v.y * up.z + v.z * fwd.z;

    return result;
}
float get_car_rotation_x(cardata& car) {
    // 1. Směrový vektor DOPŘEDU
    float fwdX = ((car.points[car.wheel_LF].x + car.points[car.wheel_RF].x) * 0.5f) - 
                 ((car.points[car.wheel_LB].x + car.points[car.wheel_RB].x) * 0.5f);
    float fwdY = ((car.points[car.wheel_LF].y + car.points[car.wheel_RF].y) * 0.5f) - 
                 ((car.points[car.wheel_LB].y + car.points[car.wheel_RB].y) * 0.5f);
    float fwdZ = ((car.points[car.wheel_LF].z + car.points[car.wheel_RF].z) * 0.5f) - 
                 ((car.points[car.wheel_LB].z + car.points[car.wheel_RB].z) * 0.5f);

    // 2. Směrový vektor DOPRAVA
    float rightX = car.points[car.wheel_RF].x - car.points[car.wheel_LF].x;
    float rightY = car.points[car.wheel_RF].y - car.points[car.wheel_LF].y;
    float rightZ = car.points[car.wheel_RF].z - car.points[car.wheel_LF].z;

    // 3. Vektor NAHORU (pomocný bod střechy pomocí křížového součinu)
    float upY = (fwdZ * rightX) - (fwdX * rightZ);

    // 4. Výpočet úhlu
    float distXZ = sqrtf(fwdX * fwdX + fwdZ * fwdZ);
    float angleX = atan2f(fwdY, distXZ);

    // FIX: Pokud upY míří dolů, auto je na střeše
    if (upY < 0) {
        angleX = (fwdY > 0) ? (PI - angleX) : (-PI - angleX);
    }

    return angleX;
}
float get_car_rotation_z(cardata& car) {
    // 1. Vektory (znovu, pro jistotu kompletní funkce)
    float fwdX = ((car.points[car.wheel_LF].x + car.points[car.wheel_RF].x) * 0.5f) - 
                 ((car.points[car.wheel_LB].x + car.points[car.wheel_RB].x) * 0.5f);
    float fwdZ = ((car.points[car.wheel_LF].z + car.points[car.wheel_RF].z) * 0.5f) - 
                 ((car.points[car.wheel_LB].z + car.points[car.wheel_RB].z) * 0.5f);

    float rightX = car.points[car.wheel_RF].x - car.points[car.wheel_LF].x;
    float rightY = car.points[car.wheel_RF].y - car.points[car.wheel_LF].y;
    float rightZ = car.points[car.wheel_RF].z - car.points[car.wheel_LF].z;

    // 2. Vektor NAHORU
    float upY = (fwdZ * rightX) - (fwdX * rightZ);

    // 3. Výpočet úhlu náklonu
    float distSideXZ = sqrtf(rightX * rightX + rightZ * rightZ);
    float angleZ = atan2f(rightY, distSideXZ);

    // FIX: Pokud jsme na střeše, Roll musí jít k PI (180 stupňů)
    if (upY < 0) {
        angleZ = (rightY > 0) ? (PI - angleZ) : (-PI - angleZ);
    }

    return angleZ;
}
#include "system3.hpp"
#include "system4.hpp"
static bool strain_display_force = false;
void toggle_strain_display_mode(){
    strain_display_force=!strain_display_force;
    printf("Technical car view: %s\n", strain_display_force ? "joint force" : "strain");
}
void calculate_car_deformation_0(cardata& car){
    for (i=0;i<car.body_vertices_count;i++){
        car_vertex& v=car.vertices[i];
        Vec3 v_pos={v.x, v.y, v.z};
        float best_dist=1e15f;
        int best_ind=0;
        for (j=0;j<car.points_count;j++){
            point& p=car.points[j];
            Vec3 p_pos={p.x, p.y, p.z};
            float dist=get_dist(v_pos,p_pos);
            if (dist<best_dist){
                best_dist=dist;
                best_ind=j;
            }
        }
        v.fyz_ref_points[0]=best_ind;
    }
}
void calculate_car_deformation_1(cardata& car) {
    for (j=0;j<MAX_GROUPS;j++){
        for (int i = 0; i < car.body_vertices_count; i++) {
            car_vertex &vv = car.vertices[i];
            if (vv.group==j){
                Vec3 vPos = {vv.x, vv.y, vv.z};

                // 1. Najdi 3 nejbližší fyzikální body (velmi hrubý search)
                // Pro 10k vertexů to může chvíli trvat, ale běží to jen jednou.
                int bestIdx[3] = {-1, -1, -1};
                float bestDist[3] = {1e10, 1e10, 1e10};

                for (int p = 0; p < car.points_count; p++) {
                    if (car.points[p].group==j){
                    
                        Vec3 pPos = {car.points[p].x, car.points[p].y, car.points[p].z};
                        float d = lengthSq(sub(vPos, pPos));

                        if (d < bestDist[0]) {
                            bestDist[2] = bestDist[1]; bestIdx[2] = bestIdx[1];
                            bestDist[1] = bestDist[0]; bestIdx[1] = bestIdx[0];
                            bestDist[0] = d; bestIdx[0] = p;
                        } else if (d < bestDist[1]) {
                            bestDist[2] = bestDist[1]; bestIdx[2] = bestIdx[1];
                            bestDist[1] = d; bestIdx[1] = p;
                        } else if (d < bestDist[2]) {
                            bestDist[2] = d; bestIdx[2] = p;
                        }
                    }
                }
                if (bestIdx[0] == -1 || bestIdx[1] == -1 || bestIdx[2] == -1){
                    vv.fyz_ref_points[0] = 0;
                    vv.fyz_ref_points[1] = 0;
                    vv.fyz_ref_points[2] = 0;
                    vv.weights[0] = 1.0f;
                    vv.weights[1] = 0.0f;
                    vv.weights[2] = 0.0f;
                    vv.height_offset = 0.0f;
                    continue;
                }

                auto has_stable_triangle = [&](int a, int b, int c) {
                    Vec3 A = {car.points[a].x, car.points[a].y, car.points[a].z};
                    Vec3 B = {car.points[b].x, car.points[b].y, car.points[b].z};
                    Vec3 C = {car.points[c].x, car.points[c].y, car.points[c].z};
                    Vec3 edge1 = sub(B, A);
                    Vec3 edge2 = sub(C, A);
                    float d00 = dot(edge1, edge1);
                    float d01 = dot(edge1, edge2);
                    float d11 = dot(edge2, edge2);
                    float denom = d00 * d11 - d01 * d01;
                    return d00 > 1e-12f && d11 > 1e-12f &&
                           denom > 1e-6f * d00 * d11;
                };

                bool stable_triangle = has_stable_triangle(bestIdx[0], bestIdx[1], bestIdx[2]);
                if (!stable_triangle) {
                    int fallbackIdx[3] = {-1, -1, -1};
                    float bestScore = std::numeric_limits<float>::max();
                    for (int a = 0; a < car.points_count; a++) {
                        if (car.points[a].group != j) continue;
                        for (int b = a + 1; b < car.points_count; b++) {
                            if (car.points[b].group != j) continue;
                            for (int c = b + 1; c < car.points_count; c++) {
                                if (car.points[c].group != j ||
                                    !has_stable_triangle(a, b, c)) continue;

                                Vec3 A = {car.points[a].x, car.points[a].y, car.points[a].z};
                                Vec3 B = {car.points[b].x, car.points[b].y, car.points[b].z};
                                Vec3 C = {car.points[c].x, car.points[c].y, car.points[c].z};
                                float score = lengthSq(sub(vPos, A)) +
                                              lengthSq(sub(vPos, B)) +
                                              lengthSq(sub(vPos, C));
                                if (score < bestScore) {
                                    bestScore = score;
                                    fallbackIdx[0] = a;
                                    fallbackIdx[1] = b;
                                    fallbackIdx[2] = c;
                                }
                            }
                        }
                    }
                    if (fallbackIdx[0] != -1) {
                        bestIdx[0] = fallbackIdx[0];
                        bestIdx[1] = fallbackIdx[1];
                        bestIdx[2] = fallbackIdx[2];
                        stable_triangle = true;
                    }
                }

                vv.fyz_ref_points[0] = bestIdx[0];
                vv.fyz_ref_points[1] = bestIdx[1];
                vv.fyz_ref_points[2] = bestIdx[2];

                // 2. Výpočet vah (Barycentrické souřadnice v 3D prostoru)
                Vec3 A = {car.points[bestIdx[0]].x, car.points[bestIdx[0]].y, car.points[bestIdx[0]].z};
                Vec3 B = {car.points[bestIdx[1]].x, car.points[bestIdx[1]].y, car.points[bestIdx[1]].z};
                Vec3 C = {car.points[bestIdx[2]].x, car.points[bestIdx[2]].y, car.points[bestIdx[2]].z};

                Vec3 v0 = sub(B, A), v1 = sub(C, A), v2 = sub(vPos, A);
                float d00 = dot(v0, v0);
                float d01 = dot(v0, v1);
                float d11 = dot(v1, v1);
                float d20 = dot(v2, v0);
                float d21 = dot(v2, v1);
                float denom = d00 * d11 - d01 * d01;

                if (stable_triangle) {
                    vv.weights[1] = (d11 * d20 - d01 * d21) / denom;
                    vv.weights[2] = (d00 * d21 - d01 * d20) / denom;
                    vv.weights[0] = 1.0f - vv.weights[1] - vv.weights[2];
                } else {
                    vv.weights[0] = 0.33f;
                    vv.weights[1] = 0.33f;
                    vv.weights[2] = 0.34f;
                }

                // 3. Výpočet height_offset (vzdálenost od roviny ABC)
                Vec3 normal = normalize(cross(v0, v1));
                vv.height_offset = dot(sub(vPos, A), normal);
            }
        }
    }
}
void calculate_car_deformation_2(cardata& car) {
    for (int j=0; j<MAX_GROUPS; j++) {
        for (int i = 0; i < car.body_vertices_count; i++) {
            car_vertex &vv = car.vertices[i];
            if (vv.group == j) {
                Vec3 vPos = {vv.x, vv.y, vv.z};

                // Find 3 closest physics points of same group
                int bestIdx[3] = {-1, -1, -1};
                float bestDist[3] = {1e10, 1e10, 1e10};

                for (int p = 0; p < car.points_count; p++) {
                    if (car.points[p].group == j) {
                        Vec3 pPos = {car.points[p].x, car.points[p].y, car.points[p].z};
                        float d = lengthSq(sub(vPos, pPos));

                        if (d < bestDist[0]) {
                            bestDist[2] = bestDist[1]; bestIdx[2] = bestIdx[1];
                            bestDist[1] = bestDist[0]; bestIdx[1] = bestIdx[0];
                            bestDist[0] = d; bestIdx[0] = p;
                        } else if (d < bestDist[1]) {
                            bestDist[2] = bestDist[1]; bestIdx[2] = bestIdx[1];
                            bestDist[1] = d; bestIdx[1] = p;
                        } else if (d < bestDist[2]) {
                            bestDist[2] = d; bestIdx[2] = p;
                        }
                    }
                }
        
                if (vv.fyz_ref_points[0]==-1 || vv.fyz_ref_points[1]==-1 ||vv.fyz_ref_points[2]==-1){
                    vv.fyz_ref_points[0] = 0;
                    vv.fyz_ref_points[1] = 0;
                    vv.fyz_ref_points[2] = 0;
                    vv.weights[0] = 1.0f;
                    vv.weights[1] = 0.0f;
                    vv.weights[2] = 0.0f;
                    vv.height_offset = 0.0f;
                    continue;
                }

                vv.fyz_ref_points[0] = bestIdx[0];
                vv.fyz_ref_points[1] = bestIdx[1];
                vv.fyz_ref_points[2] = bestIdx[2];

                // Calculate barycentric weights
                Vec3 A = {car.points[bestIdx[0]].x, car.points[bestIdx[0]].y, car.points[bestIdx[0]].z};
                Vec3 B = {car.points[bestIdx[1]].x, car.points[bestIdx[1]].y, car.points[bestIdx[1]].z};
                Vec3 C = {car.points[bestIdx[2]].x, car.points[bestIdx[2]].y, car.points[bestIdx[2]].z};

                Vec3 v0 = sub(B, A);
                Vec3 v1 = sub(C, A);
                Vec3 v2 = sub(vPos, A);
                
                float d00 = dot(v0, v0);
                float d01 = dot(v0, v1);
                float d11 = dot(v1, v1);
                float d20 = dot(v2, v0);
                float d21 = dot(v2, v1);
                float denom = d00 * d11 - d01 * d01;

                if (fabs(denom) > 1e-6) {
                    vv.weights[1] = (d11 * d20 - d01 * d21) / denom;
                    vv.weights[2] = (d00 * d21 - d01 * d20) / denom;
                    vv.weights[0] = 1.0f - vv.weights[1] - vv.weights[2];
                } else {
                    vv.weights[0] = 0.33f;
                    vv.weights[1] = 0.33f;
                    vv.weights[2] = 0.34f;
                }

                // Calculate relative offset from the triangle center in LOCAL CAR SPACE
                Vec3 triangleCenter = {
                    A.x * vv.weights[0] + B.x * vv.weights[1] + C.x * vv.weights[2],
                    A.y * vv.weights[0] + B.y * vv.weights[1] + C.y * vv.weights[2],
                    A.z * vv.weights[0] + B.z * vv.weights[1] + C.z * vv.weights[2]
                };
                
                vv.relative_offset = sub(vPos, triangleCenter);
            }
        }
    }
}
void calculate_car_deformation(cardata& car) {
    printf("calculating car deformation\n");
    if (car.deformation_system == 0) {
        calculate_car_deformation_0(car);
    } else if (car.deformation_system == 1) {
        calculate_car_deformation_1(car);
    } else if (car.deformation_system == 2) {
        calculate_car_deformation_2(car);
    } else if (car.deformation_system == 3) {
        calculate_car_deformation_3(car);
    } else if (car.deformation_system == 4) {
        calculate_car_deformation_4(car);
    }
}

void update_car_mesh_0(cardata& car, const carrenderdata& rdata) {
    for (int i = 0; i < car.body_vertices_count; i++) {
        car_vertex& v = car.vertices[i];
        int ref = v.fyz_ref_points[0];
        if (ref < 0 || ref >= car.points_count) continue;
        const Vec3& p = rdata.points[ref];
        v.x = p.x;
        v.y = p.y;
        v.z = p.z;
    }
}
void update_car_mesh_1(cardata& car, const carrenderdata& rdata) {
    for (int i = 0; i < car.body_vertices_count; i++) {
        car_vertex& vv = car.vertices[i];
        if (vv.fyz_ref_points[0] < 0 || vv.fyz_ref_points[0] >= car.points_count ||
            vv.fyz_ref_points[1] < 0 || vv.fyz_ref_points[1] >= car.points_count ||
            vv.fyz_ref_points[2] < 0 || vv.fyz_ref_points[2] >= car.points_count) {
            continue;
        }
        const Vec3& A = rdata.points[vv.fyz_ref_points[0]];
        const Vec3& B = rdata.points[vv.fyz_ref_points[1]];
        const Vec3& C = rdata.points[vv.fyz_ref_points[2]];

        float newX = A.x * vv.weights[0] + B.x * vv.weights[1] + C.x * vv.weights[2];
        float newY = A.y * vv.weights[0] + B.y * vv.weights[1] + C.y * vv.weights[2];
        float newZ = A.z * vv.weights[0] + B.z * vv.weights[1] + C.z * vv.weights[2];

        Vec3 normal = normalize(cross(sub(B, A), sub(C, A)));

        vv.x = newX + normal.x * vv.height_offset;
        vv.y = newY + normal.y * vv.height_offset;
        vv.z = newZ + normal.z * vv.height_offset;

        vv.nx = normal.x;
        vv.ny = normal.y;
        vv.nz = normal.z;
    }
}

void update_car_mesh_2(cardata& car, const carrenderdata& rdata, int car_ind) {
    car.rot_y = get_car_rotation_y(car, car_ind);
    car.rot_x = get_car_rotation_x(car);
    car.rot_z = get_car_rotation_z(car);

    for (int i = 0; i < car.body_vertices_count; i++) {
        car_vertex& vv = car.vertices[i];
        if (vv.fyz_ref_points[0] < 0 || vv.fyz_ref_points[0] >= car.points_count ||
            vv.fyz_ref_points[1] < 0 || vv.fyz_ref_points[1] >= car.points_count ||
            vv.fyz_ref_points[2] < 0 || vv.fyz_ref_points[2] >= car.points_count) {
            continue;
        }
        const Vec3& A = rdata.points[vv.fyz_ref_points[0]];
        const Vec3& B = rdata.points[vv.fyz_ref_points[1]];
        const Vec3& C = rdata.points[vv.fyz_ref_points[2]];

        Vec3 triangleCenter = {
            A.x * vv.weights[0] + B.x * vv.weights[1] + C.x * vv.weights[2],
            A.y * vv.weights[0] + B.y * vv.weights[1] + C.y * vv.weights[2],
            A.z * vv.weights[0] + B.z * vv.weights[1] + C.z * vv.weights[2]
        };

        Vec3 rotatedOffset = rotate_vector_by_car(car, vv.relative_offset);

        vv.x = triangleCenter.x + rotatedOffset.x;
        vv.y = triangleCenter.y + rotatedOffset.y;
        vv.z = triangleCenter.z + rotatedOffset.z;
    }
}

void update_car_wheel_mesh(cardata& car, const carrenderdata& rdata) {
    for (int wi = 0; wi < car.wheels_count; wi++) {
        const wheel& w = car.wheels[wi];
        if (w.vertex_last <= w.vertex_first) continue;

        const Vec3& p1 = rdata.points[w.p1];
        const Vec3& p2 = rdata.points[w.p2];
        Vec3 center = {(p1.x + p2.x) / 2.0f, (p1.y + p2.y) / 2.0f, (p1.z + p2.z) / 2.0f};
        Vec3 upDir = v_mul(w.downDir, -1.0f);

        float cosRot = std::cos(w.rotationAngle);
        float sinRot = std::sin(w.rotationAngle);
        float tireHeight = std::max(w.radius - w.rimRadius, 1e-4f);
        int rayCount = std::min(w.rayCount, wheel::MAX_RAYS);

        float rayDefl[wheel::MAX_RAYS];
        for (int r = 0; r < rayCount; r++) {
            if (w.rayHits[r].hit) {
                float dist = v_dot(v_sub(w.rayHits[r].contactPoint, center), w.rayHits[r].rayDir);
                rayDefl[r] = std::max(0.0f, w.radius - dist);
            } else {
                rayDefl[r] = 0.0f;
            }
        }

        for (int i = w.vertex_first; i <= w.vertex_last; i++) {
            car_vertex& cv = car.vertices[i];

            float lx = cv.weights[0];
            float ly = cv.weights[1];
            float lz = cv.weights[2];

            float rotX = lx * cosRot - lz * sinRot;
            float rotZ = lx * sinRot + lz * cosRot;
            float r = std::sqrt(rotX * rotX + rotZ * rotZ);

            float defl = 0.0f;
            float bulge = 0.0f;

            if (r > w.rimRadius && w.activeContacts > 0) {
                float tireFactor = std::min(std::max((r - w.rimRadius) / tireHeight, 0.0f), 1.0f);
                Vec3 radialWorld = v_norm(v_add(v_mul(upDir, rotX), v_mul(w.forwardDir, rotZ)));

                for (int ri = 0; ri < rayCount; ri++) {
                    if (rayDefl[ri] <= 0.0f) continue;

                    float alignment = v_dot(radialWorld, w.rayHits[ri].rayDir);
                    if (alignment > 0.75f) {
                        float weight = (alignment - 0.75f) / 0.25f;
                        defl = std::max(defl, rayDefl[ri] * weight * tireFactor);
                    }
                }
                bulge = defl * 0.35f * std::sin(tireFactor * 3.14159265f);
            }

            float scaleR = (r > 1e-5f) ? ((r - defl) / r) : 1.0f;
            float finalX = rotX * scaleR;
            float finalY = ly + ((ly >= 0.0f) ? bulge : -bulge);
            float finalZ = rotZ * scaleR;

            Vec3 worldPos = v_add(center,
                            v_add(v_mul(w.axleDir, finalY),
                            v_add(v_mul(upDir, finalX),
                                  v_mul(w.forwardDir, finalZ))));

            cv.x = worldPos.x;
            cv.y = worldPos.y;
            cv.z = worldPos.z;
        }
    }
}

void update_car_mesh() {
    int ridx = carb.render_idx;
    int car_count = std::min((int)cars.size(), (int)carb.cars[ridx].size());

    for (int mlem = 0; mlem < car_count; mlem++) {
        cardata& car = cars[mlem];
        const carrenderdata& rdata = carb.cars[ridx][mlem];

        update_car_wheel_mesh(car, rdata);
        update_car_volant_mesh(car, rdata); // pokud volant čte body, přidej mu taky rdata

        if (car.deformation_system == 0) {
            update_car_mesh_0(car, rdata);
        } else if (car.deformation_system == 1) {
            update_car_mesh_1(car, rdata);
        } else if (car.deformation_system == 2) {
            update_car_mesh_2(car, rdata,mlem);
        } else if (car.deformation_system == 3) {
            update_car_mesh_3(car, rdata);
        } else if (car.deformation_system == 4) {
            update_car_mesh_4(car, rdata);
        }

        if (technical_render) {
            car.point_strain.resize(car.points_count, 0.0f);
            car.point_strain_joint_count.resize(car.points_count, 0);
            std::fill(car.point_strain.begin(), car.point_strain.end(), 0.0f);
            std::fill(car.point_strain_joint_count.begin(), car.point_strain_joint_count.end(), 0);

            std::vector<float> joint_forces;
            std::vector<unsigned char> valid_force_joints;
            if (strain_display_force) {
                joint_forces.resize(car.joints_count, 0.0f);
                valid_force_joints.resize(car.joints_count, 0);
            }

            for (int joint_index = 0; joint_index < car.active_joints_count; joint_index++) {
                const joint_core& jc = rdata.joints_core[joint_index];
                const joint_extra& je = rdata.joints_extra[joint_index];
                if (jc.p1 < 0 || jc.p1 >= car.points_count || jc.p2 < 0 || jc.p2 >= car.points_count) {
                    continue;
                }

                const Vec3& a = rdata.points[jc.p1];
                const Vec3& b = rdata.points[jc.p2];
                float dx = b.x - a.x;
                float dy = b.y - a.y;
                float dz = b.z - a.z;
                float distance = sqrtf(dx * dx + dy * dy + dz * dz);

                if (strain_display_force) {
                    if (distance < 1e-6f) continue;
                    if (je.attribute == ATTRIBUTE_ICJ && !(distance < jc.rest_len - jc.rest_len * je.elastic_margin)) {
                        continue;
                    }

                    float displacement = distance - jc.rest_len;
                    float spring_force = jc.stiffness * displacement * 20000.0f;

                    // carrenderdata::points je Vec3 bez vx/vy/vz, takže damping buď vynechat, nebo vzít z car.points
                    const point& pa = car.points[jc.p1];
                    const point& pb = car.points[jc.p2];
                    float relative_velocity = ((pb.vx - pa.vx) * dx + (pb.vy - pa.vy) * dy + (pb.vz - pa.vz) * dz) / distance;
                    float damping_force = jc.damping * 300.0f * relative_velocity;

                    float force_limit = fabsf(car.force_clamp);
                    float force = fmaxf(-force_limit, fminf(spring_force + damping_force, force_limit));
                    joint_forces[joint_index] = fabsf(force);
                    valid_force_joints[joint_index] = 1;
                } else {
                    float default_length = fmaxf(je.default_rest_len, 0.001f);
                    float relative_stretch = fabsf(distance - je.default_rest_len) / default_length;
                    float value = fminf(relative_stretch * 10.0f, 1.0f);

                    car.point_strain[jc.p1] += value;
                    car.point_strain[jc.p2] += value;
                    car.point_strain_joint_count[jc.p1]++;
                    car.point_strain_joint_count[jc.p2]++;
                }
            }

            if (strain_display_force) {
                for (int joint_index = 0; joint_index < car.active_joints_count; joint_index++) {
                    if (!valid_force_joints[joint_index]) continue;
                    const joint_core& j = rdata.joints_core[joint_index];
                    float force = joint_forces[joint_index];
                    car.point_strain[j.p1] += force;
                    car.point_strain[j.p2] += force;
                    car.point_strain_joint_count[j.p1]++;
                    car.point_strain_joint_count[j.p2]++;
                }
            }

            float max_point_force = 0.0f;
            for (int point_index = 0; point_index < car.points_count; point_index++) {
                unsigned int joint_count = car.point_strain_joint_count[point_index];
                if (joint_count > 0) {
                    car.point_strain[point_index] /= (float)joint_count;
                }
                if (strain_display_force) {
                    max_point_force = fmaxf(max_point_force, car.point_strain[point_index]);
                }
            }
            if (strain_display_force && max_point_force > 0.0f) {
                for (float& force : car.point_strain) {
                    force /= max_point_force;
                }
            }

            car.vertex_strain.resize(car.body_vertices_count, 0.0f);
            for (int vertex_index = 0; vertex_index < car.body_vertices_count; vertex_index++) {
                const car_vertex& vertex = car.vertices[vertex_index];
                car.vertex_strain[vertex_index] = 0.0f;
                float weighted_strain = 0.0f;
                float total_weight = 0.0f;

                auto add_influence = [&](int slot, float weight) {
                    int point_index = vertex.fyz_ref_points[slot];
                    if (point_index < 0 || point_index >= car.points_count) return;
                    weight = fabsf(weight);
                    weighted_strain += car.point_strain[point_index] * weight;
                    total_weight += weight;
                };

                if (car.deformation_system == 0) {
                    add_influence(0, 1.0f);
                } else if (car.deformation_system == 4) {
                    add_influence(0, vertex.blend_factor);
                    add_influence(1, 1.0f - vertex.blend_factor);
                } else {
                    add_influence(0, vertex.weights[0]);
                    add_influence(1, vertex.weights[1]);
                    add_influence(2, vertex.weights[2]);
                    if (car.deformation_system == 3 && vertex.fyz_ref_points[3] >= 0) {
                        add_influence(3, vertex.weights[3]);
                    }
                }

                if (total_weight > 0.0f) {
                    car.vertex_strain[vertex_index] = weighted_strain / total_weight;
                } else {
                    int influence_count = car.deformation_system == 0 ? 1 :
                        (car.deformation_system == 3 && vertex.fyz_ref_points[3] >= 0 ? 4 :
                        (car.deformation_system == 4 ? 2 : 3));
                    for (int slot = 0; slot < influence_count; slot++) {
                        int point_index = vertex.fyz_ref_points[slot];
                        if (point_index >= 0 && point_index < car.points_count) {
                            car.vertex_strain[vertex_index] += car.point_strain[point_index];
                            total_weight += 1.0f;
                        }
                    }
                    if (total_weight > 0.0f) {
                        car.vertex_strain[vertex_index] /= total_weight;
                    }
                }
            }
        }
    }
}