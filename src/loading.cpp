#ifndef INCLUDES
#define INCLUDES
#include <SDL_video.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <cstdio>
#include <cstring>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_image.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <locale.h>
#include <fstream>
#include <OpenGL/gl.h>
#include "constants.h"
#include "types.hpp"
#include "function_definitions.h"
#include "global_vars.hpp"
#include "general_functions.hpp"
#endif

#include "json.hpp"
#include "vehicle_objects_json.hpp"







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


using json = nlohmann::json;


#include <cmath>
#include <algorithm>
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
        if (o.type=="volant"){
            car.volant.exists=true;
            car.volant.p1=o.getint("p1", car.volant.p1);
            car.volant.p2=o.getint("p2", car.volant.p2);
            car.volant.pRef=o.getint("pRef", car.volant.pRef);
            car.volant.sensetivity=o.getfloat("sensetivity", car.volant.sensetivity);
        }
    }
    init_wheels(car);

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
    printf("    [load car mesh] parsing...\n");
    // 2. Načtení karoserie (skupiny 0 až MAX_GROUPS - 1)
    for (int brnchv = 0; brnchv < MAX_GROUPS; brnchv++) {
        if (brnchv == 2) { continue; }

        char filepath[256];
        snprintf(filepath, sizeof(filepath), "assets/cars/%s/mesh_g%d.obj", car_name.c_str(), brnchv + 1);
        parse_obj_into_car_mesh(filepath, car, v_counter, f_counter, brnchv);
    }
    car.body_vertices_count = v_counter;
    printf("    [load car mesh] wheels...\n");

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
    if (car.volant.exists) {
        char volant_path[256];
        snprintf(volant_path, sizeof(volant_path), "assets/cars/%s/mesh_volant.obj", car_name.c_str());

        int base_v_start = v_counter;

        // Volant naparsujeme ze souboru (group_id = -1 stejně jako u kol)
        if (parse_obj_into_car_mesh(volant_path, car, v_counter, f_counter, -1)) {
            int volant_v_count = v_counter - base_v_start;

            // Uložení výchozí pozice volantu do weights[0..2]
            for (int i = base_v_start; i < v_counter; i++) {
                car_vertex& cv = car.vertices[i];
                cv.weights[0] = cv.x;
                cv.weights[1] = cv.y;
                cv.weights[2] = cv.z;
            }

            // Zápis rozsahu vertexů pro volant
            car.volant.vertex_first = base_v_start;
            car.volant.vertex_last  = (volant_v_count > 0) ? (v_counter - 1) : base_v_start;

            if (volant_v_count == 0) {
                car.volant.exists = false;
            }
        } else {
            printf("[LOAD CAR MESH] Failed to load volant mesh: %s\n", volant_path);
            car.volant.vertex_first = 0;
            car.volant.vertex_last  = 0;
            car.volant.exists = false;
        }
    }
    init_car_volant(car);
    car.faces_count = f_counter;
    car.vertices_count = v_counter;
    printf("[LOAD CAR MESH] loaded %d faces and %d vertices (including %d wheels)\n",
           f_counter, v_counter, car.wheels_count);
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






