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
#endif
float get_car_rotation_y(cardata& car) {
    // 1. Získáme pozice kol
    point &pLF = car.points[car.wheel_LF];
    point &pRF = car.points[car.wheel_RF];
    point &pLB = car.points[car.wheel_LB];
    point &pRB = car.points[car.wheel_RB];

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

CarPose get_car_pose(cardata& car) {
    point &pLF = car.points[car.wheel_LF];
    point &pRF = car.points[car.wheel_RF];
    point &pLB = car.points[car.wheel_LB];
    point &pRB = car.points[car.wheel_RB];
    point &pUp = car.points[car.up_point];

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
    pose.angles.yaw   = -get_car_rotation_y(car) * RAD_DEG - 270.0f;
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
    cardata& car,
    float fps,
    Vec3& smooth_fwd, Vec3& smooth_up,
    float& x_rot, float& y_rot, float& z_rot,
    float& x_pos, float& y_pos, float& z_pos
) {
    float dt = 1.0f / fmaxf(fps, 1.0f);
    CarPose pose = get_car_pose(car);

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
    z_rot = atan2f(smooth_right.y, smooth_up.y) * RAD_DEG;

    // 3. Pozice kamery (zůstává stejná)
    float side_offset    =  car.vcab.x;
    float up_offset      =  car.vcab.y;
    float forward_offset = -car.vcab.z;

    x_pos = car.pos_x + pose.right.x * side_offset + pose.up.x * up_offset + pose.fwd.x * forward_offset;
    y_pos = car.pos_y + pose.right.y * side_offset + pose.up.y * up_offset + pose.fwd.y * forward_offset;
    z_pos = car.pos_z + pose.right.z * side_offset + pose.up.z * up_offset + pose.fwd.z * forward_offset;

    float min_h = get_heightmap_height(x_pos, z_pos) + 0.2f;
    if (y_pos < min_h) y_pos = min_h;
}
int load_car_tetrahedra(cardata& car, const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) {
        printf("Failed to open tetrahedron file: %s\n", filename);
        return 0;
    }

    // Read number of tetrahedra (4‑byte little‑endian)
    int32_t count;
    if (fread(&count, sizeof(count), 1, f) != 1) {
        fclose(f);
        return 0;
    }

    // Free any previously loaded tetrahedra
    if (car.tetrahedra) {
        free(car.tetrahedra);
        car.tetrahedra = NULL;
    }

    // Allocate memory for the tetrahedra
    car.tetrahedra = (tetrahedron*)malloc(count * sizeof(tetrahedron));
    if (!car.tetrahedra) {
        fclose(f);
        return 0;
    }

    // Read each tetrahedron's four indices
    for (int i = 0; i < count; i++) {
        int32_t idx[4];
        if (fread(idx, sizeof(idx), 1, f) != 1) {
            // Error: free allocated memory and return
            free(car.tetrahedra);
            car.tetrahedra = NULL;
            car.tetrahedra_count = 0;
            fclose(f);
            return 0;
        }
        car.tetrahedra[i].idx[0] = idx[0];
        car.tetrahedra[i].idx[1] = idx[1];
        car.tetrahedra[i].idx[2] = idx[2];
        car.tetrahedra[i].idx[3] = idx[3];
    }

    car.tetrahedra_count = count;
    fclose(f);
    printf("Loaded %d tetrahedra from %s\n", count, filename);
    return 1;
}
#include <stdio.h>
#include <string.h>
#include <locale.h>

#include <stdio.h>
#include <string.h>
#include <locale.h> // Nutné pro tečku v číslech
#include <fstream>

using json = nlohmann::json;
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

#include <cmath>
#include <algorithm>

