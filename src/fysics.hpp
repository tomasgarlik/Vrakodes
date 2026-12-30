#ifndef INCLUDES
#define INCLUDES
#include <SDL_opengl.h>
#include <SDL_video.h>
#include <stdio.h>
#include <stdlib.h>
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
#include "softsoft.hpp"
#endif
// #define time_measure

void calculate_bounding_sphere(cardata& car);
void calculate_bounding_aabb(cardata& car);
float get_joint_damage_score(float L_default, float L_rest);
void calculate_ballz_collisions_point(point& p, int this_car_ind);
void calculate_ballz_collisions(int this_car_ind);
void calculate_terrain_collisions(point& p, float dt);
void calculate_OBB_collisions(point& p, float dt, float x_shift, float z_shift);
void apply_force_dir(point &from, point &to, float force, float dt)
{
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float dz = to.z - from.z;

    float dist = sqrtf(dx*dx + dy*dy + dz*dz);
    if (dist < 1e-6f) return;

    float nx = dx / dist;
    float ny = dy / dist;
    float nz = dz / dist;

    from.vx += (nx * force / from.mass) * dt;
    from.vy += (ny * force / from.mass) * dt;
    from.vz += (nz * force / from.mass) * dt;
}
void deactivate_joint(cardata& c, int index) {
    // printf("deactivating joint %d\n", index);
    // if (index < 0 || index >= c.active_joints_count) return; //protection not needed

    joint_core tempc = c.joints_core[index];
    joint_extra tempe = c.joints_extra[index];

    for (int i = index; i < c.active_joints_count - 1; i++) {
        c.joints_core[i] = c.joints_core[i + 1];
        c.joints_extra[i] = c.joints_extra[i + 1];
    }

    c.joints_core[c.active_joints_count - 1] = tempc;
    c.joints_extra[c.active_joints_count - 1] = tempe;
    c.active_joints_count--;
}
using Clock = std::chrono::steady_clock;
void calculate_dt_over_mass(){
    float dt=1.0f/(float)(SIMULATION_FREQ);
    for (auto& c:cars){
        for (auto& p:c.points){
            p.dt_over_mass=dt/p.mass;
        }
    }
}
bool probe_wheel_point(Vec3 probePos,float x_shift,float z_shift,Vec3& outContactPoint,Vec3& outNormal,float& outSurfaceGrip){
    bool hit = false;
    outContactPoint = probePos;
    outNormal = {0.0f, 1.0f, 0.0f};
    outSurfaceGrip = 1.0f;

    // 1. Heightmapa
    float groundY = get_heightmap_height(probePos.x, probePos.z);
    if (probePos.y <= groundY) {
        hit = true;
        outContactPoint = {probePos.x, groundY, probePos.z};

        constexpr float eps = 0.05f;
        float hL = get_heightmap_height(probePos.x - eps, probePos.z);
        float hR = get_heightmap_height(probePos.x + eps, probePos.z);
        float hD = get_heightmap_height(probePos.x, probePos.z - eps);
        float hU = get_heightmap_height(probePos.x, probePos.z + eps);
        outNormal = v_norm({hL - hR, 2.0f * eps, hD - hU});
    }

    // 2. OBB boxy přes sdílenou detekci
    OBBHit obb = query_OBB_collision(probePos.x, probePos.y, probePos.z, x_shift, z_shift);
    if (obb.hit && (!hit || obb.surfPoint.y > outContactPoint.y)) {
        hit = true;
        outContactPoint = obb.surfPoint;
        outNormal       = obb.normal;
        outSurfaceGrip  = clamp(0.3f + 1.0f-obb.friction, 0.2f, 1.5f);
    }

    return hit;
}
void update_wheel_raycasts(cardata& car, float x_shift, float z_shift) {
    constexpr float DEG2RAD = 3.14159265f / 180.0f;

    for (int i = 0; i < car.wheels_count; i++) {
        wheel& w = car.wheels[i];

        const point& pt1   = car.points[w.p1];
        const point& pt2   = car.points[w.p2];
        const point& ptTop = car.points[w.pTop];

        Vec3 p1Pos   = {pt1.x, pt1.y, pt1.z};
        Vec3 p2Pos   = {pt2.x, pt2.y, pt2.z};
        Vec3 pTopPos = {ptTop.x, ptTop.y, ptTop.z};

        // 1. Lokální báze kola (střed, osa, dopředu, dolů)
        w.hubCenter  = v_mul(v_add(p1Pos, p2Pos), 0.5f);
        w.axleDir    = v_norm(v_sub(p2Pos, p1Pos));
        Vec3 approxUp = v_sub(pTopPos, w.hubCenter);
        w.forwardDir = v_norm(v_cross(approxUp, w.axleDir));
        w.downDir     = v_cross(w.forwardDir, w.axleDir);

        // 2. Test 8 bodů po obvodu kola ve vějíři (např. -60° až +60°)
        int count = std::min(w.rayCount, wheel::MAX_RAYS);
        float halfArc = 0.5f * w.rayArcAngle * DEG2RAD;
        int contacts = 0;

        for (int r = 0; r < count; r++) {
            float t = (count > 1) ? (static_cast<float>(r) / (count - 1)) : 0.5f;
            float angle = -halfArc + t * (2.0f * halfArc);

            Vec3 rayDir = v_add(v_mul(w.downDir, std::cos(angle)),
                                v_mul(w.forwardDir, std::sin(angle)));
            w.rayHits[r].rayDir = rayDir;

            // Bod na vnějším obvodu pneumatiky
            Vec3 probePos = v_add(w.hubCenter, v_mul(rayDir, w.radius));

            Vec3 contactPoint, hitNormal;
            float surfaceGrip;

            if (probe_wheel_point(probePos, x_shift, z_shift, contactPoint, hitNormal, surfaceGrip)) {
                w.rayHits[r].hit          = true;
                w.rayHits[r].contactPoint = contactPoint;
                w.rayHits[r].normal       = hitNormal;
                w.rayHits[r].surfaceGrip  = surfaceGrip;
                contacts++;
            } else {
                w.rayHits[r].hit = false;
            }
        }
        w.activeContacts = contacts;
    }
}
void simulate_wheels(cardata& car, float dt) {
    for (int i = 0; i < car.wheels_count; i++) {
        wheel& w = car.wheels[i];

        point& pt1   = car.points[w.p1];
        point& pt2   = car.points[w.p2];
        point& ptTop = car.points[w.pTop];

        // Aktualizujeme střed a osu z rychlých 1500Hz pozic uzlů
        Vec3 p1Pos   = {pt1.x, pt1.y, pt1.z};
        Vec3 p2Pos   = {pt2.x, pt2.y, pt2.z};
        Vec3 pTopPos = {ptTop.x, ptTop.y, ptTop.z};

        w.hubCenter  = v_mul(v_add(p1Pos, p2Pos), 0.5f);
        w.axleDir    = v_norm(v_sub(p2Pos, p1Pos));
        Vec3 approxUp = v_sub(pTopPos, w.hubCenter);
        w.forwardDir = v_norm(v_cross(approxUp, w.axleDir));
        w.downDir = v_cross(w.forwardDir, w.axleDir);
        // Rychlost středu kola ve světě
        Vec3 hubVel = {
            0.5f * (pt1.vx + pt2.vx),
            0.5f * (pt1.vy + pt2.vy),
            0.5f * (pt1.vz + pt2.vz)
        };

        // Reset telemetrie pro tento substep
        w.currentLoad = 0.0f;
        w.onRim       = (w.pressure <= 0.5f);
        float totalTireTorque = 0.0f;
        float totalResistTorque = 0.0f;
        Vec3 totalForce = {0.0f, 0.0f, 0.0f};

        if (w.activeContacts <= 0) {
            w.slipRatio = 0.0f;
            w.slipAngle = 0.0f;
        } else {
            float pressureScale    = std::max(0.0f, w.pressure / std::max(w.refPressure, 1.0f));
            float effTireStiffness = w.tireStiffness * pressureScale;
            float contactShare     = 1.0f / static_cast<float>(w.activeContacts);

            int count = std::min(w.rayCount, wheel::MAX_RAYS);
            for (int r = 0; r < count; r++) {
                const TireRayHit& hit = w.rayHits[r];
                if (!hit.hit) continue;

                // Aktuální vzdálenost středu kola od bodu kontaktu
                Vec3 toContact = v_sub(hit.contactPoint, w.hubCenter);
                float dist = v_dot(toContact, hit.rayDir);
                float deflection = w.radius - dist; // kolik metrů je guma stlačená

                if (deflection <= 0.0f) continue;

                // 1. NORMÁLOVÁ SÍLA (Pružina + tlumič gumy a ráfku)
                float vNormal = v_dot(hubVel, hit.normal);
                float normalForce = 0.0f;
                float maxTireTravel = w.radius - w.rimRadius;

                if (deflection < maxTireTravel && !w.onRim) {
                    normalForce = (deflection * effTireStiffness - vNormal * w.tireDampingAbs) * contactShare;
                } else {
                    w.onRim = true;
                    float rimPen   = std::max(0.0f, deflection - maxTireTravel);
                    float tireBase = maxTireTravel * effTireStiffness;
                    normalForce = (tireBase + rimPen * w.rimStiffness - vNormal * w.rimDamping) * contactShare;
                }

                if (normalForce <= 0.0f) continue;
                w.currentLoad += normalForce;

                // 2. TEČNÉ SMĚRY NA POVRCHU ZEMĚ
                Vec3 surfForward = v_norm(v_sub(w.forwardDir, v_mul(hit.normal, v_dot(w.forwardDir, hit.normal))));
                Vec3 surfRight   = v_cross(surfForward, hit.normal);

                float vLong = v_dot(hubVel, surfForward);
                float vLat  = v_dot(hubVel, surfRight);
                float vTire = w.angularVelocity * dist;

                // 3. PROKLUZ (Slip Ratio + Slip Angle)
                float denom = std::max({std::abs(vLong), std::abs(vTire), 0.5f});
                float kappa = (vTire - vLong) / denom;
                float alpha = std::atan2(vLat, std::max(std::abs(vLong), 0.5f));

                float combinedSlip = std::sqrt(kappa * kappa + alpha * alpha);
                w.slipRatio = kappa;
                w.slipAngle = alpha;

                // 4. PACEJKA TŘENÍ
                float baseMu     = w.onRim ? w.rimGripMu : w.gripMu;
                float loadFactor = std::max(0.5f, 1.0f - w.loadSensitivity * (normalForce / 5000.0f));
                float effMu      = baseMu * hit.surfaceGrip * loadFactor;

                float pacejkaFactor    = std::sin(w.pacejkaC * std::atan(w.pacejkaB * combinedSlip));
                float maxFrictionForce = effMu * normalForce * pacejkaFactor;

                float longForce = 0.0f;
                float latForce  = 0.0f;
                if (combinedSlip > 1e-4f) {
                    longForce = maxFrictionForce * (kappa / combinedSlip);
                    latForce  = -maxFrictionForce * (alpha / combinedSlip);
                }

                // Valivý odpor gumy
                // Valivý odpor gumy (jen velikost, směr vyřeší krok 5)
                totalResistTorque += w.rollingResistance * normalForce * dist;
                totalTireTorque += -longForce * dist;
                // Sečtení všech sil působících na náboj kola
                Vec3 pushDir = v_mul(hit.rayDir, -1.0f); // míří od bodu dotyku do středu kola!
                Vec3 fNormal = v_mul(pushDir, normalForce);
                Vec3 fLong   = v_mul(surfForward, longForce);
                Vec3 fLat    = v_mul(surfRight, latForce);
                totalForce   = v_add(totalForce, v_add(fNormal, v_add(fLong, fLat)));
            }
        }

        // 5. INTEGRACE ROTACE KOLA (omega + rotationAngle pro 3D model)
        // 5. INTEGRACE ROTACE KOLA (omega + rotationAngle pro 3D model)
        float invInertia = 1.0f / std::max(w.inertia, 1e-4f);
        float totalBrakeTorque = w.brakeTorque + totalResistTorque;

        // 1) Co by s kolem udělal samotný kontakt s asfaltem
        float omegaAfterTire = w.angularVelocity + (totalTireTorque * invInertia) * dt;

        // 2) Kolik otáček maximálně dokáže „sežrat“ brzda (+ valivý odpor)
        float maxBrakeDelta = (totalBrakeTorque * invInertia) * dt;

        if (fabsf(omegaAfterTire) <= maxBrakeDelta) {
            w.angularVelocity = 0.0f; // Brzda kolo drží natvrdo (statické tření)
        } else {
            // Brzda nestíhá -> jen kolo brzdí proti aktuálnímu směru otáčení
            w.angularVelocity = (omegaAfterTire > 0.0f)
                ? (omegaAfterTire - maxBrakeDelta)
                : (omegaAfterTire + maxBrakeDelta);
        }

        w.rotationAngle += w.angularVelocity * dt;
        constexpr float TWO_PI = 6.2831853f;
        if (w.rotationAngle >= TWO_PI) w.rotationAngle -= TWO_PI;
        if (w.rotationAngle < 0.0f)    w.rotationAngle += TWO_PI;

        // 6. APLIKACE SÍLY DO UZLU p1 A p2 (a += F / m)
        Vec3 forcePerHubNode = v_mul(totalForce, 0.5f);

        if (pt1.mass > 1e-4f) {
            float invM1Dt = (1.0f / pt1.mass) * dt;
            pt1.vx += forcePerHubNode.x * invM1Dt;
            pt1.vy += forcePerHubNode.y * invM1Dt;
            pt1.vz += forcePerHubNode.z * invM1Dt;
        }
        if (pt2.mass > 1e-4f) {
            float invM2Dt = (1.0f / pt2.mass) * dt;
            pt2.vx += forcePerHubNode.x * invM2Dt;
            pt2.vy += forcePerHubNode.y * invM2Dt;
            pt2.vz += forcePerHubNode.z * invM2Dt;
        }
    }
}
static void simulate_car_range(int begin, int end, float dt) {
    #ifdef time_measure
    Clock::duration sum_joints_icj{}, sum_joints{}, sum_wheels{}, sum_integ{};
    #endif
    for (int hovno = begin; hovno < end; hovno++) {
        cardata& carr = cars[hovno];
        const float fc = carr.force_clamp;
        for (int substep=0;substep<collision_skip_rate;substep++){
            #ifdef time_measure
            auto t0 = Clock::now();
            #endif
            // Vytáhneme si data před substep smyčku (nebo na její začátek)
            const int icj_cnt    = carr.icj_count;
            const int active_cnt = carr.active_joints_count;
            const joint_core*  __restrict jc  = carr.joints_core; // pokud je to std::vector; jinak jen carr.joints_core
            const joint_extra* __restrict je  = carr.joints_extra;
            point*             __restrict pts = carr.points;

            // 1. ICJ jointy (bez mrtvých proměnných fx, fy, fz a s 1x násobením pro dist)
            int ji = 0;
            for (; ji < icj_cnt; ji++) {
                const joint_core& j  = jc[ji];
                const joint_extra& jx = je[ji];
                point& a = pts[j.p1];
                point& b = pts[j.p2];

                float thresh = j.rest_len * (1.0f - jx.elastic_margin);

                float dx = b.x - a.x;
                float dy = b.y - a.y;
                float dz = b.z - a.z;
                float dist_sq = dx * dx + dy * dy + dz * dz;
                if (dist_sq > thresh * thresh || dist_sq < 1e-12f) continue;

                float q = 1.0f / sqrtf(dist_sq);
                float dist = dist_sq * q;
                float nx = dx * q;
                float ny = dy * q;
                float nz = dz * q;

                float fs = j.stiffness * (dist - j.rest_len);
                float fd = j.damping * ((b.vx - a.vx) * nx + (b.vy - a.vy) * ny + (b.vz - a.vz) * nz);
                float force = clamp(fs + fd, -fc, fc);

                float imp_a = force * a.dt_over_mass;
                float imp_b = force * b.dt_over_mass;

                a.vx += nx * imp_a;
                a.vy += ny * imp_a;
                a.vz += nz * imp_a;
                b.vx -= nx * imp_b;
                b.vy -= ny * imp_b;
                b.vz -= nz * imp_b;
            }
            #ifdef time_measure
            auto t05 = Clock::now();
            #endif
            // 2. Normální jointy (bez if větvení)
            for (; ji < active_cnt; ji++) {
                const joint_core& j = jc[ji];
                point& a = pts[j.p1];
                point& b = pts[j.p2];

                float dx = b.x - a.x;
                float dy = b.y - a.y;
                float dz = b.z - a.z;
                float dist_sq = dx * dx + dy * dy + dz * dz + 1e-12f;

                float q = 1.0f / sqrtf(dist_sq);
                float dist = dist_sq * q;
                float nx = dx * q;
                float ny = dy * q;
                float nz = dz * q;

                float fs = j.stiffness * (dist - j.rest_len);
                float fd = j.damping * ((b.vx - a.vx) * nx + (b.vy - a.vy) * ny + (b.vz - a.vz) * nz);
                float force = clamp(fs + fd, -fc, fc);

                float imp_a = force * a.dt_over_mass;
                float imp_b = force * b.dt_over_mass;

                a.vx += nx * imp_a;
                a.vy += ny * imp_a;
                a.vz += nz * imp_a;
                b.vx -= nx * imp_b;
                b.vy -= ny * imp_b;
                b.vz -= nz * imp_b;
            }
            #ifdef time_measure
            auto t1 = Clock::now();
            #endif
            simulate_wheels(carr, dt);
            #ifdef time_measure
            auto t2 = Clock::now();
            #endif

            for (int i = 0; i < carr.points_count; i++) {
                point &p = carr.points[i];
                p.vy -= 9.81f * dt;
                p.x += p.vx * dt;
                p.y += p.vy * dt;
                p.z += p.vz * dt;
            }


            float ef=carr.engine_force;
            apply_force_dir(carr.points[carr.wheel_LB], carr.points[carr.wheel_LF], ef, dt);
            apply_force_dir(carr.points[carr.wheel_RB], carr.points[carr.wheel_RF], ef, dt);
            #ifdef time_measure
            auto t3 = Clock::now();
            sum_joints_icj += (t05 - t0);
            sum_joints += (t1 - t05);
            sum_wheels += (t2 - t1);
            sum_integ  += (t3 - t2);
            #endif
        }






        for (auto& w:carr.wheels){
            if (carr.rucka){
                w.brakeTorque=20000.0f;
            } else {
                w.brakeTorque=0.0f;
            }
        }
        update_wheel_raycasts(carr,carr.x_shift, carr.z_shift);
        carr.breaking_score = 0.0f;
        float vp=carr.volant_pos;
        for (int i = carr.icj_count; i < carr.active_joints_count; i++) { //icj are skipped
            joint_core &jc = carr.joints_core[i];
            joint_extra &je = carr.joints_extra[i];
            point &a = carr.points[jc.p1];
            point &b = carr.points[jc.p2];
            if (carr.steering_type==0){
                if (je.attribute == 5) {
                    jc.rest_len = je.default_rest_len - (je.default_rest_len * vp * carr.max_steer);
                }
                if (je.attribute == 6) {
                    jc.rest_len = je.default_rest_len + (je.default_rest_len * vp * carr.max_steer);
                }
            }
            float dx = b.x - a.x;
            float dy = b.y - a.y;
            float dz = b.z - a.z;
            float dist = sqrtf(dx * dx + dy * dy + dz * dz);
            if (dist < (jc.rest_len - jc.rest_len * je.elastic_margin) && je.elastic_margin != 1.0f) {
                if (je.snap) {
                    deactivate_joint(carr, i);
                    i--;
                    continue;
                } else {
                    jc.rest_len = dist + dist * je.elastic_margin;
                }
            } else if (dist > (jc.rest_len + jc.rest_len * je.elastic_margin) && je.elastic_margin != 1.0f) {
                if (je.snap) {
                    deactivate_joint(carr, i);
                    i--;
                    continue;
                } else {
                    jc.rest_len = dist - jc.rest_len * je.elastic_margin;
                }
            }
            carr.breaking_score += get_joint_damage_score(je.default_rest_len, jc.rest_len);
        }
        if (carr.steering_type==1){
            apply_force_dir(carr.points[carr.wheel_LB], carr.points[carr.wheel_LF], carr.steer_speed*vp, dt);
            apply_force_dir(carr.points[carr.wheel_RB], carr.points[carr.wheel_RF], -carr.steer_speed*vp, dt);
        }
        carr.breaking_score /= (float)std::max(1, carr.active_joints_count);


        for (int i = 0; i < carr.points_count; i++) {
            point &p = carr.points[i];
            if (p.collide) {
                calculate_terrain_collisions(p, dt);
                calculate_OBB_collisions(p, dt, carr.x_shift, carr.z_shift);
            }
            p.oldx = p.x;
            p.oldy = p.y;
            p.oldz = p.z;
        }
        if (cars.size()!=1){
            for (int i = 0; i < carr.col_faces_count; i++) {
                face& f = carr.col_faces[i];
                compute_normal(carr.points[f.vertices[0]], carr.points[f.vertices[1]], carr.points[f.vertices[2]], f.nx, f.ny, f.nz);
            }
        }

        for (int bx = 0; bx < carr.balls_count; bx++) {
            ball& b = carr.balls[bx];
            point& p = carr.points[b.p];
            float current_h = get_heightmap_height(p.x, p.z);
            if (p.y - b.radius < current_h) {
                p.y = current_h + b.radius;
                float eps = 0.1f;
                float h_x = get_heightmap_height(p.x + eps, p.z) - get_heightmap_height(p.x - eps, p.z);
                float h_z = get_heightmap_height(p.x, p.z + eps) - get_heightmap_height(p.x, p.z - eps);
                float gravity_constant = 9.8f;
                float accel_x = -h_x * gravity_constant;
                float accel_z = -h_z * gravity_constant;
                p.vx += accel_x;
                p.vz += accel_z;
                if (p.vy < 0.0f) p.vy *= -0.01f;
                float friction_coeff = 0.02f*collision_skip_rate;
                float drag = 1.0f - (friction_coeff / p.mass);
                p.vx *= drag;
                p.vz *= drag;
            }
        }

        calculate_bounding_aabb(carr);
    }

    #ifdef time_measure

    // až po skončení benchmarku (průměr na 1 průchod smyčky):
    float num_calls=(end-begin);
    double avg_joints_icj_us = std::chrono::duration<double, std::micro>(sum_joints_icj).count() / num_calls;
    double avg_joints_us = std::chrono::duration<double, std::micro>(sum_joints).count() / num_calls;
    double avg_wheels_us = std::chrono::duration<double, std::micro>(sum_wheels).count() / num_calls;
    double avg_integ_us  = std::chrono::duration<double, std::micro>(sum_integ).count() / num_calls;
    double sum=avg_joints_icj_us+avg_joints_us+avg_integ_us+avg_wheels_us;
    printf("simulate car range:\n\ticj: %.1f\n\tjoints %.1f\n\tinteg: %.1f\n\twheels: %.1f us\n\tSUM: %.1f\n", avg_joints_icj_us,avg_joints_us,avg_integ_us,avg_wheels_us,sum);
    #endif
}
static void ensure_physics_workers(int worker_count) {
    if (worker_count <= 0) {
        if (!physics_thread_pool.empty()) {
            for (auto& worker : physics_workers) {
                if (worker) worker->stop.store(true);
            }
            for (auto& thread : physics_thread_pool) {
                if (thread.joinable()) thread.join();
            }
            physics_workers.clear();
            physics_thread_pool.clear();
        }
        return;
    }

    if ((int)physics_workers.size() == worker_count) return;

    if (!physics_thread_pool.empty()) {
        for (auto& worker : physics_workers) {
            if (worker) worker->stop.store(true);
        }
        for (auto& thread : physics_thread_pool) {
            if (thread.joinable()) thread.join();
        }
        physics_workers.clear();
        physics_thread_pool.clear();
    }

    physics_workers.resize(worker_count);
    for (int i = 0; i < worker_count; ++i) {
        physics_workers[i] = std::make_unique<PhysicsWorkerState>();
    }
    physics_thread_pool.reserve(worker_count);

    for (int i = 0; i < worker_count; ++i) {
        physics_thread_pool.emplace_back([i]() {
            while (!physics_workers[i]->stop.load()) {
                if (!physics_workers[i]->ready.load()) {
                    std::this_thread::yield();
                    continue;
                }

                physics_workers[i]->ready.store(false); // přesunuto sem

                simulate_car_range(
                    physics_workers[i]->begin.load(),
                    physics_workers[i]->end.load(),
                    step_dt
                );

                physics_workers[i]->finished.store(true);
            }
        });
    }
}
static void assign_physics_ranges(int worker_count) {
    int car_count = (int)cars.size();
    int helper_count = worker_count - 1;
    if (helper_count <= 0 || car_count <= 1) {
        simulate_car_range(0, car_count, step_dt);
        return;
    }

    int begin = 0;
    for (int w = 0; w < helper_count; ++w) {
        int remaining = car_count - begin;
        int end = begin + std::max(1, remaining / (worker_count - w));
        if (end > car_count) end = car_count;

        physics_workers[w]->begin.store(begin);
        physics_workers[w]->end.store(end);
        physics_workers[w]->finished.store(false);
        physics_workers[w]->ready.store(true);

        begin = end;
    }

    // Zbytek aut spočítá přímo hlavní vlákno paralelně s pomocnými vlákny
    int main_begin = begin;
    if (main_begin < car_count) {
        simulate_car_range(main_begin, car_count, step_dt);
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(8);
    for (int w = 0; w < helper_count; ++w) {
        while (!physics_workers[w]->finished.load()) {
            std::this_thread::yield();

            if (std::chrono::steady_clock::now() > deadline) {
                for (int reset_w = 0; reset_w < helper_count; ++reset_w) {
                    if (physics_workers[reset_w]) {
                        physics_workers[reset_w]->stop.store(true);
                        physics_workers[reset_w]->ready.store(false);
                        physics_workers[reset_w]->finished.store(true);
                    }
                }
                for (auto& thread : physics_thread_pool) {
                    if (thread.joinable()) thread.join();
                }
                physics_workers.clear();
                physics_thread_pool.clear();
                simulate_car_range(0, main_begin, step_dt);
                return;
            }
        }
    }
}
float get_joint_damage_score(float L_default, float L_rest) {
    // 1. Zjistíme absolutní rozdíl (o kolik metrů se to natáhlo/zkrátilo)
    float diff = fabsf(L_rest - L_default);

    // 2. Definujeme, co je "kritická mez" (cim menci, tim vetsi cisla score)
    float limit = L_default * 0.001f; 

    // 3. Score: Kolikrát se do toho rozdílu vejde ten limit
    // Pokud je výsledek 5.0, znamená to, že se to ohnulo 5x víc, než by mělo.
    return diff / limit;
}
bool isPointInTriangle(float px, float pz, float x1, float z1, float x2, float z2, float x3, float z3) {
    float det = (z2 - z3) * (x1 - x3) + (x3 - x2) * (z1 - z3);
    float l1 = ((z2 - z3) * (px - x3) + (x3 - x2) * (pz - z3)) / det;
    float l2 = ((z3 - z1) * (px - x3) + (x1 - x3) * (pz - z3)) / det;
    float l3 = 1.0f - l1 - l2;
    return l1 >= -0.001f && l2 >= -0.001f && l3 >= -0.001f; // S malou tolerancí
}
Vec3 face_normal(const Vec3& A, const Vec3& B, const Vec3& C, const Vec3& D) {
    Vec3 AB = subtract(B, A);
    Vec3 AC = subtract(C, A);
    Vec3 n = cross(AB, AC);
    float len = sqrtf(lengthSq(n));
    if (len < 1e-6) return {0.0f, 1.0f, 0.0f};
    n = multiply(n, 1.0f / len);
    // Otestujeme, zda D leží na straně normály
    if (dot(subtract(D, A), n) < 0.0f) {
        n = multiply(n, -1.0f);
    }
    return n;
}
void barycentric(const Vec3& P, const Vec3& A, const Vec3& B, const Vec3& C, float& u, float& v, float& w) {
    Vec3 v0 = subtract(B, A);
    Vec3 v1 = subtract(C, A);
    Vec3 v2 = subtract(P, A);
    
    float d00 = dot(v0, v0);
    float d01 = dot(v0, v1);
    float d11 = dot(v1, v1);
    float d20 = dot(v2, v0);
    float d21 = dot(v2, v1);
    
    float denom = d00 * d11 - d01 * d01;
    if (fabs(denom) < 1e-6) {
        u = v = w = 1.0f / 3.0f;
        return;
    }
    v = (d11 * d20 - d01 * d21) / denom;
    w = (d00 * d21 - d01 * d20) / denom;
    u = 1.0f - v - w;
}
bool raycast(point p, point p1, point p2, point p3, Vec3 dir){
    return ray_triangle_intersection(p,p1,p2,p3,dir).hit;
}
void calculate_ballz_collisions_point(point& p, int this_car_ind){
    // ballz
    for (int indian = 0; indian < cars.size(); indian++) {
        if (indian == this_car_ind) continue;
        cardata& car = cars[indian];
        for (int bi = 0; bi < car.balls_count; bi++) {
            ball& b = car.balls[bi];
            point& bp = car.points[b.p];

            float dx = p.x - bp.x;
            float dy = p.y - bp.y;
            float dz = p.z - bp.z;
            float dist = sqrtf(dx*dx + dy*dy + dz*dz);

            if (dist < b.radius && dist > 1e-6f) {
                // Push point out of ball
                float penetration = b.radius - dist;
                float nx = dx / dist;
                float ny = dy / dist;
                float nz = dz / dist;

                // Separate positions by mass ratio
                float total_mass = p.mass + bp.mass;
                float ratio_p  = bp.mass / total_mass;
                float ratio_bp = p.mass  / total_mass;

                p.x  += nx * penetration * ratio_p;
                p.y  += ny * penetration * ratio_p;
                p.z  += nz * penetration * ratio_p;
                bp.x -= nx * penetration * ratio_bp;
                bp.y -= ny * penetration * ratio_bp;
                bp.z -= nz * penetration * ratio_bp;

                // Relative velocity along normal
                float rvx = p.vx - bp.vx;
                float rvy = p.vy - bp.vy;
                float rvz = p.vz - bp.vz;
                float relVelN = rvx*nx + rvy*ny + rvz*nz;

                // Only resolve if approaching
                if (relVelN < 0.0f) {
                    float restitution = 0.8f;
                    float impulse = -(1.0f + restitution) * relVelN / total_mass;

                    p.vx  += impulse * bp.mass * nx;
                    p.vy  += impulse * bp.mass * ny;
                    p.vz  += impulse * bp.mass * nz;
                    bp.vx -= impulse * p.mass  * nx;
                    bp.vy -= impulse * p.mass  * ny;
                    bp.vz -= impulse * p.mass  * nz;
                }
            }
        }
    }
}
point get_closest_point_on_triangle(const point& p, const point& a, const point& b, const point& c) {
    float ab_x = b.x - a.x, ab_y = b.y - a.y, ab_z = b.z - a.z;
    float ac_x = c.x - a.x, ac_y = c.y - a.y, ac_z = c.z - a.z;
    float ap_x = p.x - a.x, ap_y = p.y - a.y, ap_z = p.z - a.z;

    float d1 = ab_x * ap_x + ab_y * ap_y + ab_z * ap_z;
    float d2 = ac_x * ap_x + ac_y * ap_y + ac_z * ap_z;
    if (d1 <= 0.0f && d2 <= 0.0f) return a;

    float bp_x = p.x - b.x, bp_y = p.y - b.y, bp_z = p.z - b.z;
    float d3 = ab_x * bp_x + ab_y * bp_y + ab_z * bp_z;
    float d4 = ac_x * bp_x + ac_y * bp_y + ac_z * bp_z;
    if (d3 >= 0.0f && d4 <= d3) return b;

    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        float v = d1 / (d1 - d3);
        point res;
        res.x = a.x + v * ab_x; res.y = a.y + v * ab_y; res.z = a.z + v * ab_z;
        return res;
    }

    float cp_x = p.x - c.x, cp_y = p.y - c.y, cp_z = p.z - c.z;
    float d5 = ab_x * cp_x + ab_y * cp_y + ab_z * cp_z;
    float d6 = ac_x * cp_x + ac_y * cp_y + ac_z * cp_z;
    if (d6 >= 0.0f && d5 <= d6) return c;

    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        float w = d2 / (d2 - d6);
        point res;
        res.x = a.x + w * ac_x; res.y = a.y + w * ac_y; res.z = a.z + w * ac_z;
        return res;
    }

    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        point res;
        res.x = b.x + w * (c.x - b.x); 
        res.y = b.y + w * (c.y - b.y); 
        res.z = b.z + w * (c.z - b.z);
        return res;
    }

    float denom = 1.0f / (va + vb + vc);
    float v_in = vb * denom;
    float w_in = vc * denom;
    point res;
    res.x = a.x + ab_x * v_in + ac_x * w_in;
    res.y = a.y + ab_y * v_in + ac_y * w_in;
    res.z = a.z + ab_z * v_in + ac_z * w_in;
    return res;
}
void calculate_ballz_collisions(int this_car_ind) {
    cardata& my_car = cars[this_car_ind];

    // Projít všechny koule NAŠEHO auta
    for (int bi = 0; bi < my_car.balls_count; bi++) {
        ball& b = my_car.balls[bi];
        point& bp = my_car.points[b.p]; // Střed koule

        // Projít všechna OSTATNÍ auta
        for (int indian = 0; indian < cars.size(); indian++) {
            if (indian == this_car_ind) continue;
            cardata& other_car = cars[indian];

            // Projít všechny trojúhelníky (col_faces) OSTATNÍHO auta
            for (int fi = 0; fi < other_car.col_faces_count; fi++) {
                auto& face = other_car.col_faces[fi];
                point& v0 = other_car.points[face.vertices[0]];
                point& v1 = other_car.points[face.vertices[1]];
                point& v2 = other_car.points[face.vertices[2]];

                // 1. Najdeme nejbližší bod na trojúhelníku vzhledem ke středu koule (bp)
                point closest = get_closest_point_on_triangle(bp, v0, v1, v2);

                float dx = bp.x - closest.x;
                float dy = bp.y - closest.y;
                float dz = bp.z - closest.z;
                float dist_sq = dx*dx + dy*dy + dz*dz;

                // 2. Test kolize s poloměrem koule
                if (dist_sq < b.radius * b.radius && dist_sq > 1e-12f) {
                    float dist = sqrtf(dist_sq);
                    float penetration = b.radius - dist;

                    // Normála od trojúhelníku ke středu koule
                    float nx = dx / dist;
                    float ny = dy / dist;
                    float nz = dz / dist;

                    // Hmotnost trojúhelníku je součet jeho 3 vrcholů
                    float tri_mass = v0.mass + v1.mass + v2.mass;
                    float total_mass = bp.mass + tri_mass;

                    float ratio_ball = tri_mass / total_mass;
                    float ratio_tri  = bp.mass  / total_mass;

                    // --- POSUN (Odsunutí z průniku) ---
                    // Koule se posune ven
                    bp.x += nx * penetration * ratio_ball;
                    bp.y += ny * penetration * ratio_ball;
                    bp.z += nz * penetration * ratio_ball;

                    // Vrcholy trojúhelníku se odtlačí zpět (rozděleno na 3 díly)
                    float tri_push = (penetration * ratio_tri) / 3.0f;
                    v0.x -= nx * tri_push; v0.y -= ny * tri_push; v0.z -= nz * tri_push;
                    v1.x -= nx * tri_push; v1.y -= ny * tri_push; v1.z -= nz * tri_push;
                    v2.x -= nx * tri_push; v2.y -= ny * tri_push; v2.z -= nz * tri_push;

                    // --- ODRAZ (Impuls rychlosti) ---
                    float tri_vx = (v0.vx + v1.vx + v2.vx) / 3.0f;
                    float tri_vy = (v0.vy + v1.vy + v2.vy) / 3.0f;
                    float tri_vz = (v0.vz + v1.vz + v2.vz) / 3.0f;

                    float rvx = bp.vx - tri_vx;
                    float rvy = bp.vy - tri_vy;
                    float rvz = bp.vz - tri_vz;
                    float relVelN = rvx*nx + rvy*ny + rvz*nz;

                    if (relVelN < 0.0f) {
                        float restitution = 0.6f;
                        float impulse = -(1.0f + restitution) * relVelN / total_mass;

                        // Změna rychlosti koule
                        bp.vx += impulse * tri_mass * nx;
                        bp.vy += impulse * tri_mass * ny;
                        bp.vz += impulse * tri_mass * nz;

                        // Změna rychlostí vrcholů trojúhelníku
                        float tri_impulse = (impulse * bp.mass) / 3.0f;
                        v0.vx -= tri_impulse * nx; v0.vy -= tri_impulse * ny; v0.vz -= tri_impulse * nz;
                        v1.vx -= tri_impulse * nx; v1.vy -= tri_impulse * ny; v1.vz -= tri_impulse * nz;
                        v2.vx -= tri_impulse * nx; v2.vy -= tri_impulse * ny; v2.vz -= tri_impulse * nz;
                    }
                }
            }
        }
    }
}
void calculate_terrain_collisions(point& p, float dt){
    if (p.y <= get_heightmap_height(p.x,p.z)) {
        p.y = get_heightmap_height(p.x,p.z);

        // odraz
        if (p.vy < 0) p.vy *= -0.5f;

        // ==== TŘENÍ O ZEM ====
        float friction=0.0f;
        if (p.group==1){
            friction = 3000.0f;   //  hlavní slider (zkoušej 2–20)
        } else  if (p.group==0){
            friction = 1000.0f;   //  hlavní slider (zkoušej 2–20)
        }
        float vxz_len = sqrtf(p.vx*p.vx + p.vz*p.vz);
        if (vxz_len > 0.0001f) {
            float drop = friction * dt * collision_skip_rate;

            // suché tření – nikdy nejde do opačnýho směru
            float new_len = vxz_len - drop;
            if (new_len < 0) new_len = 0;

            float k = new_len / vxz_len;
            p.vx *= k;
            p.vz *= k;
        }
    }
    if (p.x >= (float)MAP_SIZE) {
        p.x = (float)MAP_SIZE;
        p.vx *= -0.5f;
    }
    if (p.z >= (float)MAP_SIZE) {
        p.z = (float)MAP_SIZE;
        p.vz *= -0.5f;
    }
}
inline OBBHit query_OBB_collision(float px, float py, float pz, float x_shift, float z_shift) {
    OBBHit result;
    checked_collision_boxes = 0;

    float world_x = px + x_shift;
    float world_z = pz + z_shift;

    constexpr int SUBS_PER_CHUNK = CHUNK_SIZE / OBB_SUBCHUNK_FRACTION;
    int MAX_SUBS = CHUNKS_SIZE * SUBS_PER_CHUNK;

    // Globální index subchunku (velikost jednoho subchunku je OBB_SUBCHUNK_FRACTION)
    int center_gx = (int)floorf(world_x / (float)OBB_SUBCHUNK_FRACTION);
    int center_gz = (int)floorf(world_z / (float)OBB_SUBCHUNK_FRACTION);

    for (int gz = center_gz - 1; gz <= center_gz + 1; gz++) {
        if (gz < 0 || gz >= MAX_SUBS) continue;
        int chz   = gz / SUBS_PER_CHUNK;
        int sub_z = gz % SUBS_PER_CHUNK;

        for (int gx = center_gx - 1; gx <= center_gx + 1; gx++) {
            if (gx < 0 || gx >= MAX_SUBS) continue;
            int chx   = gx / SUBS_PER_CHUNK;
            int sub_x = gx % SUBS_PER_CHUNK;

            chunk* target = chunks[chz][chx];
            if (!target) continue;

            // Zkontroluj případně názvy polí v obb_subchunk (boxes / box_count)
            const obb_subchunk& sub = target->obb_subchunks[sub_z][sub_x];

            for (int i = 0; i < sub.collision_boxes.size(); i++) {
                const collision_box& b = sub.collision_boxes[i];

                // 1. RELATIVE POSITION + EARLY EXIT (Sféra)
                float dx = world_x - b.cx;
                float dy = py - b.cy;
                float dz = world_z - b.cz;
                if ((dx * dx + dy * dy + dz * dz) > b.max_r * b.max_r) continue;
                checked_collision_boxes++;

                // 2. TRANSFORM TO LOCAL SPACE
                float tx = dx * b.m0 + dy * b.m1 + dz * b.m2;
                float ty = dx * b.m3 + dy * b.m4 + dz * b.m5;
                float tz = dx * b.m6 + dy * b.m7 + dz * b.m8;

                // 3. AABB TEST v Local Space
                if (fabsf(tx) < b.hx && fabsf(ty) < b.hy && fabsf(tz) < b.hz) {
                    float adx = b.hx - fabsf(tx);
                    float ady = b.hy - fabsf(ty);
                    float adz = b.hz - fabsf(tz);

                    Vec3 localNormal = {0.0f, 0.0f, 0.0f};
                    float bias = 0.001f;

                    if (ady < adx + bias && ady < adz + bias) {
                        float sign = (ty > 0.0f) ? 1.0f : -1.0f;
                        ty = sign * b.hy;
                        localNormal.y = sign;
                        result.hitAxis = 1;
                    } else if (adx < adz) {
                        float sign = (tx > 0.0f) ? 1.0f : -1.0f;
                        tx = sign * b.hx;
                        localNormal.x = sign;
                        result.hitAxis = 0;
                    } else {
                        float sign = (tz > 0.0f) ? 1.0f : -1.0f;
                        tz = sign * b.hz;
                        localNormal.z = sign;
                        result.hitAxis = 2;
                    }

                    // 4. TRANSFORM BACK TO WORLD SPACE
                    result.hit      = true;
                    result.box      = &b;
                    result.friction = b.friction;

                    result.surfPoint = {
                        (tx * b.im0 + ty * b.im1 + tz * b.im2) + b.cx - x_shift,
                        (tx * b.im3 + ty * b.im4 + tz * b.im5) + b.cy,
                        (tx * b.im6 + ty * b.im7 + tz * b.im8) + b.cz - z_shift
                    };

                    result.normal = v_norm({
                        localNormal.x * b.im0 + localNormal.y * b.im1 + localNormal.z * b.im2,
                        localNormal.x * b.im3 + localNormal.y * b.im4 + localNormal.z * b.im5,
                        localNormal.x * b.im6 + localNormal.y * b.im7 + localNormal.z * b.im8
                    });

                    return result; // Hit found
                }
            }
        }
    }

    return result;
}
void calculate_OBB_collisions(point& p, float dt, float x_shift, float z_shift) {
    OBBHit hit = query_OBB_collision(p.x, p.y, p.z, x_shift, z_shift);
    if (!hit.hit) return;

    const collision_box& b = *hit.box;
    float bounce = -0.5f;

    // Transformace rychlosti do Local Space
    float lvx = p.vx * b.m0 + p.vy * b.m1 + p.vz * b.m2;
    float lvy = p.vx * b.m3 + p.vy * b.m4 + p.vz * b.m5;
    float lvz = p.vx * b.m6 + p.vy * b.m7 + p.vz * b.m8;

    float friction = (p.group == 1) ? 0.2f : 0.9f;
    friction = clamp(friction + hit.friction, 0.0f, 1.0f);

    if (hit.hitAxis == 1) {
        lvy *= bounce;
        float skip_factor = (float)collision_skip_rate;
        float actual_friction = powf(friction, skip_factor);
        lvx *= actual_friction;
        lvz *= actual_friction;
    } else if (hit.hitAxis == 0) {
        lvx *= bounce;
        lvy *= friction;
        lvz *= friction;
    } else {
        lvz *= bounce;
        lvx *= friction;
        lvy *= friction;
    }

    // Transformace rychlosti zpět do World Space + dosazení pozice z OBBHit
    p.vx = lvx * b.im0 + lvy * b.im1 + lvz * b.im2;
    p.vy = lvx * b.im3 + lvy * b.im4 + lvz * b.im5;
    p.vz = lvx * b.im6 + lvy * b.im7 + lvz * b.im8;

    p.x = hit.surfPoint.x;
    p.y = hit.surfPoint.y;
    p.z = hit.surfPoint.z;
}
void calculate_bounding_sphere(cardata& car) {
    float max_dist = 0;
    for (int i = 0; i < car.points_count; i++) {
        float dx = car.points[i].x - car.pos_x;
        float dy = car.points[i].y - car.pos_y;
        float dz = car.points[i].z - car.pos_z;
        float dist = dx*dx + dy*dy + dz*dz;
        if (dist > max_dist) max_dist = dist;
    }
    car.bound = sqrtf(max_dist);
}
void calculate_bounding_aabb(cardata& car) {
    if (car.points_count <= 0) {
        car.bounds_min_x = car.bounds_max_x = car.pos_x;
        car.bounds_min_y = car.bounds_max_y = car.pos_y;
        car.bounds_min_z = car.bounds_max_z = car.pos_z;
        return;
    }

    bool found_point = false;
    for (int i = 0; i < car.points_count; ++i) {
        const point& p = car.points[i];

        if (!found_point) {
            car.bounds_min_x = car.bounds_max_x = p.x;
            car.bounds_min_y = car.bounds_max_y = p.y;
            car.bounds_min_z = car.bounds_max_z = p.z;
            found_point = true;
            continue;
        }

        car.bounds_min_x = std::min(car.bounds_min_x, p.x);
        car.bounds_min_y = std::min(car.bounds_min_y, p.y);
        car.bounds_min_z = std::min(car.bounds_min_z, p.z);
        car.bounds_max_x = std::max(car.bounds_max_x, p.x);
        car.bounds_max_y = std::max(car.bounds_max_y, p.y);
        car.bounds_max_z = std::max(car.bounds_max_z, p.z);
    }

    if (!found_point) {
        car.bounds_min_x = car.bounds_max_x = car.pos_x;
        car.bounds_min_y = car.bounds_max_y = car.pos_y;
        car.bounds_min_z = car.bounds_max_z = car.pos_z;
    }
}
inline void process_shift(cardata& car){
    // Určíme, co je teď hlavní "střed" světa (buď auto, nebo kamera)

    float shift_val_x = 0.0f;
    float shift_val_z = 0.0f;

    // Kontrola X hranice (kladná i záporná!)
    if (car.pos_x > shift_interval) shift_val_x = -shift_interval;
    else if (car.pos_x < 0.0f) shift_val_x = shift_interval;

    // Kontrola Z hranice
    if (car.pos_z > shift_interval) shift_val_z = -shift_interval;
    else if (car.pos_z < 0.0f) shift_val_z = shift_interval;

    // 3. POKUD DOŠLO K PŘEKROČENÍ, POSUNEME VŠECHNO NAJEDNOU
    if (shift_val_x != 0.0f || shift_val_z != 0.0f) {
    
        // Posuneme globální posun mapy (pro rendering)
        car.x_shift -= shift_val_x; // Pozor na znaménka podle tvého rend_map_terrain
        car.z_shift -= shift_val_z;

        // Posuneme kameru
        x_pos += shift_val_x;
        z_pos += shift_val_z;

        // Posuneme auto (střed i všechny body)
        cars[driving_car].pos_x += shift_val_x;
        cars[driving_car].pos_z += shift_val_z;
        for (int i = 0; i < cars[driving_car].points_count; i++) {
            cars[driving_car].points[i].x += shift_val_x;
            cars[driving_car].points[i].oldx += shift_val_x;
            cars[driving_car].points[i].z += shift_val_z;
            cars[driving_car].points[i].oldz += shift_val_z;
        }
        
    }
}
void step_simulation() {
    auto next_tick = Clock::now();
    static int steps_since_last_passed = 0;
    auto perf_window_start = Clock::now();
    double perf_target_sec = 0.0;
    while (true){
        step_dt=1.0f/(float)(SIMULATION_FREQ);



        if (carb.fyz_stop.load()){
            break;
        }
        if (carb.pause_requested.load()) {
            carb.fyz_paused.store(true);
            while (carb.pause_requested.load()) {
                SDL_Delay(20);
            }
            carb.fyz_paused.store(false);
            next_tick = Clock::now();
            perf_window_start = next_tick; // <--- reset okna po pauze, ať pauza nespadne do lagu
            perf_target_sec = 0.0;         // <---
        }

        // 2. Spočítáme délku jednoho reálného kroku s ohledem na slomo
        float slowness = std::max(0.1f, carb.slomo_slowness.load());
        double real_step_sec = (double)(step_dt * collision_skip_rate) * (double)slowness;
        auto step_dur = std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(real_step_sec)
        );

        auto now = Clock::now();

        // 3. Pokud jsme napřed (jsme rychlejší než real-time), počkáme
        if (now < next_tick) {
            auto wait_time = next_tick - now;
            if (wait_time > std::chrono::milliseconds(2)) {
                std::this_thread::sleep_for(wait_time - std::chrono::milliseconds(1));
            } else {
                std::this_thread::yield();
            }
            continue;
        }

        // 4. Ochrana proti spirále smrti: max 5 kroků na dohnání
        auto max_lag = step_dur * 5;
        if (now - next_tick > max_lag) {
            next_tick = now - max_lag;
        }
        next_tick += step_dur;

        // 5. Měření, jestli fyzika stíhá (nezávislé na slomo) <---
        perf_target_sec += real_step_sec;
        double perf_wall_sec = std::chrono::duration<double>(now - perf_window_start).count();
        if (perf_wall_sec >=3.0f) {
            float factor = (float)(perf_target_sec / perf_wall_sec);
            if (factor > 1.0f) factor = 1.0f; // ořez drobných výkyvů při dobíhání
            carb.nestiham_factor.store(factor);
            perf_window_start = now;
            perf_target_sec = 0.0;
        }




        static int steps_since_last_passed=0;
        steps_since_last_passed++;
        if (!(carb.has_new_data.load())){
            //pass data to buffer
            int ind=carb.fysics_idx;
            for (int hovno=0;hovno<cars.size();hovno++){
                cardata& carr=cars[hovno];
                carr.pos_x = 0.0f;
                carr.pos_y = 0.0f;
                carr.pos_z = 0.0f;
                for (int i = 0; i < carr.points_count; i++) {
                    point &p = carr.points[i];
                    carr.pos_x += p.x;
                    carr.pos_y += p.y;
                    carr.pos_z += p.z;
                    carb.cars[ind][hovno].points[i].x=p.x;
                    carb.cars[ind][hovno].points[i].y=p.y;
                    carb.cars[ind][hovno].points[i].z=p.z;
                }
                if (debug.debug_enabled.load()){
                    for (int i=0;i<carr.joints_count;i++){
                        carb.cars[ind][hovno].joints_core[i]=carr.joints_core[i];
                        carb.cars[ind][hovno].joints_extra[i]=carr.joints_extra[i];
                    }
                }
                carr.pos_x /= (float)std::max(1, carr.points_count);
                carr.pos_y /= (float)std::max(1, carr.points_count);
                carr.pos_z /= (float)std::max(1, carr.points_count);
                float dx = carr.pos_x - carr.oldx;
                float dy = carr.pos_y - carr.oldy;
                float dz = carr.pos_z - carr.oldz;
                float distance = sqrtf(dx*dx + dy*dy + dz*dz);
                carr.velocity = (distance / (step_dt*collision_skip_rate)) * 3.6f/(float)steps_since_last_passed;
                carb.cars[ind][hovno].velocity=carr.velocity;
                carb.cars[ind][hovno].pos_x=carr.pos_x;
                carb.cars[ind][hovno].pos_y=carr.pos_y;
                carb.cars[ind][hovno].pos_z=carr.pos_z;
                carb.cars[ind][hovno].breaking_score=carr.breaking_score;
                carr.oldx=carr.pos_x;
                carr.oldy=carr.pos_y;
                carr.oldz=carr.pos_z;
            }
            carb.fysics_idx=carb.ready_idx.load();
            carb.ready_idx.store(ind);
            carb.has_new_data.store(true);
            steps_since_last_passed=0;


            if (driving_car >= 0 && driving_car < cars.size()) {
                cars[driving_car].volant_pos = player_input.volant_pos.load();
                cars[driving_car].engine_force = player_input.engine_force.load();
                cars[driving_car].rucka = player_input.rucka.load();
            }
            if (cars.size() >= 2) {
                int p2_idx = (driving_car == 1) ? 0 : 1;
                cars[p2_idx].volant_pos = player2_input.volant_pos.load();
                cars[p2_idx].engine_force = player2_input.engine_force.load();
                cars[p2_idx].rucka = player2_input.rucka.load();
            }
        }







        if (debug.enable_motion_amp){ //is ran here to ensure it running only when fysics steps are being made
            for (int meh = 0; meh < (int)cars.size(); meh++) {
                for (int i=0;i<MAX_PARTS;i++){
                    cars[meh].debug_last_poses[i].x=cars[meh].points[i].x;
                    cars[meh].debug_last_poses[i].y=cars[meh].points[i].y;
                    cars[meh].debug_last_poses[i].z=cars[meh].points[i].z;
                }
            }
        }
        if ((int)cars.size() >= 3) {
            int worker_count = std::min((int)cars.size(), max_simulation_threads);
            if (worker_count <= 1) {
                simulate_car_range(0, (int)cars.size(), step_dt);
            } else {
                ensure_physics_workers(worker_count - 1);
                assign_physics_ranges(worker_count);
            }
        } else {
            simulate_car_range(0, (int)cars.size(), step_dt);
        }

        for (int c = 0; c < (int)cars.size(); ++c) {
            cardata& carr = cars[c];
            for (int p_idx = 0; p_idx < carr.points_count; ++p_idx) {
                point& p = carr.points[p_idx];
                if (p.collide) {
                    calculate_ballz_collisions_point(p, c);
                }
            }
            calculate_ballz_collisions(c);
        }
        for (int cc = 0; cc < (int)cars.size(); ++cc) {
            for (int c = 0; c < (int)cars.size(); ++c) {
                if (c==cc){continue;}
                cardata& carr = cars[c];


                cardata& carrr = cars[cc];
                const float collision_margin = 0.1f;
                if (carr.bounds_max_x + collision_margin < carrr.bounds_min_x ||
                    carrr.bounds_max_x + collision_margin < carr.bounds_min_x ||
                    carr.bounds_max_y + collision_margin < carrr.bounds_min_y ||
                    carrr.bounds_max_y + collision_margin < carr.bounds_min_y ||
                    carr.bounds_max_z + collision_margin < carrr.bounds_min_z ||
                    carrr.bounds_max_z + collision_margin < carr.bounds_min_z) {
                    continue;
                }
                #ifdef time_measure
                auto t0 = Clock::now();
                #endif
                for (int p_idx = 0; p_idx < carr.points_count; ++p_idx) {
                    point& p = carr.points[p_idx];
                    if (p.collide) {
                        calculate_softsoft_collisions(p, c, cc, step_dt);
                    }
                }
                #ifdef time_measure
                auto t1 = Clock::now();
                double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
                printf("softsoft: %.3f ms\n", ms);
                #endif
            }
        }
    }
    ensure_physics_workers(0);
}
void update_collision_box(collision_box& b) {
    // 1. Střed a poloviční rozměry (jen pokud nebyly zadané přímo)
    if (!b.center_entered) {
        b.cx = (b.sx + b.ex) * 0.5f;
        b.cy = (b.sy + b.ey) * 0.5f;
        b.cz = (b.sz + b.ez) * 0.5f;

        b.hx = fabsf(b.ex - b.sx) * 0.5f;
        b.hy = fabsf(b.ey - b.sy) * 0.5f;
        b.hz = fabsf(b.ez - b.sz) * 0.5f;
    }

    // 2. Early exit radius
    b.max_r = sqrtf(b.hx * b.hx + b.hy * b.hy + b.hz * b.hz) + 0.01f;

    // 3. Předvýpočet cos/sin (v radiánech; záporné úhly pro inverzní test)
    b.cosX = cosf(-b.rx); b.sinX = sinf(-b.rx);
    b.cosY = cosf(-b.ry); b.sinY = sinf(-b.ry);
    b.cosZ = cosf(-b.rz); b.sinZ = sinf(-b.rz);

    // 4. Rotační matice (jen pokud už nepřišla hotová z transformace modelu)
    if (!b.matrix_entered) {
        const float cx = b.cosX, sx = b.sinX;
        const float cy = b.cosY, sy = b.sinY;
        const float cz = b.cosZ, sz = b.sinZ;

        // World -> Local: Ry(-ry) * Rx(-rx) * Rz(-rz)
        b.m0 = cy * cz + sy * sx * sz;   b.m1 = -cy * sz + sy * sx * cz;  b.m2 = sy * cx;
        b.m3 = cx * sz;                  b.m4 = cx * cz;                  b.m5 = -sx;
        b.m6 = -sy * cz + cy * sx * sz;  b.m7 = sy * sz + cy * sx * cz;   b.m8 = cy * cx;

        // Local -> World: transpozice, tj. Rz(rz) * Rx(rx) * Ry(ry) (nejdřív Y, pak X, pak Z)
        b.im0 = b.m0; b.im1 = b.m3; b.im2 = b.m6;
        b.im3 = b.m1; b.im4 = b.m4; b.im5 = b.m7;
        b.im6 = b.m2; b.im7 = b.m5; b.im8 = b.m8;
    }
}
void init_collision_boxes() {
    printf("init collision boxes\n");
    constexpr int SUBS_PER_CHUNK = CHUNK_SIZE / OBB_SUBCHUNK_FRACTION;

    for (int cz = 0; cz < CHUNKS_SIZE; cz++) {
        for (int cx = 0; cx < CHUNKS_SIZE; cx++) {
            chunk* c = chunks[cz][cx];
            if (c == NULL) continue;

            for (int sz = 0; sz < SUBS_PER_CHUNK; sz++) {
                for (int sx = 0; sx < SUBS_PER_CHUNK; sx++) {
                    obb_subchunk& sub = c->obb_subchunks[sz][sx];

                    for (int i = 0; i < sub.collision_boxes.size(); i++) {
                        update_collision_box(sub.collision_boxes[i]);
                    }
                }
            }
        }
    }
}