int load_texture(char *filename)
{
    SDL_Surface *tex = SDL_LoadBMP(filename);
    if (!tex) {
        printf("Error loading texture %s: %s\n", filename, SDL_GetError());
        return 0;
    }

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // Nahrajeme data do GPU (vždycky jako první)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, tex->w, tex->h, 0, GL_BGR, GL_UNSIGNED_BYTE, tex->pixels);

    if (antiastropic_filtering) {
        float maxAnisotropy = 1.0f;
        // POZOR: glGetFloatv a glTexParameterf pro anisotropy vyžadují načtené OpenGL extenze!
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAnisotropy);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAnisotropy);

        // Pro anisotropii musíme vygenerovat mipmapy a nastavit MIPMAP filtr
        glGenerateMipmap(GL_TEXTURE_2D); 
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } else {
        // Bez anisotropie a bez mipmap stačí obyčejný lineární filtr
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }

    SDL_FreeSurface(tex);

    return texture;
}
GLuint load_texture_PNG(char *filename)
{
    SDL_Surface *temp = IMG_Load(filename);
    if (!temp) {
        printf("Error loading texture %s: %s\n", filename, IMG_GetError());
        return 0;
    }

    SDL_Surface *tex = SDL_ConvertSurfaceFormat(temp, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(temp);

    if (!tex) return 0;

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tex->w, tex->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, tex->pixels);

    // Vygenerování mipmap
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3); // zkus 2 nebo 3
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -1.0f); // zkus -0.5f až -1.5f
    // MIN_FILTER musí používat mipmapy, MAG_FILTER zůstává GL_LINEAR
    // glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MIN_FILTER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);


    SDL_FreeSurface(tex);

    return texture;
}
void loadVehicleIcons() {
    char path_buffer[256]; // Pomocný buffer pro sestavení cesty

    for (int i = 0; i < number_of_vehicles; i++) {
        // Dynamicky sestavíme cestu: assets/cars/ + jméno + /icon.png
        snprintf(path_buffer, sizeof(path_buffer), "assets/cars/%s/icon.png", car_names[i].c_str());

        vehicle_icons[i] = IMG_Load(path_buffer);

        if (!vehicle_icons[i]) {
            printf("[LOAD VEHICLE ICONS] Chyba načítání (%s): %s\n", path_buffer, IMG_GetError());
        }
    }
    printf("Loaded %d vehicle icons\n", number_of_vehicles);
}
void load_icons() {
    const char* paths[] = {
        "assets/background.png",
        "assets/background_blured.png",
        "assets/jezdit.png",
        "assets/right_arrow.png",
        "assets/left_arrow.png",
        "assets/nastaveni.png",
        "assets/button_background.png"
    };

    for (int i = 0; i < MAX_ICONS; i++) {
        icons[i] = IMG_Load(paths[i]);
        if (!icons[i]) {
            printf("[LOAD VEHICLE ICONS] Chyba načítání: %s\n", IMG_GetError());
        }
    }
    printf("loaded icons\n");
}
void load_map_icons() {
    const char* paths[] = {
        "assets/testmap_icon.png",
        "assets/redmap_icon.png",
        "assets/mountainmap_icon.png",
    };

    for (int i = 0; i < MAX_MAPS; i++) {
        map_icons[i] = IMG_Load(paths[i]);
        if (!map_icons[i]) {
            printf("[LOAD MAP ICONS] Chyba načítání: %s\n", IMG_GetError());
        }
    }
    printf("loaded map icons\n");
}
mesh load_obj(const char* obj_path,char* texture_path, bool lod_hide)
{
    std::vector<ObjVertex> vertices;
    std::vector<ObjUV> uvs;
    std::vector<ObjNormal> normals;
    std::vector<ObjFace> faces;
    mesh m;
    m.lod_hide=lod_hide;
    m.texture_type=0;
    FILE* f = fopen(obj_path, "r");
    if (!f) {
        printf("[LOAD OBJ] failed to open: %s\n", obj_path);
        return m;
    }

    char line[512];

    while (fgets(line, sizeof(line), f)) {

        // ===== vertex =====
        if (strncmp(line, "v ", 2) == 0) {
            ObjVertex v;
            sscanf(line, "v %f %f %f", &v.x, &v.y, &v.z);
            m.vertices.push_back(v);
        }

        // ===== uv =====
        else if (strncmp(line, "vt ", 3) == 0) {
            ObjUV uv;
            sscanf(line, "vt %f %f", &uv.u, &uv.v);
            uv.v = 1.0f - uv.v; // OpenGL flip
            m.uvs.push_back(uv);
        }

        // ===== normal =====
        else if (strncmp(line, "vn ", 3) == 0) {
            ObjNormal n;
            sscanf(line, "vn %f %f %f", &n.x, &n.y, &n.z);
            m.normals.push_back(n);
        }

        // ===== face =====
        else if (strncmp(line, "f ", 2) == 0) {

            ObjFace fce;
            for (int i=0;i<3;i++) {
                fce.v[i]  = -1;
                fce.vt[i] = -1;
                fce.vn[i] = -1;
            }

            int c = sscanf(line,
                "f %d/%d/%d %d/%d/%d %d/%d/%d",
                &fce.v[0], &fce.vt[0], &fce.vn[0],
                &fce.v[1], &fce.vt[1], &fce.vn[1],
                &fce.v[2], &fce.vt[2], &fce.vn[2]);

            if (c < 9) {
                c = sscanf(line,
                    "f %d//%d %d//%d %d//%d",
                    &fce.v[0], &fce.vn[0],
                    &fce.v[1], &fce.vn[1],
                    &fce.v[2], &fce.vn[2]);
            }

            if (c < 6) {
                c = sscanf(line,
                    "f %d/%d %d/%d %d/%d",
                    &fce.v[0], &fce.vt[0],
                    &fce.v[1], &fce.vt[1],
                    &fce.v[2], &fce.vt[2]);
            }

            if (c < 3) {
                c = sscanf(line,
                    "f %d %d %d",
                    &fce.v[0],
                    &fce.v[1],
                    &fce.v[2]);
            }

            if (c >= 3) {
                for (int i=0;i<3;i++) {
                    fce.v[i]--;
                    if (fce.vt[i] >= 0) fce.vt[i]--;
                    if (fce.vn[i] >= 0) fce.vn[i]--;
                }
                m.faces.push_back(fce);
            }
        }
    }

    fclose(f);

    GLuint tex = 0;
    if (texture_path) {
        tex = load_texture_PNG(texture_path);
    }

    printf("[LOAD OBJ] loaded %s | v=%zu vt=%zu vn=%zu f=%zu\n",
        obj_path,
        m.vertices.size(),
        m.uvs.size(),
        m.normals.size(),
        m.faces.size()
    );

    if (tex) {
        obj_textures[obj_textures_count]=tex;
        m.texture=obj_textures_count;
        obj_textures_count++;
        printf("[LOAD OBJ] Succesfully loaded a texture\n");
    } else {
        m.texture=0;
        printf("[LOAD OBJ] Failed to load a texture\n");
    }
    return m;
}