void init_wheel(cardata& car) {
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
void load_car(cardata& car) {
    printf("loading car: %s\n", car_name.c_str());

    const std::string vehicle_json_path = "assets/cars/" + car_name + "/vehicle.json";
    const std::string vehicle_tet_path  = "assets/cars/" + car_name + "/vehicle.tet";

    std::ifstream f(vehicle_json_path);
    if (!f.is_open()) {
        fprintf(stderr, "[ERROR] Nelze otevrit %s\n", vehicle_json_path.c_str());
        return;
    }

    json j;
    try {
        f >> j;
    } catch (const json::parse_error& e) {
        fprintf(stderr, "[ERROR] Chyba syntaxe v %s: %s\n", vehicle_json_path.c_str(), e.what());
        return;
    }

    load_car_tetrahedra(car, vehicle_tet_path.c_str());

    // ---- CAR PROPERTIES (přímo v load_car) ----
    const json& props = (j.contains("properties") && j["properties"].is_object()) ? j["properties"] : j;

    car.engine_power       = props.value("engine_power",       0.0f);
    car.steering_type      = props.value("steering_type",      0);
    car.max_steer          = props.value("max_steer",          0.0f);
    car.steer_speed        = props.value("steer_speed",        0.0f);
    car.deformation_system = props.value("deformation_system", 0);
    car.sound_divider      = props.value("sound_divider",      1.0f);
    car.spawn_type         = props.value("spawn_type",         0);
    car.force_clamp        = props.value("force_clamp",        0.0f);

    if (props.contains("view_3rd") && props["view_3rd"].is_array() && props["view_3rd"].size() >= 2) {
        car.v3rd.x = props["view_3rd"][0].get<float>();
        car.v3rd.y = props["view_3rd"][1].get<float>();
    }

    if (props.contains("view_cab") && props["view_cab"].is_array() && props["view_cab"].size() >= 3) {
        car.vcab.x = props["view_cab"][0].get<float>();
        car.vcab.y = props["view_cab"][1].get<float>();
        car.vcab.z = props["view_cab"][2].get<float>();
    }

    // ---- POINTS ----
    int points_count = 0;
    if (j.contains("points") && j["points"].is_array()) {
        for (const auto& item : j["points"]) {
            point p = {};
            p.x         = item.value("x", 0.0f);
            p.y         = item.value("y", 0.0f);
            p.z         = item.value("z", 0.0f);
            p.mass      = item.value("mass", 1.0f);
            p.attribute = item.value("attribute", 0);
            p.group     = item.value("group", 0);
            p.friction  = item.value("friction", 0.0f);
            p.collide   = item.value("collide", 1);
            car.points[points_count++] = p;
        }
    }

    // ---- JOINTS ----
    int joints_count = 0;
    if (j.contains("joints") && j["joints"].is_array()) {
        for (const auto& item : j["joints"]) {
            joint_core jc = {};
            joint_extra je = {};

            jc.p1             = (uint16_t)item.value("p1", 0);
            jc.p2             = (uint16_t)item.value("p2", 0);
            jc.stiffness      = item.value("stiffness", 0.0f);
            jc.damping        = item.value("damping", 0.0f);

            je.group          = (uint8_t)item.value("group", 0);
            je.attribute      = (uint8_t)item.value("attribute", 0);
            je.elastic_margin = item.value("elastic_margin", 0.0f);
            je.snap           = item.value("snap", 0);

            car.joints_core[joints_count]  = jc;
            car.joints_extra[joints_count] = je;
            joints_count++;
        }
    }

    // ---- FACES ----
    int faces_count = 0;
    if (j.contains("faces") && j["faces"].is_array()) {
        for (const auto& item : j["faces"]) {
            if (!item.value("exists", true)) continue;

            face fce = {};
            fce.vertices[0] = item.value("p1", 0);
            fce.vertices[1] = item.value("p2", 0);
            fce.vertices[2] = item.value("p3", 0);
            fce.group       = 0;
            car.col_faces[faces_count++] = fce;
        }
    }

    // ---- BALLS ----
    int balls_count = 0;
    if (j.contains("balls") && j["balls"].is_array()) {
        for (const auto& item : j["balls"]) {
            if (!item.value("exists", true)) continue;

            ball b = {};
            b.p      = item.value("p", 0);
            b.radius = item.value("radius", 0.0f);
            b.target = item.value("target", 0);
            car.balls[balls_count++] = b;
        }
    }

    car.points_count        = points_count;
    car.joints_count        = joints_count;
    car.active_joints_count = joints_count;
    group_icj_joints(car);
    car.balls_count         = balls_count;
    car.col_faces_count     = faces_count;

    // ---- VEHICLE OBJECTS (z už otevřeného JSONu) ----
    car.vehicle_objects.clear();
    std::string objects_error;
    if (!vehicle_objects_json::parse_from_json(j, car.vehicle_objects, objects_error)) {
        fprintf(stderr, "Failed to load vehicle objects from %s: %s\n",
                vehicle_json_path.c_str(), objects_error.c_str());
    }


    for (auto& o:car.vehicle_objects){
        if (o.type=="wheel"){
            wheel& w=car.wheels[car.wheels_count];
            w={};
            w.radius = o.getfloat("radius", w.radius);
            w.rimRadius = o.getfloat("rimRadius", w.rimRadius);
            w.mass = o.getfloat("mass", w.mass);
            w.pressure = o.getfloat("pressure", w.pressure);
            w.refPressure = o.getfloat("refPressure", w.refPressure);
            w.tireStiffness = o.getfloat("tireStiffness", w.tireStiffness);
            w.damping = o.getfloat("damping", w.damping);
            w.rimStiffness = o.getfloat("rimStiffness", w.rimStiffness);
            w.rimDamping = o.getfloat("rimDamping", w.rimDamping);
            w.gripMu = o.getfloat("gripMu", w.gripMu);
            w.rimGripMu = o.getfloat("rimGripMu", w.rimGripMu);
            w.pacejkaB = o.getfloat("pacejkaB", w.pacejkaB);
            w.pacejkaC = o.getfloat("pacejkaC", w.pacejkaC);
            w.loadSensitivity = o.getfloat("loadSensitivity", w.loadSensitivity);
            w.rollingResistance = o.getfloat("rollingResistance", w.rollingResistance);
            w.rayCount = o.getint("rayCount", w.rayCount);
            w.rayArcAngle = o.getfloat("rayArcAngle", w.rayArcAngle);
            w.p1=o.getint("p1", w.p1);
            w.p2 = o.getint("p2", w.p2);
            w.pTop = o.getint("pTop", w.pTop);
            car.wheels_count++;
        }
    }

    engine_power  = car.engine_power;
    steering_type = car.steering_type;
    max_steer     = car.max_steer;
    steer_speed   = car.steer_speed;
    car.niceni    = 0.0;
    niceni        = car.niceni;

    for (int i = 0; i < car.tetrahedra_count; i++) {
        car.tetrahedra[i].group = car.points[car.tetrahedra[i].idx[0]].group;
    }

    printf("[LOAD CAR] engine_power=%f\n", engine_power);
    printf("[LOAD CAR] steering_type=%d\n", steering_type);
    printf("[LOAD CAR] max_steer=%f\n", max_steer);
    printf("[LOAD CAR] steer_speed=%f\n", steer_speed);
    printf("[LOAD CAR] loaded %d joints, %d points, %d col faces\n",
           car.joints_count, car.points_count, car.col_faces_count);
}


#include <map>
#include <utility>
#include <vector>

// načte jeden roh facu: v, v/t, v//n nebo v/t/n (normálu ignoruje)
static void parse_corner(const char* tok, int& v, int& t) {
    int n = 0;
    v = t = 0;
    if (sscanf(tok, "%d/%d/%d", &v, &t, &n) == 3) return;
    v = t = 0;
    if (sscanf(tok, "%d//%d", &v, &n) == 2) { t = 0; return; }
    v = t = 0;
    if (sscanf(tok, "%d/%d", &v, &t) == 2) return;
    v = t = 0;
    sscanf(tok, "%d", &v);
}

// OBJ index (1-based, může být záporný) -> 0-based, -1 pokud chybí
static int resolve_idx(int idx, int count) {
    if (idx == 0) return -1;
    if (idx < 0) idx = count + idx + 1;
    idx -= 1;
    return (idx >= 0 && idx < count) ? idx : -1;
}

// Pomocná funkce: naparsuje jeden .obj soubor a přidá jeho vertexy a faces na konec car
bool parse_obj_into_car_mesh(const char* filepath, cardata& car, int& v_counter, int& f_counter, int group_id) {
    FILE* f = fopen(filepath, "r");
    if (!f) {
        printf("error loading mesh: %s\n", filepath);
        return false;
    }

    std::vector<ObjVertex> temp_vertices;
    std::vector<ObjUV> temp_uvs;
    std::map<std::pair<int, int>, int> corner_map; // (v, vt) -> index v car.vertices

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "v ", 2) == 0) {
            ObjVertex v;
            sscanf(line, "v %f %f %f", &v.x, &v.y, &v.z);
            temp_vertices.push_back(v);
        }
        else if (strncmp(line, "vt ", 3) == 0) {
            ObjUV uv;
            sscanf(line, "vt %f %f", &uv.u, &uv.v);
            uv.v = 1.0f - uv.v;
            temp_uvs.push_back(uv);
        }
        else if (strncmp(line, "f ", 2) == 0) {
            std::vector<int> corner;
            const char* p = line + 2;
            char tok[128];
            int used = 0;
            bool ok = true;

            while (sscanf(p, "%127s%n", tok, &used) == 1) {
                p += used;

                int vi, ti;
                parse_corner(tok, vi, ti);
                vi = resolve_idx(vi, (int)temp_vertices.size());
                ti = resolve_idx(ti, (int)temp_uvs.size());
                if (vi < 0) { ok = false; break; }

                std::pair<int, int> key(vi, ti);
                auto it = corner_map.find(key);

                if (it != corner_map.end()) {
                    corner.push_back(it->second);
                } else {
                    if (v_counter >= CAR_MAX_VERTICES) { ok = false; break; }

                    car_vertex &cv = car.vertices[v_counter];
                    cv.x = temp_vertices[vi].x;
                    cv.y = temp_vertices[vi].y;
                    cv.z = temp_vertices[vi].z;
                    cv.group = group_id;
                    cv.u = (ti >= 0) ? temp_uvs[ti].u : 0.0f;
                    cv.v = (ti >= 0) ? temp_uvs[ti].v : 0.0f;
                    cv.nx = 0.0f; cv.ny = 1.0f; cv.nz = 0.0f;

                    corner_map[key] = v_counter;
                    corner.push_back(v_counter);
                    v_counter++;
                }
            }
            if (!ok) continue;

            // triangulace vějířem: (0,1,2), (0,2,3), ...
            for (int k = 1; k + 1 < (int)corner.size(); k++) {
                if (f_counter >= CAR_MAX_POLY) break;

                face &cf = car.faces[f_counter];
                cf.vertices[0] = corner[0];
                cf.vertices[1] = corner[k];
                cf.vertices[2] = corner[k + 1];

                car_vertex &a = car.vertices[cf.vertices[0]];
                car_vertex &b = car.vertices[cf.vertices[1]];
                car_vertex &c = car.vertices[cf.vertices[2]];

                float ax = b.x - a.x, ay = b.y - a.y, az = b.z - a.z;
                float bx = c.x - a.x, by = c.y - a.y, bz = c.z - a.z;
                float nx = ay * bz - az * by;
                float ny = az * bx - ax * bz;
                float nz = ax * by - ay * bx;
                float length = sqrt(nx * nx + ny * ny + nz * nz);
                if (length > 0.0001f) {
                    cf.nx = nx / length; cf.ny = ny / length; cf.nz = nz / length;
                } else {
                    cf.nx = 0.0f; cf.ny = 1.0f; cf.nz = 0.0f;
                }
                f_counter++;
            }
        }
    }

    fclose(f);
    return true;
}

void load_car_mesh(cardata& car) {
    printf("loading car mesh %s...\n", car_name.c_str());
    int v_counter = 0;
    int f_counter = 0;

    // 1. Načtení textur
    char path[256];
    if (selected_skin_variant == 0) {
        snprintf(path, sizeof(path), "assets/cars/%s/texture.png", car_name.c_str());
    } else {
        snprintf(path, sizeof(path), "assets/cars/%s/texture%d.png", car_name.c_str(), selected_skin_variant);
    }
    car.texture = load_texture_PNG(path);

    if (selected_skin_variant == 0) {
        snprintf(path, sizeof(path), "assets/cars/%s/roughness.png", car_name.c_str());
    } else {
        snprintf(path, sizeof(path), "assets/cars/%s/roughness%d.png", car_name.c_str(), selected_skin_variant);
    }
    car.roughness = load_texture_PNG(path);
    if (!car.roughness) { car.roughness = texture; }

    snprintf(path, sizeof(path), "assets/cars/%s/specular.png", car_name.c_str());
    car.specular = load_texture_PNG(path);
    if (!car.specular) { car.specular = texture; }

    snprintf(path, sizeof(path), "assets/cars/%s/metallic.png", car_name.c_str());
    car.metallic = load_texture_PNG(path);
    if (!car.metallic) { car.metallic = texture; }

    snprintf(path, sizeof(path), "assets/cars/%s/normal.png", car_name.c_str());
    car.normal = load_texture_PNG(path);
    if (!car.normal) { car.normal = texture; }

    // 2. Načtení karoserie (skupiny 0 až MAX_GROUPS - 1)
    for (int brnchv = 0; brnchv < MAX_GROUPS; brnchv++) {
        if (brnchv == 2) { continue; }

        char filepath[256];
        snprintf(filepath, sizeof(filepath), "assets/cars/%s/mesh_g%d.obj", car_name.c_str(), brnchv + 1);
        parse_obj_into_car_mesh(filepath, car, v_counter, f_counter, brnchv);
    }
    car.body_vertices_count = v_counter;

    // 3. Načtení meshe kola a zkopírování pro každé kolo v car.wheels_count
    if (car.wheels_count > 0) {
        char wheel_path[256];
        snprintf(wheel_path, sizeof(wheel_path), "assets/cars/%s/mesh_wheel.obj", car_name.c_str());

        int base_v_start = v_counter;
        int base_f_start = f_counter;

        // První kolo naparsujeme ze souboru (group_id = -1 značí kolo)
        if (parse_obj_into_car_mesh(wheel_path, car, v_counter, f_counter, -1)) {
            int wheel_v_count = v_counter - base_v_start;
            int wheel_f_count = f_counter - base_f_start;
            // Uložení výchozí lokální pozice kola do weights[0..2] (před kopírováním ostatních kol)
            for (int i = base_v_start; i < v_counter; i++) {
                car_vertex& cv = car.vertices[i];
                cv.weights[0] = cv.x;
                cv.weights[1] = cv.y;
                cv.weights[2] = cv.z;
            }
            // Zápis rozsahů pro první kolo (index 0)
            car.wheels[0].vertex_first = base_v_start;
            car.wheels[0].vertex_last  = (wheel_v_count > 0) ? (v_counter - 1) : base_v_start;

            // Pro ostatní kola (1 .. wheels_count - 1) už jen zkopírujeme vertexy a posuneme indexy ve faces
            for (int w = 1; w < car.wheels_count; w++) {
                if (v_counter + wheel_v_count > CAR_MAX_VERTICES || f_counter + wheel_f_count > CAR_MAX_POLY) {
                    printf("[LOAD CAR MESH] Not enough vertex/poly capacity for wheel %d!\n", w);
                    car.wheels[w].vertex_first = 0;
                    car.wheels[w].vertex_last  = 0;
                    break;
                }

                int dst_v_start = v_counter;
                int v_offset = dst_v_start - base_v_start;

                // Kopie vertexů
                for (int i = 0; i < wheel_v_count; i++) {
                    car.vertices[v_counter++] = car.vertices[base_v_start + i];
                }

                // Kopie trojúhelníků s posunutými indexy na novou kopii vertexů
                for (int i = 0; i < wheel_f_count; i++) {
                    face cf = car.faces[base_f_start + i];
                    cf.vertices[0] += v_offset;
                    cf.vertices[1] += v_offset;
                    cf.vertices[2] += v_offset;
                    car.faces[f_counter++] = cf;
                }

                car.wheels[w].vertex_first = dst_v_start;
                car.wheels[w].vertex_last  = (wheel_v_count > 0) ? (v_counter - 1) : dst_v_start;
            }
        }
    }

    car.faces_count = f_counter;
    car.vertices_count = v_counter;
    printf("[LOAD CAR MESH] loaded %d faces and %d vertices (including %d wheels)\n",
           f_counter, v_counter, car.wheels_count);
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

                vv.weights[1] = (d11 * d20 - d01 * d21) / denom;
                vv.weights[2] = (d00 * d21 - d01 * d20) / denom;
                vv.weights[0] = 1.0f - vv.weights[1] - vv.weights[2];

                // 3. Výpočet height_offset (vzdálenost od roviny ABC)
                Vec3 normal = normalize(cross(v0, v1));
                vv.height_offset = dot(sub(vPos, A), normal);
            }
        }
    }
}
void update_car_mesh_1(cardata& car) {
    for (int i = 0; i < car.body_vertices_count; i++) {
        car_vertex &vv = car.vertices[i];
        if (vv.fyz_ref_points[0] < 0 || vv.fyz_ref_points[0] >= car.points_count ||
            vv.fyz_ref_points[1] < 0 || vv.fyz_ref_points[1] >= car.points_count ||
            vv.fyz_ref_points[2] < 0 || vv.fyz_ref_points[2] >= car.points_count) {
            continue;
        }
        // Získej aktuální pozice fyzikálních bodů
        point &pA = car.points[vv.fyz_ref_points[0]];
        point &pB = car.points[vv.fyz_ref_points[1]];
        point &pC = car.points[vv.fyz_ref_points[2]];
        
        Vec3 A = {pA.x, pA.y, pA.z};
        Vec3 B = {pB.x, pB.y, pB.z};
        Vec3 C = {pC.x, pC.y, pC.z};

        // 1. Základní pozice na ploše trojúhelníku pomocí vah
        float newX = A.x * vv.weights[0] + B.x * vv.weights[1] + C.x * vv.weights[2];
        float newY = A.y * vv.weights[0] + B.y * vv.weights[1] + C.y * vv.weights[2];
        float newZ = A.z * vv.weights[0] + B.z * vv.weights[1] + C.z * vv.weights[2];

        // 2. Přidání height_offsetu ve směru aktuální normály
        Vec3 normal = normalize(cross(sub(B, A), sub(C, A)));
        
        vv.x = newX + normal.x * vv.height_offset;
        vv.y = newY + normal.y * vv.height_offset;
        vv.z = newZ + normal.z * vv.height_offset;
        
        // Bonus: Update vizuální normály vertexu (aby fungovalo stínování při deformaci)
        vv.nx = normal.x; vv.ny = normal.y; vv.nz = normal.z;
    }
}
#include <sys/stat.h>
#include <string.h>
#include <dirent.h>
#include <iostream>