void load_objects(){
    printf("loading objects\n");
    objects.push_back(load_obj("assets/objects/vegetation/trees/tree.obj", "assets/objects/vegetation/trees/tree.png"));
    objects.push_back(load_obj("assets/objects/chaloupka.obj", "assets/objects/textures/chaloupka.png"));
    objects.push_back(load_obj("assets/objects/vegetation/trees/hightree.obj", "assets/objects/vegetation/trees/hightree.png"));
    objects.push_back(load_obj("assets/objects/vegetation/trees/smrk.obj", "assets/objects/vegetation/trees/smrk.png"));
    objects.push_back(load_obj("assets/objects/klady.obj", "assets/objects/vegetation/trees/tree.png"));
    objects.push_back(load_obj("assets/objects/vegetation/bushes/smallbush.obj", "assets/objects/vegetation/bushes/smallbush.png", true));
    objects.push_back(load_obj("assets/objects/vegetation/bushes/kopriva.obj", "assets/objects/vegetation/bushes/kopriva.png",true));
    objects.push_back(load_obj("assets/objects/retarder.obj", "assets/objects/textures/retarder.png",true));
    objects.push_back(load_obj("assets/objects/vegetation/bushes/kopriva.obj", "assets/objects/vegetation/bushes/deadbush.png",true));
    lqobjects.push_back(load_obj("assets/objects/vegetation/trees/tree_lowpoly.obj", "assets/objects/vegetation/trees/tree_lowpoly.png"));
    lqobjects.push_back(load_obj("assets/objects/chaloupka.obj", "assets/objects/textures/chaloupka.png"));
    lqobjects.push_back(load_obj("assets/objects/vegetation/trees/hightree_lowpoly.obj", "assets/objects/vegetation/trees/hightree.png"));
    lqobjects.push_back(load_obj("assets/objects/vegetation/trees/smrk_lowpoly.obj", "assets/objects/vegetation/trees/smrk.png"));
    lqobjects.push_back(load_obj("assets/objects/klady_lowpoly.obj", "assets/objects/vegetation/trees/tree.png"));
    lqobjects.push_back(load_obj("assets/objects/vegetation/bushes/smallbush_lowpoly.obj", "assets/objects/vegetation/bushes/smallbush.png",true));
    lqobjects.push_back(load_obj("assets/objects/vegetation/bushes/smallbush_lowpoly.obj", "assets/objects/vegetation/bushes/kopriva.png",true));
    lqobjects.push_back(load_obj("assets/objects/retarder_lowpoly.obj", "assets/objects/textures/retarder.png",true));
    lqobjects.push_back(load_obj("assets/objects/vegetation/bushes/smallbush_lowpoly.obj", "assets/objects/vegetation/bushes/deadbush.png",true));



    printf("loaded objects succesfully\n");
}