// Pomocná funkce pro ověření existence souboru
bool file_exists(const std::string& filepath) {
    struct stat buffer;
    return (stat(filepath.c_str(), &buffer) == 0);
}

void discover_car_skin_variants(MenuNode& car) {
    car.skin_variants.clear();
    car.skin_icons.clear();
    car.skin_variants.push_back(0);

    DIR* directory = opendir(car.path.c_str());
    if (directory) {
        struct dirent* entry;
        while ((entry = readdir(directory)) != nullptr) {
            const char* filename = entry->d_name;
            if (strncmp(filename, "texture", 7) != 0) continue;

            char* suffix_end = nullptr;
            long suffix = strtol(filename + 7, &suffix_end, 10);
            if (suffix < 1 || suffix_end == filename + 7 ||
                strcmp(suffix_end, ".png") != 0) {
                continue;
            }

            if (file_exists(car.path + "/" + filename)) {
                car.skin_variants.push_back((int)suffix);
            }
        }
        closedir(directory);
    }

    std::sort(car.skin_variants.begin(), car.skin_variants.end());
    car.skin_variants.erase(
        std::unique(car.skin_variants.begin(), car.skin_variants.end()),
        car.skin_variants.end()
    );
    car.selected_skin = car.skin_variants.front();

    for (int suffix : car.skin_variants) {
        if (suffix == 0) {
            car.skin_icons.push_back(nullptr);
            continue;
        }

        std::string icon_path = car.path + "/icon" + std::to_string(suffix) + ".png";
        if (!file_exists(icon_path) && suffix == 1) {
            std::string second_skin_icon_path = car.path + "/icon2.png";
            if (file_exists(second_skin_icon_path)) {
                icon_path = second_skin_icon_path;
            }
        }
        car.skin_icons.push_back(file_exists(icon_path) ? IMG_Load(icon_path.c_str()) : nullptr);
    }
}

// Prototyp funkce pro rekurzi
void scan_dir_architecture(const std::string& path, int parent_category_idx);

// Společná logika pro zpracování nalezené složky
void process_directory(const std::string& base_path, const std::string& d_name, int parent_category_idx) {
    std::string full_path = base_path + "/" + d_name;
    std::string json_path = full_path + "/vehicle.json";

    printf("[discover vehicles] Kontrola složky: %s\n", full_path.c_str());

    if (file_exists(json_path)) {
        // --- JE TO AUTO ---
        printf("[discover vehicles]   -> Nalezeno AUTO (vehicle.json existuje)\n");
        
        MenuNode car;
        car.path = full_path;
        
        // --- ÚPRAVA: Skládání názvu auta s kategorií ---
        if (parent_category_idx != -1) {
            // Pokud má auto rodiče, spojíme: "název_rodiče/název_auta"
            car.name = menu_items[parent_category_idx].name + "/" + d_name;
        } else {
            // Pokud je auto přímo v rootu, zůstane jen čistý název složky
            car.name = d_name;
        }
        
        car.is_category = false;
        discover_car_skin_variants(car);

        // Načtení ikony auta
        std::string icon_path = full_path + "/icon.png";
        car.icon = IMG_Load(icon_path.c_str());
        // ... (zbytek kódu zůstává úplně stejný)
        
        
        if (!car.icon) {
            printf("[discover vehicles]   [CHYBA] Nepodařilo se načíst ikonu auta (%s): %s\n", icon_path.c_str(), IMG_GetError());
        } else {
            printf("[discover vehicles]   -> Ikona načtena úspěšně\n");
        }

        // Uložíme do hlavního seznamu a získáme index
        menu_items.push_back(car);
        int current_idx = (int)menu_items.size() - 1;

        // Zařazení do struktury menu podle toho, kde se nacházíme
        if (parent_category_idx != -1) {
            printf("[discover vehicles]   -> Přidávám auto do kategorie s indexem %d\n", parent_category_idx);
            menu_items[parent_category_idx].sub_items.push_back(current_idx);
        } else {
            printf("[discover vehicles]   -> Přidávám auto do hlavního menu (root)\n");
            current_root_items.push_back(current_idx);
        }
    } 
    else if (parent_category_idx == -1) {
        // --- JE TO KATEGORIE (složka v rootu bez jsonu) ---
        printf("[discover vehicles]   -> Nalezena KATEGORIE (vnořená složka)\n");
        
        MenuNode cat;
        cat.path = full_path;
        cat.name = d_name;
        cat.is_category = true;

        // Načtení ikony kategorie
        std::string icon_path = full_path + "/icon.png";
        cat.icon = IMG_Load(icon_path.c_str());
        if (!cat.icon) {
            printf("[discover vehicles]   [CHYBA] Nepodařilo se načíst ikonu kategorie (%s): %s\n", icon_path.c_str(), IMG_GetError());
        } else {
            printf("[discover vehicles]   -> Ikona kategorie načtena úspěšně\n");
        }

        // Uložíme do hlavního seznamu a získáme index
        menu_items.push_back(cat);
        int current_idx = (int)menu_items.size() - 1;

        // Kategorie patří do hlavního menu
        current_root_items.push_back(current_idx);

        // Rekurzivní prohledání vnitřku kategorie
        printf("[discover vehicles] -> Vstupuji rekurzivně do kategorie: %s\n", full_path.c_str());
        scan_dir_architecture(full_path, current_idx);
    } else {
        printf("[discover vehicles]   -> Ignoruji vnořenou složku (hlubší zanoření než 1 úroveň nepodporujeme)\n");
    }
}

void scan_dir_architecture(const std::string& path, int parent_category_idx) {
    struct dirent *entry;
    DIR *dp = opendir(path.c_str());
    if (dp == NULL) {
        printf("[discover vehicles] [CHYBA] Nepodařilo se otevřít složku %s\n", path.c_str());
        return;
    }

    while ((entry = readdir(dp)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        bool is_directory = false;

        #ifdef _WIN32
        std::string full_path_win = path + "/" + entry->d_name;
        struct stat pathname_stat;
        if (stat(full_path_win.c_str(), &pathname_stat) == 0) {
            if (S_ISDIR(pathname_stat.st_mode)) {
                is_directory = true;
            }
        }
        #else
        if (entry->d_type == DT_DIR) {
            is_directory = true;
        }
        #endif

        if (is_directory) {
            process_directory(path, entry->d_name, parent_category_idx);
        }
    }
    closedir(dp);
}

// Hlavní spouštěcí funkce
void discoverVehicles() {
    printf("[discover vehicles] START skenování složky assets/cars...\n");
    
    menu_items.clear();
    current_root_items.clear();
    car_names.clear(); // Vyčistíme tvůj std::vector<std::string>
    current_category_index = -1;

    scan_dir_architecture("assets/cars", -1);

    printf("[discover vehicles] Skenování dokončeno.\n");
    printf("[discover vehicles] Celkem prvků v menu_items: %zu\n", menu_items.size());
    printf("[discover vehicles] Položek v hlavním menu: %zu\n", current_root_items.size());

    // --- BEZPEČNÉ NAPLNĚNÍ VECTORU CAR_NAMES ---
    printf("[discover vehicles] Zahajuji plnění std::vector<std::string> car_names...\n");
    for (size_t i = 0; i < menu_items.size(); i++) {
        // Použijeme push_back, což u vektoru zabrání segfaultu
        car_names.push_back(menu_items[i].name);
    }
    
    number_of_vehicles = (int)car_names.size(); 
    printf("[discover vehicles] Vektor car_names úspěšně naplněn (%d prvků).\n", number_of_vehicles);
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
void update_car_mesh_2(cardata& car) {
    car.rot_y=get_car_rotation_y(car);
    car.rot_x=get_car_rotation_x(car);
    car.rot_z=get_car_rotation_z(car);
    for (int i = 0; i < car.body_vertices_count; i++) {
        car_vertex &vv = car.vertices[i];
        if (vv.fyz_ref_points[0]==-1 || vv.fyz_ref_points[1]==-1 ||vv.fyz_ref_points[2]==-1){continue;}
        point &pA = car.points[vv.fyz_ref_points[0]];
        point &pB = car.points[vv.fyz_ref_points[1]];
        point &pC = car.points[vv.fyz_ref_points[2]];
        
        Vec3 A = {pA.x, pA.y, pA.z};
        Vec3 B = {pB.x, pB.y, pB.z};
        Vec3 C = {pC.x, pC.y, pC.z};

        // Calculate triangle center using barycentric weights
        Vec3 triangleCenter = {
            A.x * vv.weights[0] + B.x * vv.weights[1] + C.x * vv.weights[2],
            A.y * vv.weights[0] + B.y * vv.weights[1] + C.y * vv.weights[2],
            A.z * vv.weights[0] + B.z * vv.weights[1] + C.z * vv.weights[2]
        };

        // Rotate the relative offset by car's current rotation
        Vec3 rotatedOffset = rotate_vector_by_car(car, vv.relative_offset);

        // Final vertex position = triangle center + rotated offset
        vv.x = triangleCenter.x + rotatedOffset.x;
        vv.y = triangleCenter.y + rotatedOffset.y;
        vv.z = triangleCenter.z + rotatedOffset.z;
    }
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
void update_car_mesh_0(cardata& car){
    for (i=0;i<car.body_vertices_count;i++){
        car_vertex& v=car.vertices[i];
        point& p=car.points[v.fyz_ref_points[0]];
        v.x=p.x;
        v.y=p.y;
        v.z=p.z;
    }
}

#include "system3.hpp"
#include "system4.hpp"
static bool strain_display_force = false;

void toggle_strain_display_mode(){
    strain_display_force=!strain_display_force;
    printf("Technical car view: %s\n", strain_display_force ? "joint force" : "strain");
}

void calculate_car_deformation(){
    printf("calculating car deformation\n");
    for (int mlem=0;mlem<cars.size();mlem++){
        cardata& car=cars[mlem];
        if (car.deformation_system==0){
            calculate_car_deformation_0(car);
        } else if (car.deformation_system==1){
            calculate_car_deformation_1(car);
        } else if (car.deformation_system==2){
            calculate_car_deformation_2(car);
        } else if (car.deformation_system==3){
            calculate_car_deformation_3(car);
        } else if (car.deformation_system==4){
            calculate_car_deformation_4(car);
        }
    }
}
void update_car_wheel_mesh(cardata& car) {
    for (int wi = 0; wi < car.wheels_count; wi++) {
        const wheel& w = car.wheels[wi];
        if (w.vertex_last <= w.vertex_first) continue;

        // Střed kola jako průměrná pozice p1 a p2 (pokud už to nemáš přímo v w.hubCenter)
        point p1=car.points[w.p1];
        point p2=car.points[w.p2];
        Vec3 center = {(p1.x+p2.x)/2.0f,(p1.y+p2.y)/2.0f,(p1.z+p2.z)/2.0f};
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

            // Výchozí lokální pozice (poklice = +Y, poloměr = X-Z)
            float lx = cv.weights[0];
            float ly = cv.weights[1];
            float lz = cv.weights[2];

            // 1. Rotace kolem lokální osy Y (v rovině X-Z)
            float rotX = lx * cosRot - lz * sinRot;
            float rotZ = lx * sinRot + lz * cosRot;
            float r = std::sqrt(rotX * rotX + rotZ * rotZ);

            float defl = 0.0f;
            float bulge = 0.0f;

            // 2. Deformace pneumatiky podle raycastů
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

            // 3. Aplikace stlačení (X, Z) a vyboulení bočnice do stran (Y)
            float scaleR = (r > 1e-5f) ? ((r - defl) / r) : 1.0f;
            float finalX = rotX * scaleR;
            float finalY = ly + ((ly >= 0.0f) ? bulge : -bulge);
            float finalZ = rotZ * scaleR;

            // 4. Převod do světových souřadnic (lokální Y jde podél osy nápravy axleDir)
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
void update_car_mesh(){
    for (int mlem=0;mlem<cars.size();mlem++){
        cardata& car=cars[mlem];
        update_car_wheel_mesh(car);
        if (car.deformation_system==0){
            update_car_mesh_0(car);
        } else if (car.deformation_system==1){
            update_car_mesh_1(car);
        } else if (car.deformation_system==2){
            update_car_mesh_2(car);
        } else if (car.deformation_system==3){
            update_car_mesh_3(car);
        } else if (car.deformation_system==4){
            update_car_mesh_4(car);
        }
        if (technical_render){
            car.point_strain.resize(car.points_count, 0.0f);
            car.point_strain_joint_count.resize(car.points_count, 0);
            std::fill(car.point_strain.begin(), car.point_strain.end(), 0.0f);
            std::fill(car.point_strain_joint_count.begin(), car.point_strain_joint_count.end(), 0);

            std::vector<float> joint_forces;
            std::vector<unsigned char> valid_force_joints;
            if (strain_display_force){
                joint_forces.resize(car.joints_count, 0.0f);
                valid_force_joints.resize(car.joints_count, 0);
            }

            for (int joint_index=0; joint_index<car.active_joints_count; joint_index++){
                const joint_core& jc=car.joints_core[joint_index];
                const joint_extra& je=car.joints_extra[joint_index];
                if (jc.p1<0 || jc.p1>=car.points_count || jc.p2<0 || jc.p2>=car.points_count){
                    continue;
                }

                const point& a=car.points[jc.p1];
                const point& b=car.points[jc.p2];
                float dx=b.x-a.x;
                float dy=b.y-a.y;
                float dz=b.z-a.z;
                float distance=sqrtf(dx*dx+dy*dy+dz*dz);
                float value=0.0f;
                if (strain_display_force){
                    if ((je.attribute==ATTRIBUTE_ICJ && !(distance<jc.rest_len-jc.rest_len*je.elastic_margin))){
                        continue;
                    }

                    float displacement=distance-jc.rest_len;
                    float spring_force=jc.stiffness*displacement*20000.0f;

                    float relative_velocity=((b.vx-a.vx)*dx+(b.vy-a.vy)*dy+(b.vz-a.vz)*dz)/distance;
                    float damping_force=jc.damping*300.0f*relative_velocity;
                    float force_limit=fabsf(car.force_clamp);
                    float force=fmaxf(-force_limit,fminf(spring_force+damping_force,force_limit));
                    joint_forces[joint_index]=fabsf(force);
                    valid_force_joints[joint_index]=1;
                } else {

                    float default_length=fmaxf(je.default_rest_len, 0.001f);
                    float relative_stretch=fabsf(distance-je.default_rest_len)/default_length;
                    value=fminf(relative_stretch*10.0f, 1.0f);

                    car.point_strain[jc.p1]+=value;
                    car.point_strain[jc.p2]+=value;
                    car.point_strain_joint_count[jc.p1]++;
                    car.point_strain_joint_count[jc.p2]++;
                }
            }

            if (strain_display_force){
                for (int joint_index=0; joint_index<car.active_joints_count; joint_index++){
                    if (!valid_force_joints[joint_index]){
                        continue;
                    }
                    const joint_core& j=car.joints_core[joint_index];
                    float force=joint_forces[joint_index];
                    car.point_strain[j.p1]+=force;
                    car.point_strain[j.p2]+=force;
                    car.point_strain_joint_count[j.p1]++;
                    car.point_strain_joint_count[j.p2]++;
                }
            }

            float max_point_force=0.0f;
            for (int point_index=0; point_index<car.points_count; point_index++){
                unsigned int joint_count=car.point_strain_joint_count[point_index];
                if (joint_count>0){
                    car.point_strain[point_index]/=(float)joint_count;
                }
                if (strain_display_force){
                    max_point_force=fmaxf(max_point_force, car.point_strain[point_index]);
                }
            }
            if (strain_display_force && max_point_force>0.0f){
                for (float& force : car.point_strain){
                    force/=max_point_force;
                }
            }

            car.vertex_strain.resize(car.body_vertices_count, 0.0f);
            for (int vertex_index=0; vertex_index<car.body_vertices_count; vertex_index++){
                const car_vertex& vertex=car.vertices[vertex_index];
                car.vertex_strain[vertex_index]=0.0f;
                float weighted_strain=0.0f;
                float total_weight=0.0f;
                auto add_influence=[&](int slot, float weight){
                    int point_index=vertex.fyz_ref_points[slot];
                    if (point_index<0 || point_index>=car.points_count){
                        return;
                    }
                    weight=fabsf(weight);
                    weighted_strain+=car.point_strain[point_index]*weight;
                    total_weight+=weight;
                };

                if (car.deformation_system==0){
                    add_influence(0, 1.0f);
                } else if (car.deformation_system==4){
                    add_influence(0, vertex.blend_factor);
                    add_influence(1, 1.0f-vertex.blend_factor);
                } else {
                    add_influence(0, vertex.weights[0]);
                    add_influence(1, vertex.weights[1]);
                    add_influence(2, vertex.weights[2]);
                    if (car.deformation_system==3 && vertex.fyz_ref_points[3]>=0){
                        add_influence(3, vertex.weights[3]);
                    }
                }

                if (total_weight>0.0f){
                    car.vertex_strain[vertex_index]=weighted_strain/total_weight;
                } else {
                    int influence_count=car.deformation_system==0 ? 1 :
                        (car.deformation_system==3 && vertex.fyz_ref_points[3]>=0 ? 4 :
                        (car.deformation_system==4 ? 2 : 3));
                    for (int slot=0; slot<influence_count; slot++){
                        int point_index=vertex.fyz_ref_points[slot];
                        if (point_index>=0 && point_index<car.points_count){
                            car.vertex_strain[vertex_index]+=car.point_strain[point_index];
                            total_weight+=1.0f;
                        }
                    }
                    if (total_weight>0.0f){
                        car.vertex_strain[vertex_index]/=total_weight;
                    }
                }
            }
        }
    }
}
