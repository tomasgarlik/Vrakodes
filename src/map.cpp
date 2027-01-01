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
#include "function_definitions.h"
#include "constants.h"
#include "types.hpp"
#include "function_definitions.h"
#include "global_vars.hpp"
#include "general_functions.hpp"
#include "debug.hpp"
#include "chunk.hpp"
#include "renderer.hpp"
#endif


void rend_tex_face(unsigned int textur,point p1,point p2,point p3,point p4)
{
    glBindTexture(GL_TEXTURE_2D, textur);
    glBegin(GL_QUADS);
        glTexCoord2i(0, 1); glVertex3f(p1.x, p1.y, p1.z);
        glTexCoord2i(1, 1); glVertex3f(p2.x, p2.y, p2.z);
        glTexCoord2i(1, 0); glVertex3f(p3.x, p3.y, p3.z);
        glTexCoord2i(0, 0); glVertex3f(p4.x, p4.y, p4.z);

    glEnd();
}
void rend_face(int tex,point p1,point p2,point p3,point p4)
{
    rend_tex_face(textures[tex],p1,p2,p3,p4);
}
void rend_test(float x,float y,float z)
{
    glColor3f(0.0,0.0,0.0);
    glBegin(GL_QUADS);
    glVertex3f(x, y, z);
    glVertex3f(x+0.5, y, z);
    glVertex3f(x, y, z+0.5);
    glEnd();
}
unsigned int rend_white(){
	unsigned int white_list=glGenLists(1);
	glNewList(white_list,GL_COMPILE);

		p1.x=0;
		p1.y=0;
		p1.z=-0.1;

		p2.x=0.1;
		p2.y=0;
		p2.z=-0.1;

		p3.x=0.1;
		p3.y=0.5;
		p3.z=-0.1;

		p4.x=0;
		p4.y=0.5;
		p4.z=-0.1;

		rend_face(20,p1,p2,p3,p4);

	glEndList();
	return white_list;
}
void load_textures()
{
	printf("loading textures...\n");
    // obj_textures[0] = load_texture_PNG("assets/objects/textures/texture.png");
    obj_textures_count=1;
    if (selected_map==MAP_REDMAP){
        log("map 1");
        log("0");
        textures[0] = load_texture("assets/mountain1.bmp");
        log("1");
        textures[1] = load_texture("assets/asphalt.bmp");
        log("2");
        textures[2] = load_texture_PNG("assets/dry_grass.png");
        log("3");
        textures[3] = load_texture("assets/beton.bmp");
        log("4");
        textures[4] = load_texture_PNG("assets/sky2.png");
        log("5");
        textures[5] = load_texture_PNG("assets/mud.png");
        log("6");
        textures[6] = load_texture_PNG("assets/gravel.png");
    } else if (selected_map==MAP_TESTMAP){
        log("map 0");
textures[0] =123;

        log("0");
        textures[0] = load_texture("assets/grid.bmp");
        log("1");
        textures[1] = load_texture("assets/asphalt.bmp");
        log("2");
        textures[2] = load_texture("assets/grass.bmp");
        log("3");
        textures[3] = load_texture("assets/beton.bmp");
        log("4");
        textures[4] = load_texture_PNG("assets/sky.png");
        log("5");
        textures[5] = load_texture_PNG("assets/mud.png");
        log("6");
        textures[6] = load_texture_PNG("assets/gravel.png");
    } else if (selected_map==MAP_MOUNTAINMAP){
        log("map 2");
        log("0");
        textures[0] = load_texture_PNG("assets/grass.png");
        log("1");
        textures[1] = load_texture("assets/asphalt.bmp");
        log("2");
        textures[2] = load_texture_PNG("assets/rock.png");
        log("3");
        textures[3] = load_texture("assets/beton.bmp");
        log("4");
        textures[4] = load_texture_PNG("assets/sky.png");
        log("5");
        textures[5] = load_texture_PNG("assets/mud.png");
        log("6");
        textures[6] = load_texture_PNG("assets/gravel.png");
        textures[7] = load_texture_PNG("assets/white_line.png");
    }
    normal_fallback = load_texture_PNG("assets/normal.png");
    generic_texture = load_texture_PNG("assets/roughness.png");

}
void rotate_mesh(mesh* m, float rx, float ry, float rz)
{
    float sx = sinf(rx), cx = cosf(rx);
    float sy = sinf(ry), cy = cosf(ry);
    float sz = sinf(rz), cz = cosf(rz);

    for (auto &v : m->vertices)
    {
        float x = v.x;
        float y = v.y;
        float z = v.z;

        // Y rotace
        float x1 = x * cy + z * sy;
        float z1 = -x * sy + z * cy;
        x = x1;
        z = z1;

        // X rotace
        float y1 = y * cx - z * sx;
        float z2 = y * sx + z * cx;
        y = y1;
        z = z2;

        // Z rotace
        float x2 = x * cz - y * sz;
        float y2 = x * sz + y * cz;
        x = x2;
        y = y2;

        v.x = x;
        v.y = y;
        v.z = z;
    }
    for (auto &n : m->normals)
    {
        float x = n.x;
        float y = n.y;
        float z = n.z;

        // Y rotace
        float x1 = x * cy + z * sy;
        float z1 = -x * sy + z * cy;
        x = x1;
        z = z1;

        // X rotace
        float y1 = y * cx - z * sx;
        float z2 = y * sx + z * cx;
        y = y1;
        z = z2;

        // Z rotace
        float x2 = x * cz - y * sz;
        float y2 = x * sz + y * cz;
        x = x2;
        y = y2;

        n.x = x;
        n.y = y;
        n.z = z;
    }
}
void add_center_lines_to_road(int cx, int cz, float width)
{
    chunk* c = chunks[cx][cz];
    if (!c) return;

    float min_x = (float)(cx * CHUNK_SIZE) - width;
    float max_x = (float)((cx + 1) * CHUNK_SIZE) + width;
    float min_z = (float)(cz * CHUNK_SIZE) - width;
    float max_z = (float)((cz + 1) * CHUNK_SIZE) + width;

    // Test, zda úsečka (ax, az)-(bx, bz) leží uvnitř chunku nebo ho protíná
    auto segment_hits_chunk = [&](float ax, float az, float bx, float bz) -> bool {
        float t0 = 0.0f, t1 = 1.0f;
        float sdx = bx - ax;
        float sdz = bz - az;

        auto clip = [&](float p, float q) -> bool {
            if (fabsf(p) < 1e-6f) return q >= 0.0f;
            float r = q / p;
            if (p < 0.0f) {
                if (r > t1) return false;
                if (r > t0) t0 = r;
            } else {
                if (r < t0) return false;
                if (r < t1) t1 = r;
            }
            return true;
        };

        return clip(-sdx, ax - min_x) &&
               clip( sdx, max_x - ax) &&
               clip(-sdz, az - min_z) &&
               clip( sdz, max_z - az);
    };

    mesh m;
    m.texture = textures[7];
    m.x = m.y = m.z = 0.0f;

    for (size_t i = 0; i < roadparts.size(); i++)
    {
        auto &p = roadparts[i];
        auto &a = roadpoints[p.p1];
        auto &b = roadpoints[p.p2];

        // ===== points =====
        float ax = a.y;
        float az = a.x;
        float bx = b.y;
        float bz = b.x;

        if (!segment_hits_chunk(ax, az, bx, bz)) continue;

        // ===== direction (X/Z) =====
        float dx = bx - ax;
        float dz = bz - az;

        float len = sqrtf(dx * dx + dz * dz);
        if (len < 1e-6f) continue;

        dx /= len;
        dz /= len;

        // right vector
        float rx = -dz;
        float rz = dx;

        float h = 0.02f;

        // sample terrain height (center line)
        float ha = get_heightmap_height(ax, az) + h;
        float hb = get_heightmap_height(bx, bz) + h;

        // ===== quad =====
        ObjVertex v0 = { ax - rx * width, ha, az - rz * width };
        ObjVertex v1 = { bx - rx * width, hb, bz - rz * width };
        ObjVertex v2 = { bx + rx * width, hb, bz + rz * width };
        ObjVertex v3 = { ax + rx * width, ha, az + rz * width };

        ObjNormal n = {0, 1, 0};

        int base = (int)m.vertices.size();

        m.vertices.push_back(v0);
        m.vertices.push_back(v1);
        m.vertices.push_back(v2);
        m.vertices.push_back(v3);

        m.normals.push_back(n);
        m.normals.push_back(n);
        m.normals.push_back(n);
        m.normals.push_back(n);

        m.uvs.push_back({0, 1});
        m.uvs.push_back({1, 1});
        m.uvs.push_back({1, 0});
        m.uvs.push_back({0, 0});

        ObjFace f1;
        f1.v[0] = base + 0;  f1.v[1] = base + 1;  f1.v[2] = base + 2;
        f1.vn[0] = base + 0; f1.vn[1] = base + 1; f1.vn[2] = base + 2;
        f1.vt[0] = base + 0; f1.vt[1] = base + 1; f1.vt[2] = base + 2;

        ObjFace f2;
        f2.v[0] = base + 0;  f2.v[1] = base + 2;  f2.v[2] = base + 3;
        f2.vn[0] = base + 0; f2.vn[1] = base + 2; f2.vn[2] = base + 3;
        f2.vt[0] = base + 0; f2.vt[1] = base + 2; f2.vt[2] = base + 3;

        m.faces.push_back(f1);
        m.faces.push_back(f2);
    }

    if (!m.faces.empty()) {
        c->static_objects.push_back(m);
    }
}
int wrap_index(int v,int size){
    int r = v % size;
    if (r < 0) r += size;
    return r;
}
int wrap_map(int v){return wrap_index(v,MAP_SIZE);}
inline int wrap_chunk(int c) {
    int r = c % CHUNKS_SIZE;
    if (r < 0) r += CHUNKS_SIZE;
    return r;
}
#include <vector>
#include <unordered_map>
#include <cstdint>

void rend_map_terrain(int cx, int cz)
{
    int wcx = wrap_index(cx, CHUNKS_SIZE);
    int wcz = wrap_index(cz, CHUNKS_SIZE);
    chunk* c = chunks[wcz][wcx];
    if (!c) return;

    c->ter_x = cx;
    c->ter_z = cz;

    // Prahový sklon pro smooth shading (cos úhlu od svislice; 0.7f ~ 45 stupňů)
    const float smooth_min_ny = 0.75f;

    // 1. Nastavení detailu podle LOD
    int base_step = (c->tex_pres > 0) ? c->tex_pres : tex_pres;
    if (base_step < 1) base_step = 1;

    int min_step;
    float height_tolerance;

    if (c->lod <= 0) {
        min_step = base_step;
        height_tolerance = 0.001f;
    } else {
        min_step = (int)((float)base_step * ((float)(c->lod + 1) * lod_factor));
        height_tolerance = 0.05f + (float)c->lod * 0.25f;
    }

    if (min_step < 1) min_step = 1;
    if (min_step > CHUNK_SIZE) min_step = CHUNK_SIZE;

    int chunk_x0 = cx * CHUNK_SIZE;
    int chunk_x1 = chunk_x0 + CHUNK_SIZE;
    int chunk_z0 = cz * CHUNK_SIZE;
    int chunk_z1 = chunk_z0 + CHUNK_SIZE;

    struct Quad {
        int x, z, w, h, tex;
    };

    struct Edge {
        int a, b;
        float ha, hb;
    };

    struct SnapInfo {
        bool snapped = false;
        int ax = 0, az = 0;
        int bx = 0, bz = 0;
        float t = 0.0f;
        float y = 0.0f;
    };

    auto make_key = [](int vx, int vz) -> uint64_t {
        return (uint64_t(uint32_t(vx)) << 32) | uint64_t(uint32_t(vz));
    };

    // 2. Rekurzivní Quadtree dělení
    std::vector<Quad> quads;
    quads.reserve(256);

    auto subdivide = [&](auto&& self, int x, int z, int w, int h) -> void {
        int tex0 = get_heightmap_texture(wrap_map(x), wrap_map(z));

        if (w <= min_step && h <= min_step) {
            if (tex0 >= 0 && tex0 < 10) {
                quads.push_back({x, z, w, h, tex0});
            }
            return;
        }

        float h00 = get_heightmap_height((float)wrap_map(x),     (float)wrap_map(z));
        float h10 = get_heightmap_height((float)wrap_map(x + w), (float)wrap_map(z));
        float h01 = get_heightmap_height((float)wrap_map(x),     (float)wrap_map(z + h));
        float h11 = get_heightmap_height((float)wrap_map(x + w), (float)wrap_map(z + h));

        bool can_merge = true;

        for (int pz = z; pz <= z + h && can_merge; pz += min_step) {
            float tz = (float)(pz - z) / (float)h;
            for (int px = x; px <= x + w; px += min_step) {
                if (px < x + w && pz < z + h) {
                    if (get_heightmap_texture(wrap_map(px), wrap_map(pz)) != tex0) {
                        can_merge = false;
                        break;
                    }
                }

                float tx = (float)(px - x) / (float)w;
                float h_interp = (1.0f - tx) * (1.0f - tz) * h00
                               + tx          * (1.0f - tz) * h10
                               + (1.0f - tx) * tz          * h01
                               + tx          * tz          * h11;

                float h_real = get_heightmap_height((float)wrap_map(px), (float)wrap_map(pz));
                if (fabsf(h_real - h_interp) > height_tolerance) {
                    can_merge = false;
                    break;
                }
            }
        }

        if (can_merge) {
            if (tex0 >= 0 && tex0 < 10) {
                quads.push_back({x, z, w, h, tex0});
            }
            return;
        }

        int w1 = (w > min_step) ? (w / 2) : w;
        int w2 = w - w1;
        int h1 = (h > min_step) ? (h / 2) : h;
        int h2 = h - h1;

        self(self, x, z, w1, h1);
        if (w2 > 0) self(self, x + w1, z, w2, h1);
        if (h2 > 0) self(self, x, z + h1, w1, h2);
        if (w2 > 0 && h2 > 0) self(self, x + w1, z + h1, w2, h2);
    };

    subdivide(subdivide, chunk_x0, chunk_z0, CHUNK_SIZE, CHUNK_SIZE);

    // 3. Indexace hran větších čtverců pro zploštění T-junction vrcholů
    std::unordered_map<int, std::vector<Edge>> h_edges;
    std::unordered_map<int, std::vector<Edge>> v_edges;

    for (const auto& q : quads) {
        float h00 = get_heightmap_height((float)wrap_map(q.x),       (float)wrap_map(q.z));
        float h10 = get_heightmap_height((float)wrap_map(q.x + q.w), (float)wrap_map(q.z));
        float h01 = get_heightmap_height((float)wrap_map(q.x),       (float)wrap_map(q.z + q.h));
        float h11 = get_heightmap_height((float)wrap_map(q.x + q.w), (float)wrap_map(q.z + q.h));

        if (q.w > min_step) {
            h_edges[q.z].push_back({q.x, q.x + q.w, h00, h10});
            h_edges[q.z + q.h].push_back({q.x, q.x + q.w, h01, h11});
        }
        if (q.h > min_step) {
            v_edges[q.x].push_back({q.z, q.z + q.h, h00, h01});
            v_edges[q.x + q.w].push_back({q.z, q.z + q.h, h10, h11});
        }
    }

    auto get_vertex_snap = [&](int vx, int vz) -> SnapInfo {
        SnapInfo info;
        int best_span = 0;

        auto itH = h_edges.find(vz);
        if (itH != h_edges.end()) {
            for (const auto& e : itH->second) {
                if (vx > e.a && vx < e.b) {
                    int span = e.b - e.a;
                    if (span > best_span) {
                        best_span = span;
                        info.snapped = true;
                        info.ax = e.a; info.az = vz;
                        info.bx = e.b; info.bz = vz;
                        info.t = (float)(vx - e.a) / (float)span;
                        info.y = e.ha + info.t * (e.hb - e.ha);
                    }
                }
            }
        }

        auto itV = v_edges.find(vx);
        if (itV != v_edges.end()) {
            for (const auto& e : itV->second) {
                if (vz > e.a && vz < e.b) {
                    int span = e.b - e.a;
                    if (span > best_span) {
                        best_span = span;
                        info.snapped = true;
                        info.ax = vx; info.az = e.a;
                        info.bx = vx; info.bz = e.b;
                        info.t = (float)(vz - e.a) / (float)span;
                        info.y = e.ha + info.t * (e.hb - e.ha);
                    }
                }
            }
        }

        if (!info.snapped) {
            info.y = get_heightmap_height((float)wrap_map(vx), (float)wrap_map(vz));
        }
        return info;
    };

    auto calc_tri_cross = [](const point& a, const point& b, const point& c) -> ObjNormal {
        float e1x = b.x - a.x, e1y = b.y - a.y, e1z = b.z - a.z;
        float e2x = c.x - a.x, e2y = c.y - a.y, e2z = c.z - a.z;
        return {
            (e1y * e2z) - (e1z * e2y),
            (e1z * e2x) - (e1x * e2z),
            (e1x * e2y) - (e1y * e2x)
        };
    };

    auto normalize_n = [](ObjNormal n) -> ObjNormal {
        float len = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len > 0.00001f) {
            n.x /= len; n.y /= len; n.z /= len;
        } else {
            n = {0.0f, 1.0f, 0.0f};
        }
        return n;
    };

    // 4. První průchod: výpočet pozic a akumulace normál trojúhelníků
    struct BuiltQuad {
        Quad q;
        point p1, p2, p3, p4;
        SnapInfo s1, s2, s3, s4;
        ObjNormal flat_n1, flat_n2;
        bool use_smooth;
    };

    std::vector<BuiltQuad> built_quads;
    built_quads.reserve(quads.size());

    std::unordered_map<uint64_t, ObjNormal> smooth_normals;

    auto add_normal_accum = [&](int vx, int vz, const ObjNormal& n) {
        ObjNormal& acc = smooth_normals[make_key(vx, vz)];
        acc.x += n.x;
        acc.y += n.y;
        acc.z += n.z;
    };

    for (const auto& q : quads) {
        BuiltQuad bq;
        bq.q = q;

        bq.s1 = get_vertex_snap(q.x + q.w, q.z + q.h);
        bq.s2 = get_vertex_snap(q.x,       q.z + q.h);
        bq.s3 = get_vertex_snap(q.x,       q.z);
        bq.s4 = get_vertex_snap(q.x + q.w, q.z);

        bq.p1 = {(float)(q.x + q.w), bq.s1.y, (float)(q.z + q.h)};
        bq.p2 = {(float)q.x,         bq.s2.y, (float)(q.z + q.h)};
        bq.p3 = {(float)q.x,         bq.s3.y, (float)q.z};
        bq.p4 = {(float)(q.x + q.w), bq.s4.y, (float)q.z};

        ObjNormal c1 = calc_tri_cross(bq.p4, bq.p3, bq.p2);
        ObjNormal c2 = calc_tri_cross(bq.p4, bq.p2, bq.p1);

        bq.flat_n1 = normalize_n(c1);
        bq.flat_n2 = normalize_n(c2);

        bq.use_smooth = (bq.flat_n1.y >= smooth_min_ny && bq.flat_n2.y >= smooth_min_ny);

        if (bq.use_smooth) {
            add_normal_accum(q.x + q.w, q.z,       c1);
            add_normal_accum(q.x,       q.z,       c1);
            add_normal_accum(q.x,       q.z + q.h, c1);

            add_normal_accum(q.x + q.w, q.z,       c2);
            add_normal_accum(q.x,       q.z + q.h, c2);
            add_normal_accum(q.x + q.w, q.z + q.h, c2);
        }

        built_quads.push_back(bq);
    }

    for (auto& kv : smooth_normals) {
        kv.second = normalize_n(kv.second);
    }

    auto get_final_smooth_normal = [&](int vx, int vz, const SnapInfo& s) -> ObjNormal {
        if (s.snapped) {
            auto itA = smooth_normals.find(make_key(s.ax, s.az));
            auto itB = smooth_normals.find(make_key(s.bx, s.bz));
            if (itA != smooth_normals.end() && itB != smooth_normals.end()) {
                const ObjNormal& nA = itA->second;
                const ObjNormal& nB = itB->second;
                return normalize_n({
                    nA.x + s.t * (nB.x - nA.x),
                    nA.y + s.t * (nB.y - nA.y),
                    nA.z + s.t * (nB.z - nA.z)
                });
            }
        }
        auto it = smooth_normals.find(make_key(vx, vz));
        if (it != smooth_normals.end()) {
            return it->second;
        }
        return {0.0f, 1.0f, 0.0f};
    };

    // 5. Příprava meshů pro všech 10 textur
    mesh meshes[10];
    for (int k = 0; k < 10; k++) {
        meshes[k].castShadow = false;
        meshes[k].texture = textures[k];
        meshes[k].x = 0.0f;
        meshes[k].y = 0.0f;
        meshes[k].z = 0.0f;
    }

    // 6. Druhý průchod: sestavení geometrie + skirts pouze na okrajích chunku
    auto add_skirt_edge = [&](mesh& m, const point& a, const point& b,
                              const ObjNormal& na, const ObjNormal& nb, float depth) {
        point a_low = {a.x, a.y - depth, a.z};
        point b_low = {b.x, b.y - depth, b.z};

        m.vertices.push_back({a.x,     a.y,     a.z});     // vb - 4
        m.vertices.push_back({b.x,     b.y,     b.z});     // vb - 3
        m.vertices.push_back({a_low.x, a_low.y, a_low.z}); // vb - 2
        m.vertices.push_back({b_low.x, b_low.y, b_low.z}); // vb - 1

        m.uvs.push_back({0.0f, 0.0f});
        m.uvs.push_back({1.0f, 0.0f});
        m.uvs.push_back({0.0f, 1.0f});
        m.uvs.push_back({1.0f, 1.0f});

        m.normals.push_back(na); // vnb - 2
        m.normals.push_back(nb); // vnb - 1

        int vb  = (int)m.vertices.size();
        int vtb = (int)m.uvs.size();
        int vnb = (int)m.normals.size();

        ObjFace sf1, sf2;
        sf1.v[0]  = vb - 4;  sf1.v[1]  = vb - 2;  sf1.v[2]  = vb - 3;
        sf1.vt[0] = vtb - 4; sf1.vt[1] = vtb - 2; sf1.vt[2] = vtb - 3;
        sf1.vn[0] = vnb - 2; sf1.vn[1] = vnb - 2; sf1.vn[2] = vnb - 1;

        sf2.v[0]  = vb - 3;  sf2.v[1]  = vb - 2;  sf2.v[2]  = vb - 1;
        sf2.vt[0] = vtb - 3; sf2.vt[1] = vtb - 2; sf2.vt[2] = vtb - 1;
        sf2.vn[0] = vnb - 1; sf2.vn[1] = vnb - 2; sf2.vn[2] = vnb - 1;

        m.faces.push_back(sf1);
        m.faces.push_back(sf2);
    };

    for (const auto& bq : built_quads) {
        const Quad& q = bq.q;
        mesh& m = meshes[q.tex];

        m.uvs.push_back({0.0f,       (float)q.h});
        m.uvs.push_back({(float)q.w, (float)q.h});
        m.uvs.push_back({(float)q.w, 0.0f});
        m.uvs.push_back({0.0f,       0.0f});

        m.vertices.push_back({bq.p1.x, bq.p1.y, bq.p1.z}); // size - 4
        m.vertices.push_back({bq.p2.x, bq.p2.y, bq.p2.z}); // size - 3
        m.vertices.push_back({bq.p3.x, bq.p3.y, bq.p3.z}); // size - 2
        m.vertices.push_back({bq.p4.x, bq.p4.y, bq.p4.z}); // size - 1

        int v_base  = (int)m.vertices.size();
        int vt_base = (int)m.uvs.size();

        ObjFace f;
        f.vt[0] = vt_base - 1;
        f.vt[1] = vt_base - 2;
        f.vt[2] = vt_base - 3;
        f.v[0]  = v_base - 1; // p4
        f.v[1]  = v_base - 2; // p3
        f.v[2]  = v_base - 3; // p2

        ObjFace f2;
        f2.vt[0] = vt_base - 1;
        f2.vt[1] = vt_base - 3;
        f2.vt[2] = vt_base - 4;
        f2.v[0]  = v_base - 1; // p4
        f2.v[1]  = v_base - 3; // p2
        f2.v[2]  = v_base - 4; // p1

        ObjNormal n1, n2, n3, n4;

        if (bq.use_smooth) {
            n1 = get_final_smooth_normal(q.x + q.w, q.z + q.h, bq.s1);
            n2 = get_final_smooth_normal(q.x,       q.z + q.h, bq.s2);
            n3 = get_final_smooth_normal(q.x,       q.z,       bq.s3);
            n4 = get_final_smooth_normal(q.x + q.w, q.z,       bq.s4);

            m.normals.push_back(n1);
            m.normals.push_back(n2);
            m.normals.push_back(n3);
            m.normals.push_back(n4);

            int vn_base = (int)m.normals.size();
            f.vn[0]  = vn_base - 1;
            f.vn[1]  = vn_base - 2;
            f.vn[2]  = vn_base - 3;

            f2.vn[0] = vn_base - 1;
            f2.vn[1] = vn_base - 3;
            f2.vn[2] = vn_base - 4;
        } else {
            n1 = bq.flat_n2;
            n2 = bq.flat_n1;
            n3 = bq.flat_n1;
            n4 = bq.flat_n1;

            m.normals.push_back(bq.flat_n1);
            m.normals.push_back(bq.flat_n2);

            int vn_base = (int)m.normals.size();
            f.vn[0]  = f.vn[1]  = f.vn[2]  = vn_base - 2;
            f2.vn[0] = f2.vn[1] = f2.vn[2] = vn_base - 1;
        }

        m.faces.push_back(f);
        m.faces.push_back(f2);

        // Skirty pouze na vnějších hranách chunku (15 % velikosti okrajového čtverce)
        float skirt_depth = 0.15f * (float)std::max(q.w, q.h);

        if (q.z == chunk_z0)       add_skirt_edge(m, bq.p4, bq.p3, n4, n3, skirt_depth);
        if (q.x == chunk_x0)       add_skirt_edge(m, bq.p3, bq.p2, n3, n2, skirt_depth);
        if (q.z + q.h == chunk_z1) add_skirt_edge(m, bq.p2, bq.p1, n2, n1, skirt_depth);
        if (q.x + q.w == chunk_x1) add_skirt_edge(m, bq.p1, bq.p4, n1, n4, skirt_depth);
    }

    for (int k = 0; k < 10; k++) {
        if (!meshes[k].faces.empty()) {
            c->static_objects.push_back(std::move(meshes[k]));
        }
    }
}
void rend_map_other(chunk* c)
{
    if (!c) return;

    for (size_t i = 0; i < c->objects.size(); i++) {
        mesh m;
        if (c->lod==0){
            m=objects[c->objects[i]];
        } else {
            m=lqobjects[c->objects[i]];
        }
        if (m.lod_hide && c->lod>1){continue;}
        if (m.texture_type == 1) {
            m.texture = textures[m.texture];
        } else {
            m.texture = obj_textures[m.texture];
        }
        if (c->object_rots[i].x!=0.0f || c->object_rots[i].y!=0.0f ||c->object_rots[i].z!=0.0f){
            //odrotovat mesh
            rotate_mesh(&m,c->object_rots[i].x,c->object_rots[i].y,c->object_rots[i].z);
        }
        m.x = c->object_poses[i].x;
        m.y = c->object_poses[i].y;
        m.z = c->object_poses[i].z;

        c->static_objects.push_back(m);
    }
}
void unload_chunk_static(int cx, int cz){
    chunks[cx][cz]->static_objects.clear();
    chunks[cx][cz]->staticBuffers.clear();
}
void update_static_objects_chunk(int ccx,int ccz){
    // printf("update static buffers chunk\n");
    int cz=wrap_chunk(ccz);
    int cx=wrap_chunk(ccx);
    chunk* c= chunks[cx][cz];
    c->static_objects.clear();
    rend_map_terrain(ccz,ccx);
    // add_center_lines_to_road(cz,cx,0.15);
    rend_map_other(c);
    makeStaticBuffers(c,c->static_objects);
}
struct FrustumPlane {
    float a, b, c, d;
};

static FrustumPlane frustum_planes[6];


static void update_frustum_from_matrices(const float proj[16], const float view[16]) {
    float clip[16];

    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            clip[col * 4 + row] =
                proj[0 * 4 + row] * view[col * 4 + 0] +
                proj[1 * 4 + row] * view[col * 4 + 1] +
                proj[2 * 4 + row] * view[col * 4 + 2] +
                proj[3 * 4 + row] * view[col * 4 + 3];
        }
    }

    frustum_planes[0] = { clip[3] + clip[0], clip[7] + clip[4], clip[11] + clip[8],  clip[15] + clip[12] }; // Left
    frustum_planes[1] = { clip[3] - clip[0], clip[7] - clip[4], clip[11] - clip[8],  clip[15] - clip[12] }; // Right
    frustum_planes[2] = { clip[3] + clip[1], clip[7] + clip[5], clip[11] + clip[9],  clip[15] + clip[13] }; // Bottom
    frustum_planes[3] = { clip[3] - clip[1], clip[7] - clip[5], clip[11] - clip[9],  clip[15] - clip[13] }; // Top
    frustum_planes[4] = { clip[3] + clip[2], clip[7] + clip[6], clip[11] + clip[10], clip[15] + clip[14] }; // Near
    frustum_planes[5] = { clip[3] - clip[2], clip[7] - clip[6], clip[11] - clip[10], clip[15] - clip[14] }; // Far
}

bool is_chunk_visible(int cx, int cz) {
    if (cx < 0 || cx >= CHUNKS_SIZE || cz < 0 || cz >= CHUNKS_SIZE) return false;

    const chunk* c = chunks[cz][cx]; // oprava: pole je [cz][cx]
    if (!c) return false;

    const float chunk_w = (float)CHUNK_SIZE;
    // ter_x / ter_z odpovídají skutečným světovým souřadnicím i při wrapu mapy
    float min_x = c->ter_x * chunk_w;
    float max_x = (c->ter_x + 1) * chunk_w;
    float min_y = c->min;
    float max_y = c->max;
    float min_z = c->ter_z * chunk_w;
    float max_z = (c->ter_z + 1) * chunk_w;

    for (int i = 0; i < 6; i++) {
        const FrustumPlane& p = frustum_planes[i];
        float px = (p.a >= 0.0f) ? max_x : min_x;
        float py = (p.b >= 0.0f) ? max_y : min_y;
        float pz = (p.c >= 0.0f) ? max_z : min_z;

        if (p.a * px + p.b * py + p.c * pz + p.d < 0.0f) {
            return false;
        }
    }
    return true;
}

void check_for_chunks_visible(const float proj[16], const float view[16]) {
    update_frustum_from_matrices(proj, view);

    int visible_count = 0;
    for (auto& p : chunks_with_static_buffers) {
        int cz = p.first;
        int cx = p.second;
        chunk* c = chunks[cz][cx];
        if (c) {
            c->shall_render = is_chunk_visible(cx, cz); // oprava: (cx, cz)
            if (c->shall_render) visible_count++;
        }
    }

    // static Uint32 last_log = 0;
    // if (SDL_GetTicks() - last_log > 1000) {
    //     last_log = SDL_GetTicks();
    //     printf("Frustum visible: %d / %zu\n", visible_count, chunks_with_static_buffers.size());
    // }
}
#include <algorithm> // pro std::sort
#include <cmath>     // pro floorf, ceilf, sqrtf, remainderf

bool check_static_objects_update(StaticObjectsPlan& plan)
{
    plan.clear();

    float max_dist_sq = (float)render_distance * (float)render_distance;
    float map_world_size = (float)CHUNKS_SIZE * (float)CHUNK_SIZE;

    int levels = render_distance / map_lod_level_size;
    if (levels < 1) levels = 1;
    float lod_step = (float)render_distance / (float)levels;

    auto compute_lod = [&](float dist_sq) -> int {
        float dist = sqrtf(dist_sq);
        int lod = (int)(dist / lod_step);
        if (lod < 0) lod = 0;
        if (lod >= levels) lod = levels - 1;
        return lod;
    };

    // Nejkratší toroidální vzdálenost (na druhou) k warpnutému chunku (cz, cx)
    auto wrapped_chunk_dist_sq = [&](int cz, int cx) -> float {
        float center_z = (cz + 0.5f) * CHUNK_SIZE;
        float center_x = (cx + 0.5f) * CHUNK_SIZE;

        float dz = remainderf(center_z - z_pos, map_world_size);
        float dx = remainderf(center_x - x_pos, map_world_size);
        return dz * dz + dx * dx;
    };

    // Surová vzdálenost pro ne-warpnuté světové souřadnice (ccz, ccx)
    auto raw_chunk_dist_sq = [&](int ccz, int ccx) -> float {
        float center_z = (ccz + 0.5f) * CHUNK_SIZE;
        float center_x = (ccx + 0.5f) * CHUNK_SIZE;
        float dz = center_z - z_pos;
        float dx = center_x - x_pos;
        return dz * dz + dx * dx;
    };

    // 1. Vyhodit chunky za render_distance + přegenerovat ty, kterým se změnil LOD
    for (const auto& [cz, cx] : chunks_with_static_buffers) {
        float dist_sq = wrapped_chunk_dist_sq(cz, cx);

        if (dist_sq > max_dist_sq) {
            plan.to_unload.push_back({cz, cx});
        } else {
            chunk* c = chunks[cz][cx];
            if (c) {
                int target_lod = compute_lod(dist_sq);
                if (c->lod != target_lod) {
                    float center_z = (cz + 0.5f) * CHUNK_SIZE;
                    float center_x = (cx + 0.5f) * CHUNK_SIZE;
                    float dz = remainderf(center_z - z_pos, map_world_size);
                    float dx = remainderf(center_x - x_pos, map_world_size);

                    int ccz = (int)floorf((z_pos + dz) / CHUNK_SIZE);
                    int ccx = (int)floorf((x_pos + dx) / CHUNK_SIZE);

                    plan.to_reload.push_back({cz, cx, ccz, ccx, target_lod});
                }
            }
        }
    }

    // 2. Načíst nové chunky v dosahu render_distance (tato smyčka ti tam předtím vypadla)
    int center_cz = (int)floorf(z_pos / CHUNK_SIZE);
    int center_cx = (int)floorf(x_pos / CHUNK_SIZE);
    int chunk_range = (int)ceilf((float)render_distance / CHUNK_SIZE);

    for (int ccz = center_cz - chunk_range; ccz <= center_cz + chunk_range; ccz++) {
        for (int ccx = center_cx - chunk_range; ccx <= center_cx + chunk_range; ccx++) {
            float dist_sq = raw_chunk_dist_sq(ccz, ccx);
            if (dist_sq > max_dist_sq) continue;

            int cz = wrap_chunk(ccz);
            int cx = wrap_chunk(ccx);

            bool already_queued_or_loaded = false;
            for (const auto& [lcz, lcx] : chunks_with_static_buffers) {
                if (lcz == cz && lcx == cx) {
                    already_queued_or_loaded = true;
                    break;
                }
            }

            if (!already_queued_or_loaded) {
                for (const auto& task : plan.to_load) {
                    if (task.cz == cz && task.cx == cx) {
                        already_queued_or_loaded = true;
                        break;
                    }
                }
            }

            if (!already_queued_or_loaded) {
                chunk* c = chunks[cz][cx];
                if (!c) continue;
                plan.to_load.push_back({cz, cx, ccz, ccx, compute_lod(dist_sq)});
            }
        }
    }

    // Seřadit od nejvzdálenějšího po nejbližší, aby apply (přes .back()) načetla nejdřív okolí auta
    std::sort(plan.to_load.begin(), plan.to_load.end(), [&](const ChunkLoadTask& a, const ChunkLoadTask& b) {
        return raw_chunk_dist_sq(a.ccz, a.ccx) > raw_chunk_dist_sq(b.ccz, b.ccx);
    });
    std::sort(plan.to_reload.begin(), plan.to_reload.end(), [&](const ChunkReloadTask& a, const ChunkReloadTask& b) {
        return raw_chunk_dist_sq(a.ccz, a.ccx) > raw_chunk_dist_sq(b.ccz, b.ccx);
    });

    return !plan.empty();
}
int apply_static_objects_update(StaticObjectsPlan& plan, int max_chunks_per_frame)
{
    if (plan.empty()) return 0;
    // printf("apply %d\n", max_chunks_per_frame);
    int processed = 0;

    // 1. Mazání chunků mimo dosah
    while (!plan.to_unload.empty()) {
        auto [cz, cx] = plan.to_unload.back();
        plan.to_unload.pop_back();

        unload_chunk_static(cz, cx);

        for (auto it = chunks_with_static_buffers.begin(); it != chunks_with_static_buffers.end(); ++it) {
            if (it->first == cz && it->second == cx) {
                chunks_with_static_buffers.erase(it);
                break;
            }
        }
        // processed++; // odkomentuj, pokud chceš do vráceného počtu zahrnout i smazané chunky
    }

    // 2. Přegenerování LOD
    // 2. Přegenerovat LOD (teď už také dostává surové task.ccz, task.ccx!)
    while (!plan.to_reload.empty() && processed < max_chunks_per_frame) {
        ChunkReloadTask task = plan.to_reload.back();
        plan.to_reload.pop_back();

        chunk* c = chunks[task.cz][task.cx];
        if (c) {
            unload_chunk_static(task.cz, task.cx);
            c->lod = task.target_lod;
            update_static_objects_chunk(task.ccz, task.ccx);
            processed++;
        }
    }

    // 3. Načtení nových chunků
    while (!plan.to_load.empty() && processed < max_chunks_per_frame) {
        ChunkLoadTask task = plan.to_load.back();
        plan.to_load.pop_back();

        chunk* c = chunks[task.cz][task.cx];
        if (c) {
            c->lod = task.target_lod;
            update_static_objects_chunk(task.ccz, task.ccx);
            chunks_with_static_buffers.push_back({task.cz, task.cx});
            processed++;
        }
    }

    return processed;
}
void add_object(mesh m){
    objects.push_back(m);
    lqobjects.push_back(m);
}
void add_object(mesh m, mesh m_lq){
    objects.push_back(m);
    lqobjects.push_back(m_lq);
}
void add_object_to_world(float x, float y, float z, int object_id, Vec3 rot) {
    // 1. Převod souřadnic na indexy chunků
    int cx = (int)(x / CHUNK_SIZE);
    int cz = (int)(z / CHUNK_SIZE);

    // 2. Kontrola mezí pole (aby ti to nespadlo)
    if (cx < 0 || cx >= CHUNKS_SIZE || cz < 0 || cz >= CHUNKS_SIZE) {
        return;
    }

    // 3. Získání pointeru na chunk
    chunk* target = chunks[cz][cx];

    // 4. KONTROLA: Existuje ten chunk vůbec? (u pointerů nutné!)
    if (target == NULL) {
        // Tady bys ho mohl případně vytvořit, pokud bys chtěl
        return; 
    }

    // 5. Máme místo v poli [500]?
    if (target->objects.size() < 5000) {
        int idx = target->objects.size();

        // Uložení ID a pozice (používáme -> protože target je pointer)
        target->objects.push_back(object_id);
        target->object_poses.push_back({x, y, z});
        target->object_rots.push_back(rot);
    }
}
constexpr float MAX_OBB_SIZE = (float)(CHUNK_SIZE / OBB_SUBCHUNK_FRACTION);
constexpr float OBB_SPLIT_OVERLAP = 0.01f; // celkový překryv mezi dvěma sousedními boxy (1 cm)

// Pomocná funkce pro vložení jednoho (už malého) boxu do správného subchunku
static void insert_single_collision_box(const collision_box& box) {
    constexpr int SUBS_PER_CHUNK = CHUNK_SIZE / OBB_SUBCHUNK_FRACTION;
    int MAX_SUBS = CHUNKS_SIZE * SUBS_PER_CHUNK;

    float mid_x = (box.sx + box.ex) * 0.5f;
    float mid_z = (box.sz + box.ez) * 0.5f;

    int gx = (int)floorf(mid_x / (float)OBB_SUBCHUNK_FRACTION);
    int gz = (int)floorf(mid_z / (float)OBB_SUBCHUNK_FRACTION);

    if (gx < 0 || gz < 0 || gx >= MAX_SUBS || gz >= MAX_SUBS) {
        return;
    }

    int cx    = gx / SUBS_PER_CHUNK;
    int cz    = gz / SUBS_PER_CHUNK;
    int sub_x = gx % SUBS_PER_CHUNK;
    int sub_z = gz % SUBS_PER_CHUNK;

    chunk* target = chunks[cz][cx];
    if (target == NULL) return;

    target->obb_subchunks[sub_z][sub_x].collision_boxes.push_back(box);
}

void add_collision_box_to_world(collision_box box) {
    float size_x = box.center_entered ? (fabsf(box.hx) * 2.0f) : fabsf(box.ex - box.sx);
    float size_y = box.center_entered ? (fabsf(box.hy) * 2.0f) : fabsf(box.ey - box.sy);
    float size_z = box.center_entered ? (fabsf(box.hz) * 2.0f) : fabsf(box.ez - box.sz);

    int nx = (size_x > MAX_OBB_SIZE) ? (int)ceilf(size_x / MAX_OBB_SIZE) : 1;
    int nz = (size_z > MAX_OBB_SIZE) ? (int)ceilf(size_z / MAX_OBB_SIZE) : 1;

    if (nx == 1 && nz == 1) {
        insert_single_collision_box(box);
        return;
    }

    float mid_x = box.center_entered ? box.cx : (box.sx + box.ex) * 0.5f;
    float mid_y = box.center_entered ? box.cy : (box.sy + box.ey) * 0.5f;
    float mid_z = box.center_entered ? box.cz : (box.sz + box.ez) * 0.5f;

    float sub_sx = size_x / (float)nx;
    float sub_sz = size_z / (float)nz;
    float half_sub_y = size_y * 0.5f;
    float half_overlap = OBB_SPLIT_OVERLAP * 0.5f;

    float s_rx = sinf(box.rx), c_rx = cosf(box.rx);
    float s_ry = sinf(box.ry), c_ry = cosf(box.ry);
    float s_rz = sinf(box.rz), c_rz = cosf(box.rz);

    for (int ix = 0; ix < nx; ix++) {
        float min_lx = -size_x * 0.5f + (float)ix * sub_sx - (ix > 0 ? half_overlap : 0.0f);
        float max_lx = -size_x * 0.5f + (float)(ix + 1) * sub_sx + (ix < nx - 1 ? half_overlap : 0.0f);
        float ox = (min_lx + max_lx) * 0.5f;
        float half_sub_x = (max_lx - min_lx) * 0.5f;

        for (int iz = 0; iz < nz; iz++) {
            float min_lz = -size_z * 0.5f + (float)iz * sub_sz - (iz > 0 ? half_overlap : 0.0f);
            float max_lz = -size_z * 0.5f + (float)(iz + 1) * sub_sz + (iz < nz - 1 ? half_overlap : 0.0f);
            float oz = (min_lz + max_lz) * 0.5f;
            float half_sub_z = (max_lz - min_lz) * 0.5f;

            float x = ox, y = 0.0f, z = oz;
            if (box.matrix_entered) {
                x = box.im0 * ox + box.im2 * oz;
                y = box.im3 * ox + box.im5 * oz;
                z = box.im6 * ox + box.im8 * oz;
            } else {
                float x1 =  x * c_ry + z * s_ry;
                float z1 = -x * s_ry + z * c_ry;
                x = x1; z = z1;

                float y1 = y * c_rx - z * s_rx;
                float z2 = y * s_rx + z * c_rx;
                y = y1; z = z2;

                float x2 = x * c_rz - y * s_rz;
                float y2 = x * s_rz + y * c_rz;
                x = x2; y = y2;
            }

            float new_mid_x = mid_x + x;
            float new_mid_y = mid_y + y;
            float new_mid_z = mid_z + z;

            collision_box sub_box = box;
            sub_box.cx = new_mid_x;
            sub_box.cy = new_mid_y;
            sub_box.cz = new_mid_z;
            sub_box.hx = half_sub_x;
            sub_box.hy = half_sub_y;
            sub_box.hz = half_sub_z;

            sub_box.sx = new_mid_x - half_sub_x;
            sub_box.ex = new_mid_x + half_sub_x;
            sub_box.sy = new_mid_y - half_sub_y;
            sub_box.ey = new_mid_y + half_sub_y;
            sub_box.sz = new_mid_z - half_sub_z;
            sub_box.ez = new_mid_z + half_sub_z;

            insert_single_collision_box(sub_box);
        }
    }
}
void create_cube(float x, float y, float z, float scx, float scy, float scz, float rx, float ry, float rz, int tex_id, bool castShadow=true){
    rx/=RAD_DEG;
    ry/=RAD_DEG;
    rz/=RAD_DEG;
    mesh m;
    m.texture=tex_id;
    m.texture_type=1;
    m.castShadow = castShadow;
    float hx = scx * 0.5f;
    float hy = scy * 0.5f;
    float hz = scz * 0.5f;


    m.vertices.clear();
    m.uvs.clear();
    m.normals.clear();
    m.faces.clear();

    // ===== NORMALS (6 stěn) =====
    ObjNormal norms[6] = {
        { 0, 0, 1}, { 0, 0,-1},
        { 0, 1, 0}, { 0,-1, 0},
        { 1, 0, 0}, {-1, 0, 0}
    };
    for(int i=0;i<6;i++){
        ObjNormal n = norms[i];
        n = rotateNormal(n, rx, ry, rz);
        m.normals.push_back(n);
    }
    // ===== VERTICES (24, 4 na stěnu) =====
    ObjVertex verts[] = {
        {-hx,-hy, hz}, { hx,-hy, hz}, { hx, hy, hz}, {-hx, hy, hz}, // front
        {-hx,-hy,-hz}, {-hx, hy,-hz}, { hx, hy,-hz}, { hx,-hy,-hz}, // back
        {-hx, hy,-hz}, {-hx, hy, hz}, { hx, hy, hz}, { hx, hy,-hz}, // top
        {-hx,-hy,-hz}, { hx,-hy,-hz}, { hx,-hy, hz}, {-hx,-hy, hz}, // bottom
        { hx,-hy,-hz}, { hx, hy,-hz}, { hx, hy, hz}, { hx,-hy, hz}, // right
        {-hx,-hy,-hz}, {-hx,-hy, hz}, {-hx, hy, hz}, {-hx, hy,-hz}  // left
    };

    // ===== ROTACE VRCHOLŮ =====
    float sx = sinf(rx), cx = cosf(rx);
    float sy = sinf(ry), cy = cosf(ry);
    float sz = sinf(rz), cz = cosf(rz);

    for(int i=0;i<24;i++){
        float x = verts[i].x;
        float y = verts[i].y;
        float z = verts[i].z;

        // rotace Y
        float x1 = x*cy + z*sy;
        float z1 = -x*sy + z*cy;
        x = x1; z = z1;
        // rotace X
        float y1 = y*cx - z*sx;
        float z2 = y*sx + z*cx;
        y = y1; z = z2;
        // rotace Z
        float x2 = x*cz - y*sz;
        float y2 = x*sz + y*cz;
        x = x2; y = y2;

        verts[i].x = x;
        verts[i].y = y;
        verts[i].z = z;
    }

    for(int i=0;i<24;i++) m.vertices.push_back(verts[i]);

    // ===== UV 0..1 pro každý face (4 vrcholy) =====
    ObjUV faceUV[4] = { {0,0}, {1,0}, {1,1}, {0,1} };
    for(int f=0; f<6; f++){
        for(int i=0;i<4;i++) m.uvs.push_back(faceUV[i]);
    }

    // ===== FACES (2 trojúhelníky na stěnu) =====
    int faceVerts[6][4] = {
        {0,1,2,3}, {4,5,6,7}, {8,9,10,11},
        {12,13,14,15}, {16,17,18,19}, {20,21,22,23}
    };

    for(int f=0; f<6; f++){
        ObjFace t1, t2;

        // trojúhelník 1
        t1.v[0]=faceVerts[f][0]; t1.v[1]=faceVerts[f][1]; t1.v[2]=faceVerts[f][2];
        // trojúhelník 2
        t2.v[0]=faceVerts[f][0]; t2.v[1]=faceVerts[f][2]; t2.v[2]=faceVerts[f][3];

        // UV indexy
        t1.vt[0]=f*4+0; t1.vt[1]=f*4+1; t1.vt[2]=f*4+2;
        t2.vt[0]=f*4+0; t2.vt[1]=f*4+2; t2.vt[2]=f*4+3;

        // normály
        t1.vn[0]=t1.vn[1]=t1.vn[2]=f;
        t2.vn[0]=t2.vn[1]=t2.vn[2]=f;

        m.faces.push_back(t1);
        m.faces.push_back(t2);
    }







    // 2. VYTVOŘENÍ COLLISION BOXU
    collision_box box={};
    // Převedeme střed a scale na sx/ex formát
    box.sx = x - (scx * 0.5f);
    box.sy = y - (scy * 0.5f);
    box.sz = z - (scz * 0.5f);
    box.ex = x + (scx * 0.5f);
    box.ey = y + (scy * 0.5f);
    box.ez = z + (scz * 0.5f);
    
    // Rotace
    box.rx = rx;
    box.ry = ry;
    box.rz = rz;
    
    // friction
    box.friction=0.7f;
    add_collision_box_to_world(box);
    add_object(m);
    add_object_to_world(x,y,z,objects.size()-1);
    collision_boxes_count++;
    return;
}
void create_cube(float x, float y, float z, float scx, float scy, float scz, float rx, float ry, float rz, int tex_id, float friction, bool castShadow=true){
    rx/=RAD_DEG;
    ry/=RAD_DEG;
    rz/=RAD_DEG;
    mesh m;
    m.texture=tex_id;
    m.texture_type=1;
    m.castShadow = castShadow;
    float hx = scx * 0.5f;
    float hy = scy * 0.5f;
    float hz = scz * 0.5f;



    m.vertices.clear();
    m.uvs.clear();
    m.normals.clear();
    m.faces.clear();

    // ===== NORMALS (6 stěn) =====
    ObjNormal norms[6] = {
        { 0, 0, 1}, { 0, 0,-1},
        { 0, 1, 0}, { 0,-1, 0},
        { 1, 0, 0}, {-1, 0, 0}
    };
    for(int i=0;i<6;i++){
        ObjNormal n = norms[i];
        n = rotateNormal(n, rx, ry, rz);
        m.normals.push_back(n);
    }
    // ===== VERTICES (24, 4 na stěnu) =====
    ObjVertex verts[] = {
        {-hx,-hy, hz}, { hx,-hy, hz}, { hx, hy, hz}, {-hx, hy, hz}, // front
        {-hx,-hy,-hz}, {-hx, hy,-hz}, { hx, hy,-hz}, { hx,-hy,-hz}, // back
        {-hx, hy,-hz}, {-hx, hy, hz}, { hx, hy, hz}, { hx, hy,-hz}, // top
        {-hx,-hy,-hz}, { hx,-hy,-hz}, { hx,-hy, hz}, {-hx,-hy, hz}, // bottom
        { hx,-hy,-hz}, { hx, hy,-hz}, { hx, hy, hz}, { hx,-hy, hz}, // right
        {-hx,-hy,-hz}, {-hx,-hy, hz}, {-hx, hy, hz}, {-hx, hy,-hz}  // left
    };

    // ===== ROTACE VRCHOLŮ =====
    float sx = sinf(rx), cx = cosf(rx);
    float sy = sinf(ry), cy = cosf(ry);
    float sz = sinf(rz), cz = cosf(rz);

    for(int i=0;i<24;i++){
        float x = verts[i].x;
        float y = verts[i].y;
        float z = verts[i].z;

        // rotace Y
        float x1 = x*cy + z*sy;
        float z1 = -x*sy + z*cy;
        x = x1; z = z1;
        // rotace X
        float y1 = y*cx - z*sx;
        float z2 = y*sx + z*cx;
        y = y1; z = z2;
        // rotace Z
        float x2 = x*cz - y*sz;
        float y2 = x*sz + y*cz;
        x = x2; y = y2;

        verts[i].x = x;
        verts[i].y = y;
        verts[i].z = z;
    }

    for(int i=0;i<24;i++) m.vertices.push_back(verts[i]);

    // ===== UV 0..1 pro každý face (4 vrcholy) =====
    ObjUV faceUV[4] = { {0,0}, {1,0}, {1,1}, {0,1} };
    for(int f=0; f<6; f++){
        for(int i=0;i<4;i++) m.uvs.push_back(faceUV[i]);
    }

    // ===== FACES (2 trojúhelníky na stěnu) =====
    int faceVerts[6][4] = {
        {0,1,2,3}, {4,5,6,7}, {8,9,10,11},
        {12,13,14,15}, {16,17,18,19}, {20,21,22,23}
    };

    for(int f=0; f<6; f++){
        ObjFace t1, t2;

        // trojúhelník 1
        t1.v[0]=faceVerts[f][0]; t1.v[1]=faceVerts[f][1]; t1.v[2]=faceVerts[f][2];
        // trojúhelník 2
        t2.v[0]=faceVerts[f][0]; t2.v[1]=faceVerts[f][2]; t2.v[2]=faceVerts[f][3];

        // UV indexy
        t1.vt[0]=f*4+0; t1.vt[1]=f*4+1; t1.vt[2]=f*4+2;
        t2.vt[0]=f*4+0; t2.vt[1]=f*4+2; t2.vt[2]=f*4+3;

        // normály
        t1.vn[0]=t1.vn[1]=t1.vn[2]=f;
        t2.vn[0]=t2.vn[1]=t2.vn[2]=f;

        m.faces.push_back(t1);
        m.faces.push_back(t2);
    }








    // 2. VYTVOŘENÍ COLLISION BOXU
    collision_box box={};
    // Převedeme střed a scale na sx/ex formát
    box.sx = x - (scx * 0.5f);
    box.sy = y - (scy * 0.5f);
    box.sz = z - (scz * 0.5f);
    box.ex = x + (scx * 0.5f);
    box.ey = y + (scy * 0.5f);
    box.ez = z + (scz * 0.5f);
    
    // Rotace
    box.rx = rx;
    box.ry = ry;
    box.rz = rz;

    // friction
    box.friction=friction;

    add_collision_box_to_world(box);
   add_object(m);
    add_object_to_world(x,y,z,objects.size()-1);
    collision_boxes_count++;
    return;
}
void create_ramp(float x, float y, float z, int steps, float width, float thickness, float length, float angle) {
    float xp=0.0f;
    float yp=thickness/-2.0f;
    float ang=(angle/((float)steps))/2.0f;
    float ang2=0.0f;
    for (i=0;i<steps;i++){
        create_cube(x+xp,y+yp,z,length,thickness,width,0.0f,0.0f,ang,3);
        ang+=angle/(float)steps-1.0f;
        ang2+=angle/(float)steps-1.0f;
        xp+=cosf(ang2/RAD_DEG)*length;
        yp+=sinf(ang2/RAD_DEG)*length;
    }
}
void create_ramp_z(float x, float y, float z, int steps, float width, float thickness, float length, float angle, float Yrot, float friction, float startangle) {
    Yrot-=90.0f;
    float xp = 0.0f;
    float zp = 0.0f;
    float yp = thickness / -2.0f; // Počáteční offset výšky
    // Úhel pro rotaci kostky kolem Z (stoupání)
    float angZ = (angle / (float)steps) / 2.0f;
    // Úhel pro směr posunu (kumulativní)
    float pathAngleZ = startangle;

    for (int i = 0; i < steps; i++) {
        // Vypočítáme aktuální střed kostky ve světě
        // Musíme promítnout horizontální posun (xp) do os X a Z podle Yrot
        float worldX = x + xp * cosf(Yrot / RAD_DEG);
        float worldZ = z - xp * sinf(Yrot / RAD_DEG); // Mínus pro standardní rotaci
        float worldY = y + yp;

        // Vytvoříme kostku s rotací Yrot (kam rampa míří) a angZ (jak moc stoupá)
        if (Yrot==90.0f || Yrot==-270.0f){
            create_cube(worldX, worldY, worldZ, width, thickness, length, angZ, Yrot+90.0f, 0.0f, 3, friction);
        } else {
            create_cube(worldX, worldY, worldZ, width, thickness, length, -angZ, Yrot+90.0f, 0.0f, 3, friction);
        }


        // V create_ramp_z změň volání create_cube na:
        // Místo: create_cube(..., -angZ, Yrot+90.0f, 0.0f, ...)
        // create_cube(worldX, worldY, worldZ, width, thickness, length, 0.0f, Yrot + 90.0f, angZ, 3, friction);

        
        // Aktualizujeme úhly pro další krok
        float stepDiff = angle / (float)steps;
        angZ += stepDiff;
        pathAngleZ += stepDiff;

        // Výpočet horizontálního a vertikálního kroku
        float horizontalStep = cosf(pathAngleZ / RAD_DEG) * length;
        float verticalStep = sinf(pathAngleZ / RAD_DEG) * length;

        // xp zde funguje jako "vzdálenost od startu na mapě"
        xp += horizontalStep;
        yp += verticalStep;
    }
}
void create_ramp_x(float x, float y, float z, int steps, float width, float thickness, float length, float angle, float Yrot, float friction, float startangle) {
    float xp = 0.0f;
    float zp = 0.0f;
    float yp = thickness / -2.0f; // Počáteční offset výšky
    Yrot-=90.0f;
    // Úhel pro rotaci kostky kolem Z (stoupání)
    float angZ = (angle / (float)steps) / 2.0f;
    // Úhel pro směr posunu (kumulativní)
    float pathAngleZ = startangle;

    for (int i = 0; i < steps; i++) {
        // Vypočítáme aktuální střed kostky ve světě
        // Musíme promítnout horizontální posun (xp) do os X a Z podle Yrot
        float worldX = x + xp * cosf(Yrot / RAD_DEG);
        float worldZ = z - xp * sinf(Yrot / RAD_DEG); // Mínus pro standardní rotaci
        float worldY = y + yp;

        // Vytvoříme kostku s rotací Yrot (kam rampa míří) a angZ (jak moc stoupá)
        create_cube(worldX, worldY, worldZ, length, thickness, width, 0.0f, Yrot, angZ, 3, friction);

        // Aktualizujeme úhly pro další krok
        float stepDiff = angle / (float)steps;
        angZ += stepDiff;
        pathAngleZ += stepDiff;

        // Výpočet horizontálního a vertikálního kroku
        float horizontalStep = cosf(pathAngleZ / RAD_DEG) * length;
        float verticalStep = sinf(pathAngleZ / RAD_DEG) * length;

        // xp zde funguje jako "vzdálenost od startu na mapě"
        xp += horizontalStep;
        yp += verticalStep;
    }
}
void create_ramp(float x, float y, float z, int steps, float width, float thickness, float length, float angle, float Yrot, float friction){
    if (Yrot==0.0f || abs(Yrot)==180.0f){
        create_ramp_z(x,  y,  z,  steps,  width,  thickness,  length,  angle,  Yrot,  friction, 0.0f);
    } else {
        create_ramp_x(x,  y,  z,  steps,  width,  thickness,  length,  angle,  Yrot,  friction, 0.0f);
    }
}
void create_ramp(float x, float y, float z, int steps, float width, float thickness, float length, float angle, float Yrot, float friction, float startangle) {
    if (steps <= 0) return;

    float stepDiff = angle / (float)steps;
    float ang = startangle + stepDiff * 0.5f;

    // Směr v XZ rovině (Yrot = 0 -> +Z, 90 -> +X, 180 -> -Z, 270 -> -X)
    float radY = Yrot / RAD_DEG;
    float dirX = sinf(radY);
    float dirZ = cosf(radY);

    // Offset ze středu horní startovní hrany do středu 1. kostky (podél normály dolů)
    float radA = ang / RAD_DEG;
    float halfT = thickness * 0.5f;
    float halfL = length * 0.5f;
    float dist = sinf(radA) * halfT;
    float yp   = -cosf(radA) * halfT;

    for (int i = 0; i < steps; i++) {
        float worldX = x + dist * dirX;
        float worldZ = z + dist * dirZ;
        float worldY = y + yp;

        // Pro pořadí rotací v enginu: nejprve X, pak Y (při rz = 0 se aplikuje R_y * R_x)
 float radPitch = ang / RAD_DEG;
float rx = -asinf(sinf(radPitch) * cosf(radY));
float rz = atan2f(sinf(radPitch) * sinf(radY), cosf(radPitch));

// Kompenzace drobného natočení v XZ, které způsobí kombinace Rx * Rz
float fx = cosf(radPitch) * sinf(radY);
float fy = sinf(radPitch);
float fz = cosf(radPitch) * cosf(radY);
float y1 = fy * cosf(-rx) - fz * sinf(-rx);
float z1 = fy * sinf(-rx) + fz * cosf(-rx);
float ux = fx * cosf(-rz) - y1 * sinf(-rz);
float ry = atan2f(ux, z1);

create_cube(worldX, worldY, worldZ, width, thickness, length, rx * RAD_DEG, ry * RAD_DEG, rz * RAD_DEG, 3, friction);
        float nextAng = ang + stepDiff;
        float nextRad = nextAng / RAD_DEG;

        // Přesné navázání horních ploch hranou na hranu
        dist += halfL * (cosf(radA) + cosf(nextRad)) + halfT * (sinf(nextRad) - sinf(radA));
        yp   += halfL * (sinf(radA) + sinf(nextRad)) - halfT * (cosf(nextRad) - cosf(radA));

        ang = nextAng;
        radA = nextRad;
    }
}
void create_loop(float x, float y, float z, int steps, float width, float thickness, float length, float friction) {
    float xp=0.0f;
    float yp=thickness/-2.0f;
    float zp=0.0f;
    float ang=(360.0f/((float)steps))/2.0f;
    float ang2=0.0f;
    for (i=0;i<steps;i++){
        create_cube(x+xp,y+yp,z+zp,length,thickness,width,0.0f,0.0f,ang,3,friction);
        ang+=360.0f/(float)steps;
        ang2+=360.0f/(float)steps;
        xp+=cosf(ang2/RAD_DEG)*length;
        yp+=sinf(ang2/RAD_DEG)*length;
        zp+=width/(float)steps;
    }
}
void create_loop_v2(float x, float y, float z, int steps, float width, float thickness, float radius) {
    float stepAngle = 360.0f / (float)steps;
    float segmentLength = 2.0f * radius * sinf((180.0f / (float)steps) / RAD_DEG);

    // Starting at 270 degrees puts the first segment at the very bottom
    for (int i = 0; i < steps; i++) {
        float currentAngleDeg = 270.0f + (i * stepAngle);
        float currentAngleRad = currentAngleDeg / RAD_DEG;

        // X and Z stay similar, but Y is shifted by +radius so the bottom is at 'y'
        float cx = x + cosf(currentAngleRad) * radius;
        float cy = y + radius + sinf(currentAngleRad) * radius; 
        
        // Z moves forward to create space so you don't hit the back of the loop
        float cz = z + (i * (width / (float)steps));

        // Rotation: For RZ to follow the circle perfectly
        float rz = currentAngleDeg + 90.0f;

        create_cube(cx, cy, cz, segmentLength, thickness, width, 0.0f, 0.0f, rz, 3);
    }
}
void add_tree(int x, int y){
    float tree_h = mapgen_get_heightmap_height(y, x);
    int type=randint(0,2);
    collision_box box={};
    int obj=0;
    if (type==0){
        // vytvoření kolizního boxu
        box.sx = y - 0.4f;
        box.sy = tree_h;
        box.sz = x - 0.4f;
        box.ex = y + 0.4f;
        box.ey = tree_h + 2.0f;
        box.ez = x + 0.4f;
        obj=OBJ_TREE_IDX;
    } else if (type==1){
        // vytvoření kolizního boxu
        box.sx = y - 0.4f;
        box.sy = tree_h;
        box.sz = x - 0.4f;
        box.ex = y + 0.4f;
        box.ey = tree_h + 3.0f;
        box.ez = x + 0.4f;
        obj=OBJ_HIGHTREE_IDX;
    } else if (type==2){
        // vytvoření kolizního boxu
        box.sx = y - 0.4f;
        box.sy = tree_h;
        box.sz = x - 0.4f;
        box.ex = y + 0.4f;
        box.ey = tree_h + 5.0f;
        box.ez = x + 0.4f;
        obj=OBJ_SMRK_IDX;
    }
    add_collision_box_to_world(box);

    // přidání vizuálního objektu stromu
    add_object_to_world(y, tree_h, x, obj);
}
void add_klady(int x, int y){
    // printf("[add klady] making klady at %d %d\n", x,y);
    float tree_h = mapgen_get_heightmap_height(y, x);
    float w=1.94;
    collision_box box={};
        box.sx = y - 1.12;
        box.sy = tree_h-0.15f;
        box.sz = x - w;
        box.ex = y + 1.12;
        box.ey = tree_h+0.15f;
        box.ez = x + w;
    add_collision_box_to_world(box);
        box.sx = y - 0.95;
        box.sy = tree_h+0.15;
        box.sz = x - w;
        box.ex = y + 0.95;
        box.ey = tree_h + 0.41f;
        box.ez = x + w;
    add_collision_box_to_world(box);
        box.sx = y - 0.8;
        box.sy = tree_h+0.41;
        box.sz = x - w;
        box.ex = y + 0.8;
        box.ey = tree_h + 0.68f;
        box.ez = x + w;
    add_collision_box_to_world(box);
        box.sx = y - 0.63;
        box.sy = tree_h+0.68;
        box.sz = x - w;
        box.ex = y + 0.63;
        box.ey = tree_h + 0.95f;
        box.ez = x + w;
    add_collision_box_to_world(box);

    // přidání vizuálního objektu stromu
    add_object_to_world(y, tree_h, x, OBJ_KLADY_IDX);
}
void add_bush(int x, int y){
    int type=randint(0,1);
    float h = mapgen_get_heightmap_height(y, x);
    add_object_to_world(y, h, x, type+OBJ_SMALLBUSH_IDX);
}
void add_deadbush(int x, int y){
    // int type=randint(0,1);
    float h = mapgen_get_heightmap_height(y, x);
    add_object_to_world(y, h, x, OBJ_DEADBUSH_IDX);
}

void gen_forest(float cx, float cz, float radius, int density = 50) {
    struct TreePos {
        float j;
        float k;
        bool valid;
    };

    // Subfunkce pro vygenerování a ověření pozice jednoho stromu
    auto get_tree_pos = [&]() -> TreePos {
        float j = cx - radius + (float)randint(0, (int)(2 * radius));
        float k = cz - radius + (float)randint(0, (int)(2 * radius));

        // Zkontrolovat, jestli je uvnitř kruhu
        float dx = j - cx;
        float dz = k - cz;
        if (dx * dx + dz * dz > radius * radius) {
            return {0.0f, 0.0f, false};
        }

        // Zkontrolovat výšku terénu
        float tree_h = mapgen_get_heightmap_height(j, k);
        if (tree_h > 250.0f) {
            return {0.0f, 0.0f, false};
        }

        return {j, k, true};
    };

    int num_trees = (int)(3.14f * radius * radius * density / 100.0f);

    for (int t = 0; t < num_trees; t++) {
        TreePos pos = get_tree_pos();
        if (pos.valid) {
            // if (get_heightmap_texture(pos.j,pos.k)!=1)
            // add_tree(pos.k, pos.j);
            tree_pos_cache.push_back({pos.k,pos.j});
        }
    }
    for (int t = 0; t < num_trees*2; t++) {
        TreePos pos = get_tree_pos();
        if (pos.valid) {
            // add_bush(pos.k, pos.j);
            bush_pos_cache.push_back({pos.k,pos.j});
        }
    }




// printf("[gen forest] making klady...\n");
    float angle = (float)randint(0, 359) * (3.14159265f / 180.0f);

    float j = cx + radius * cosf(angle);
    float k = cz + radius * sinf(angle);

    float start_h = mapgen_get_heightmap_height(j, k);
    Vec3 last_pos = {k, start_h, j};
    int num_klady=num_trees/700;
    if (num_klady<2){
        num_klady=2;
    }
    flaot closest_d=1e9;
    Vec3 closest_pos={0.0f, 0.0f, 0.0f};
    for (auto& p:roadpoints){
        float dx=last_pos.x-p.x;
        float dz=last_pos.z-p.y;
        if (dx*dx+dz*dz<closest_d){
            closest_d=dx*dx+dz*dz;
            closest_pos.x=p.x;
            closest_pos.z=p.y;
            closest_pos.y=p.h;
        }
    }
    if (!gen_road(last_pos,closest_pos,2.0f,false, 100.0f)){
        gen_road_2(last_pos, closest_pos, 2.0f, 20.0f, 10,0.8f, 2.0f, 0.5f);
    }
    for (int t = 0; t < num_klady; t++) {
        float a = (float)randint(0, 359) * (3.14159265f / 180.0f);
        float u = (float)randint(0, 1000) / 1000.0f;
        float r = (radius * 0.7f) * sqrtf(u);

        float pj = cx + r * cosf(a);
        float pk = cz + r * sinf(a);
        float h  = mapgen_get_heightmap_height(pj, pk);
        if (h>250.0f){continue;}
        add_klady(pk, pj);
        Vec3 pos = {pk, h, pj};
        gen_road_2(last_pos, pos, 2.0f, 20.0f, 5,0.2f, 2.0f, 0.5f);
        last_pos = pos;
    }
}
void place_trees(){
    printf("placing trees...\n");
    for (auto& p:tree_pos_cache){
        if (get_heightmap_texture(p.y,p.x)!=1 && get_heightmap_texture(p.y,p.x)!=6){
            add_tree(p.x,p.y);
        }
    }
    printf("bushes...\n");
    for (auto& p:bush_pos_cache){
        if (get_heightmap_texture(p.y,p.x)!=1 && get_heightmap_texture(p.y,p.x)!=6){
            if (get_heightmap_texture(p.y,p.x)==5){
                add_deadbush(p.x,p.y);
            } else {
                add_bush(p.x,p.y);
            }
        }
    }
    printf("placing trees done\n");

}

void add_retarder(float x, float y, float z, float roty){
    #define RETARDER_FFAT 0.35f
    #define RETARDER_FAT 0.28f
    #define RETARDER_MFAT 0.20f
    #define RETARDER_SFAT 0.12f
    #define RETARDER_LENGTH 6.0f
    collision_box box={};
    box.friction=0.5f;
    box.ry=roty/RAD_DEG;
    box.sx=x-(RETARDER_LENGTH/2.0f);
    box.sy=y-0.1f;
    box.sz=z-(RETARDER_FFAT);
    box.ex=x+(RETARDER_LENGTH/2.0f);
    box.ey=y+0.03f;
    box.ez=z+(RETARDER_FFAT);
    add_collision_box_to_world(box);
    box.sx=x-(RETARDER_LENGTH/2.0f);
    box.sy=y;
    box.sz=z-(RETARDER_FAT);
    box.ex=x+(RETARDER_LENGTH/2.0f);
    box.ey=y+0.06f;
    box.ez=z+(RETARDER_FAT);
    add_collision_box_to_world(box);
    box.sx=x-(RETARDER_LENGTH/2.0f);
    box.sy=y;
    box.sz=z-(RETARDER_MFAT);
    box.ex=x+(RETARDER_LENGTH/2.0f);
    box.ey=y+0.09f;
    box.ez=z+(RETARDER_MFAT);
    add_collision_box_to_world(box);
    box.sx=x-(RETARDER_LENGTH/2.0f);
    box.sy=y;
    box.sz=z-(RETARDER_SFAT);
    box.ex=x+(RETARDER_LENGTH/2.0f);
    box.ey=y+0.12f;
    box.ez=z+(RETARDER_SFAT);
    add_collision_box_to_world(box);

    mesh m=objects[OBJ_RETARDER_IDX];
    mesh m2=lqobjects[OBJ_RETARDER_IDX];
    rotate_mesh(&m, 0.0f, roty/RAD_DEG, 0.0f);
    rotate_mesh(&m2, 0.0f, roty/RAD_DEG, 0.0f);
    add_object(m,m2);
    add_object_to_world(x, y, z, objects.size() - 1);


    // create_cube(x+1,y+1,z+1,10.0f,10.0f,10.0f,0.0f,0.0f,0.0f,2,0.5); // was used for debug
}
void add_stopsign(float x, float y, float z, float roty){
    collision_box box;
    #define SIGN_FAT 0.6f
    roty+=180.0f;
    box.friction=0.9f;
    box.ry=roty/RAD_DEG;
    box.sx=x-(SIGN_FAT/2.0f);
    box.sy=y-0.15f;
    box.sz=z-(SIGN_FAT/2.0f);
    box.ex=x+(SIGN_FAT/2.0f);
    box.ey=y+2.20f;
    box.ez=z+(SIGN_FAT/2.0f);
    add_collision_box_to_world(box);
    
    mesh m=load_obj("assets/objects/stop.obj", "assets/objects/textures/stop.png");
    rotate_mesh(&m, 0.0f, roty/RAD_DEG, 0.0f);
   add_object(m);
    add_object_to_world(x, y, z, objects.size() - 1);
}
void add_retarders_to_road(float chance)
{
    float RAD2DEG = 180.0f / 3.1415926f;

    for (size_t i = 0; i < roadparts.size(); i++)
    {
        if ((float)rand() / (float)RAND_MAX > chance)
            continue;

        auto &p = roadparts[i];

        auto &a = roadpoints[p.p1];
        auto &b = roadpoints[p.p2];

        // ===== midpoint =====
        float mx = (a.y + b.y) * 0.5f;
        float my = (a.h + b.h) * 0.5f;
        float mz = (a.x + b.x) * 0.5f;

        // ===== direction =====
        float dx = b.y - a.y;
        float dz = b.x - a.x;

        float len = sqrtf(dx*dx + dz*dz);
        if (len < 1e-6f) continue;

        dx /= len;
        dz /= len;

        // ===== yaw (rotation around Y) =====
        float yaw = atan2f(dx, dz); // nebo atan2(z,x) podle os

        // ===== small random offset (optional goofy vibe) =====
        float offset = ((rand() % 100) / 100.0f - 0.5f) * 0.5f;

        mx += dx * offset;
        mz += dz * offset;

        // ===== spawn =====
        add_retarder(mx, my, mz, yaw * RAD2DEG);
        printf("Added retarder at (%.2f, %.2f, %.2f) with yaw %.2f\n", mx, my, mz, yaw * RAD2DEG);
    }
}
void gen_map_other()
{
    printf("generating other...\n");
    if (selected_map!=0){
        printf("generating trees...\n");
        // for (i=0;i<(int)((float)((MAP_SIZE)*(MAP_SIZE))/100000.0f);i++){
        //     j=randint(0, MAP_SIZE);
        //     k=randint(0, MAP_SIZE);
        //     tree_h=get_heightmap_height((float)j,(float)k);
        //     collision_box box;
        //     box.sx=(float)j-0.4f;
        //     box.sy=tree_h;
        //     box.sz=(float)k-0.4f;
        //     box.ex=(float)j+0.4f;
        //     box.ey=tree_h+2.0f;
        //     box.ez=(float)k+0.4f;
        //     add_collision_box_to_world(box);
        //     if (j>TREE_QUALITY_DISTANCE || k>TREE_QUALITY_DISTANCE){
        //         add_object_to_world((float)j, tree_h, (float)k, 1);
        //     } else {
        //         add_object_to_world((float)j, tree_h, (float)k, 1);
        //     }
        // }
        // for (i=0;i<(int)((float)((MAP_SIZE)*(MAP_SIZE))/1000000.0f);i++){
        for (int fr=0;fr<80;fr++){
            progress_bar((float)fr/20.0f, "Generating forests...");
            j=randint(0, MAP_SIZE);
            k=randint(0, MAP_SIZE); 
            int forest_size=150; 
            printf("making forest at %d, %d\n", j,k);
            for (l=0;l<2;l++){
                j=randint(j-(int)((float)forest_size*0.6f), j+(int)((float)forest_size*0.6f));
                k=randint(k-(int)((float)forest_size*0.6f), k+(int)((float)forest_size*0.6f));
                gen_forest(j,k,forest_size,3);

            }
        }
        printf("forests done\n");
        collision_boxes[0].sx=10.0f;
        collision_boxes[0].sy=0.0f;
        collision_boxes[0].sz=10.0f;
        collision_boxes[0].ex=11.0f;
        collision_boxes[0].ey=10.0f;
        collision_boxes[0].ez=11.0f;


    } else {
        printf("generating trees...\n");
        collision_boxes_count=0;
        for (i=0;i<80;i++){
            j=randint(50, 100);
            k=randint(50, 100);
            add_tree(k,j);
            // tree_h=mapgen_get_heightmap_height((float)j,(float)k);
            // collision_box box={};
            // box.sx=(float)j-0.4f;
            // box.sy=tree_h;
            // box.sz=(float)k-0.4f;
            // box.ex=(float)j+0.4f;
            // box.ey=tree_h+2.0f;
            // box.ez=(float)k+0.4f;
            // add_collision_box_to_world(box);
            // collision_boxes_count++;
            // if (j>TREE_QUALITY_DISTANCE || k>TREE_QUALITY_DISTANCE){
            //     add_object_to_world((float)j, tree_h, (float)k, 0);
            // } else {
            //     add_object_to_world((float)j, tree_h, (float)k, 0);
            // }
        }
        for (i=0;i<120;i++){
            j=randint(50, 100);
            k=randint(50, 100);
            add_bush(k,j);
        }
        add_klady(50,100);


        // the wall at the begining of the map
        create_cube(100.0f, 1.0f, 0.5f, 200.0f, 2.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1, 0.9f);

        // the goofyahh cube at the beggining of the map
        create_cube(5,1,5,2,2,2,0,1.0f,2.0f,1);

        create_cube(10,-0.4,50, 5,1,3, -5.0f,0.0f,0.0f,1);
        create_cube(10,0.11,53, 5,1,3, -15.0f,0.0f,0.0f,1);
        create_cube(10,1.15,55.85, 5,1,3, -25.0f,0.0f,0.0f,1);
        create_ramp(30.0f, 0.0f, 50.0f, 3, 10.0f, 1.0f, 4.0f, 30.0f);
        create_loop(50.0f, 0.0f, 10.0f, 30, 10.0f, 2.0f, 3.0f, 0.7f);
        create_cube(111.2f,0.25f,228.0f,  0.5f,2.0f,0.5f,  0.0f,0.0f,0.0f,  1);
        //green walls on the slope
        for (i=0;i<10;i++){
            float offy=33.3f;
            float offz=66.6f;
            create_cube(110.0f+(float)i*3.0f,50.5f+offy,120.0f-offz,  0.1f,1.0f,74.5f, 26.57f, 0.0f, 0.0f, 2, 0.9f, false);
            create_cube(110.0f+(float)i*3.0f,50.5f,120.0f,            0.1f,1.0f,74.5f, 26.57f, 0.0f, 0.0f, 2, 0.9f, false);
            create_cube(110.0f+(float)i*3.0f,50.5f-offy,120.0f+offz,  0.1f,1.0f,74.5f, 26.57f, 0.0f, 0.0f, 2, 0.9f, false);
        }


        create_ramp(130.0f,0.0f,224.0f, 10, 40.0f, 0.2f, 1.0f,26.5, 180.0f, 0.5f);
        create_ramp(115.0f,0.0f,229.0f, 28, 4.0f, 0.2f, 1.5f,80.0f, 0.0f, 0.05f);
        create_cube(117.0f,0.25f,228.0f,  0.5f,2.0f,0.5f,  0.0f,0.0f,0.0f,  1);
        create_cube(120.0f,1.5f,232.0f,  3.0f,1.0f,13.0f,  5.0f,0.0f,0.0f,  1, 0.5f); //flatenner
        create_cube(123.5f,1.0f,227.0f,  3.0f,4.0f,0.5f,  0.0f,0.0f,0.0f,  1, 0.1f);
        create_ramp(128.0f, 0.0f, 230.0f, 3, 1.5f, 1.0f, 3.0f, 30.0f, 0.0f, 0.0f);
        // those ramps nex to each other getting bigger
        create_ramp(45.0f, 0.0f, 100.0f, 13, 5.0f, 1.0f, 2.5f, 144.0f, 0.0f, 1.0f);
        create_ramp(40.0f, 0.0f, 100.0f, 12, 5.0f, 1.0f, 2.4f, 127.0f, 0.0f, 1.0f);
        create_ramp(35.0f, 0.0f, 100.0f, 11, 5.0f, 1.0f, 2.3f, 110.0f, 0.0f, 1.0f);
        create_ramp(30.0f, 0.0f, 100.0f, 10, 5.0f, 1.0f, 2.2f, 93.0f, 0.0f, 0.9f);
        create_ramp(25.0f, 0.0f, 100.0f,  9, 5.0f, 1.0f, 2.1f, 76.0f, 0.0f, 0.9f);
        create_ramp(20.0f, 0.0f, 100.0f,  8, 5.0f, 1.0f, 2.0f, 59.0f, 0.0f, 0.7f);
        create_ramp(15.0f, 0.0f, 100.0f,  7, 5.0f, 1.0f, 1.9f, 42.0f, 0.0f, 0.5f);
        create_ramp(10.0f, 0.0f, 100.0f,  6, 5.0f, 1.0f, 1.8f, 25.0f, 0.0f, 0.3f);
        create_ramp( 5.0f, 0.0f, 100.0f,  5, 5.0f, 1.0f, 1.8f, 10.0f, 0.0f, 0.1f);

        // the U ramp thing
        create_ramp(101.0f,0.0f,100.0f, 15, 30.0f, 1.0f, 1.3f, 180.0f, 90.0f, 1.0f);

        //ice
        create_cube(75.0f,0.0f,120.0f, 50.0f, 0.1f, 50.0f, 0.0f, 0.0f, 0.0f, 1,1.0f, false);

        // the right wall next to the slope
        create_cube(108.9f,1.0f,25.0f, 0.5f,2.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(108.9f,1.0f,75.0f, 0.5f,2.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(108.9f,1.0f,125.0f, 0.5f,2.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(108.9f,1.0f,175.0f, 0.5f,2.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(108.9f,1.0f,208.0f, 0.5f,2.0f,16.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        
        // the left wall next to the slope
        create_cube(150.9f,2.0f,25.0f, 0.5f,4.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(150.9f,2.0f,75.0f, 0.5f,4.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(150.9f,2.0f,125.0f, 0.5f,4.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(150.9f,2.0f,175.0f, 0.5f,4.0f,50.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);
        create_cube(150.9f,2.0f,208.0f, 0.5f,4.0f,16.0f, 0.0f,0.0f,0.0f, 3, 0.5f, false);

        // those goofyahh ramps with walls
        // create_ramp(170.0f,0.0f,  30.0f,  40,  40.0f, 1.0f, 1.5f, 90.0f, 180.0f, 0.5f);
        // create_cube(170.0f,80.0f, -7.6f,       40.0f, 100.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3,0.5f, false);
        // create_ramp(170.0f,120.0f,-7.6f,  40, 40.0f, 1.6f, 1.5f, 90.0f, 180.0f, 0.5f, 90.0f);
        // create_cube(170.0f,100.0f,200.0f,     40.0f, 80.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3,0.5f, false);

        create_ramp(160.0f,0.0f, 30.0f,  20,  20.0f, 1.0f, 1.5f, 90.0f, 180.0f, 0.5f);
        create_cube(160.0f,40.0f,11.6f,       20.0f, 50.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3,0.5f, false);
        create_ramp(160.0f,60.0f,11.6f,  20,  20.0f, 1.6f, 1.5f, 90.0f, 180.0f, 0.5f, 90.0f);
        create_cube(160.0f,60.0f,100.0f,      20.0f, 40.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3,0.5f, false);

        create_ramp(175.0f,0.0f, 30.0f,  10,  10.0f, 1.0f, 1.5f, 90.0f, 180.0f, 0.5f);
        create_cube(175.0f,20.0f,21.2f,       10.0f, 25.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3,0.5f, false);
        create_ramp(175.0f,30.0f,21.2f,  10,  10.0f, 1.6f, 1.5f, 90.0f, 180.0f, 0.5f, 90.0f);
        create_cube(175.0f,30.0f,50.0f,       10.0f, 20.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3,0.5f, false);

        // the wall behind the huge slope
        create_cube(130,5.0f, 0.5f,  80.0f, 11.0f, 1.0f, 0.0f, 0.0f, 0.0f, 3, 0.5f, false);
        printf("collision boxes created: %d\n", collision_boxes_count);

        for (i=0;i<5;i++){
            add_retarder(75.0f, 0.0f, 220.0f+(i*10.0f), i*10.0f);
            add_stopsign(95.0f, 0.0f, 220.0f+(i*10.0f), i*10.0f);
        }
    }

    // for (int bullshit=0;bullshit<chaloupky.size();bullshit++){
    //     for (int shit=0;shit<20;shit++){
    //         for (int poo=0;poo<20;poo++){
    //             set_heightmap_texture(chaloupky[bullshit].y+shit, chaloupky[bullshit].x+poo, 2);
    //         }
    //     }
    // }
    j=randint(0, MAP_SIZE);
    k=randint(0, MAP_SIZE);
    chaloupky.push_back((Vec2){(float)j,(float)k});
    printf("udelal jsem chalouppky na pozici %d, %d", j,k);
    for (i=0;i<chaloupky.size();i++){
        j=chaloupky[i].y;
        k=chaloupky[i].x;
        float h=mapgen_get_heightmap_height((float)j,(float)k)+0.3f;

        chaloupka_x=(float)j;
        chaloupka_z=(float)k;
        chaloupka_y=h;
        add_object_to_world((float)j, h, (float)k, 1);
        collision_box box={};
        box.sx=(float)j-2.0f;
        box.sy=h-3.0f;
        box.sz=(float)k-1.6f;
        box.ex=(float)j+1.5f;
        box.ey=h+3.0f;
        box.ez=(float)k+1.6f;
        add_collision_box_to_world(box);
    }
    printf("udelano %d chaloupek\n", chaloupky.size());

    add_retarders_to_road(0.03f);

    return;
}
unsigned int rend_arena()
{
    unsigned int map_list = glGenLists(1);
    glNewList(map_list, GL_COMPILE);

	p1.x=0;
	p1.y=0;
	p1.z=-0.1;

	p2.x=0.1;
	p2.y=0;
	p2.z=-0.1;

	p3.x=0.1;
	p3.y=0.5;
	p3.z=-0.1;

	p4.x=0;
	p4.y=0.5;
	p4.z=-0.1;
    glNormal3f(1.0f,0.0f,0.0f);
	rend_face(8,p1,p2,p3,p4);

	for (j=0;j<500;j++){
		for (i=0;i<50;i++){
            glNormal3f(0.0f,1.0f,0.0f);

			p1.x=i;
			p1.y=0;
			p1.z=j;

			p2.x=i+1.0f;
			p2.y=0;
			p2.z=j;

			p3.x=i+1.0;
			p3.y=0;
			p3.z=j+1.0;

			p4.x=i;
			p4.y=0;
			p4.z=j+1.0;
			rend_face(8,p1,p2,p3,p4);
		}
	}
	p1.x=6;
	p1.y=0;
	p1.z=0;

	p2.x=12;
	p2.y=0;
	p2.z=0;

	p3.x=12;
	p3.y=1.5;
	p3.z=0;

	p4.x=6;
	p4.y=1.5;
	p4.z=0;
    glNormal3f(1.0f,0.0f,0.0f);

	rend_face(8,p1,p2,p3,p4);



    glEndList();
    
    return map_list;
}
void init_map_memory() {
    CHUNKS_SIZE = MAP_SIZE / CHUNK_SIZE;
    printf("allocating map memory... (%d x %d chunks, total %d, MAP_SIZE=%d, CHUNK_SIZE=%d)\n",
           CHUNKS_SIZE, CHUNKS_SIZE, CHUNKS_SIZE * CHUNKS_SIZE, MAP_SIZE, CHUNK_SIZE);

    chunks.reserve(CHUNKS_SIZE);
    for (int z = 0; z < CHUNKS_SIZE; z++) {
        chunks.emplace_back();
        chunks[z].reserve(CHUNKS_SIZE);
        for (int x = 0; x < CHUNKS_SIZE; x++) {
            chunks[z].push_back(new chunk());
        }
    }
}
void clear_chunk(int cz, int cx, bool permanent_ones = false) {
    constexpr int SUBS_PER_CHUNK = CHUNK_SIZE / OBB_SUBCHUNK_FRACTION;
    chunk* c = chunks[cz][cx];

    for (int sz = 0; sz < SUBS_PER_CHUNK; sz++) {
        for (int sx = 0; sx < SUBS_PER_CHUNK; sx++) {
            c->obb_subchunks[sz][sx].collision_boxes.clear();
        }
    }
    c->objects.clear();
    c->object_poses.clear();
    c->object_rots.clear();
    if (permanent_ones) {
        c->permanent = false;
    }
    c->tex_pres = -1;
}
void clear_chunk_heightmap(int cz, int cx){
    // chunks[cz][cx]->heightmap.clear();
    // chunks[cz][cx]->heightmap_tex.clear();
    chunks[cz][cx]->loaded=false;
    chunks[cz][cx]->generated=false;
}
void clear_chunks_heightmap(){
    printf("clearing chunks heightmap... \n");
    int step=CHUNKS_SIZE/20;
    int idx=0;
    for (int sixseven=0;sixseven<CHUNKS_SIZE;sixseven++){
        for (int sevensix=0;sevensix<CHUNKS_SIZE;sevensix++){
            if (!chunks[sixseven][sevensix]->permanent){
                clear_chunk_heightmap(sixseven,sevensix);
            }
        }
        idx++;
        if (idx>step){
            idx=0;
            progress_bar((float)sixseven/(float)CHUNKS_SIZE, "clearing map...");
        }
    }
    printf("clearing chunks heightmap done\n");
}
void clear_chunks(bool completely=true){
    printf("clearing chunks... \n");
    for (int i=0;i<CHUNKS_SIZE;i++){
        for (int j=0;j<CHUNKS_SIZE;j++){
            clear_chunk(i,j, completely);
        }   
    }
    chunks_with_static_buffers.clear();
    chaloupky.clear();
    chunks_loaded=0;
}
void unload_chunk(int cz,int cx){
    clear_chunk(cz,cx,false);
    clear_chunk_heightmap(cx,cz);
}
void lhh(std::string text){
    // text="[ic] "+text;
    // log(text);
}


// Pomocná funkce: Nejkratší vzdálenost mezi dvěma indexy na zacyklené mřížce
inline int get_wrapped_dist(int a, int b, int map_chunks_size) {
    int d = std::abs(a - b) % map_chunks_size;
    return (d > map_chunks_size / 2) ? (map_chunks_size - d) : d;
}
struct UnloadCandidate {
    int cz;
    int cx;
    int dist_player;
    bool near_car;
};

void auto_unload_chunks() {
    // 1. Ošetření marginu
    float margin = chunks_unload_margin;
    if (margin > 1.0f) margin /= 100.0f;

    int target_max_loaded = static_cast<int>(max_chunks_loaded * (1.0f - margin));
    if (target_max_loaded < 0) target_max_loaded = 0;

    // Pokud jsme pod limitem, nic nemazat
    if (chunks_loaded <= target_max_loaded) {
        return;
    }

    int needed_to_unload = chunks_loaded - target_max_loaded;

    // Souřadnice hráče v mřížce
    int player_cx = get_wrapped_chunk_idx(x_pos, CHUNK_SIZE, CHUNKS_SIZE);
    int player_cz = get_wrapped_chunk_idx(z_pos, CHUNK_SIZE, CHUNKS_SIZE);

    std::vector<UnloadCandidate> candidates;
    candidates.reserve(chunks_loaded); // Rezervace paměti pro rychlost

    // 2. POSBÍRÁME VŠECHNY NAČTENÉ A NE-PERMANENTNÍ CHUNKY
    for (int cz = 0; cz < CHUNKS_SIZE; ++cz) {
        for (int cx = 0; cx < CHUNKS_SIZE; ++cx) {
            
            if (!chunks[cz][cx]->loaded || chunks[cz][cx]->permanent) {
                continue;
            }

            // Vzdálenost od hráče (Čebyševova vzdálenost = čtverec kolem hráče)
            int dx = get_wrapped_dist(cx, player_cx, CHUNKS_SIZE);
            int dz = get_wrapped_dist(cz, player_cz, CHUNKS_SIZE);
            int dist_player = std::max(dx, dz);

            // Kontrola aut
            bool near_car = false;
            for (size_t i = 0; i < cars.size(); ++i) {
                int car_cx = get_wrapped_chunk_idx(cars[i].pos_x, CHUNK_SIZE, CHUNKS_SIZE);
                int car_cz = get_wrapped_chunk_idx(cars[i].pos_z, CHUNK_SIZE, CHUNKS_SIZE);

                if (get_wrapped_dist(cx, car_cx, CHUNKS_SIZE) <= 1 &&
                    get_wrapped_dist(cz, car_cz, CHUNKS_SIZE) <= 1) {
                    near_car = true;
                    break;
                }
            }

            candidates.push_back({cz, cx, dist_player, near_car});
        }
    }

    // Pokud fyzicky nemáme žádné chunky na smazání, končíme
    if (candidates.empty()) {
        printf("[UNLOAD WARNING] Zadne chunky k dispozici pro smazani!\n");
        return;
    }

    // 3. SEŘADÍME KANDIDÁTY OD NEJMÉNĚ DŮLEŽITÉHO (Ty půjdou na řadu první)
    std::sort(candidates.begin(), candidates.end(), [](const UnloadCandidate& a, const UnloadCandidate& b) {
        // Priorita 1: Chunky MIMO auta mají přednost ke smazání
        if (a.near_car != b.near_car) {
            return !a.near_car; // false (NENÍ u auta) jde dopředu
        }
        // Priorita 2: Větší vzdálenost od hráče má přednost ke smazání
        return a.dist_player > b.dist_player;
    });

    // 4. GARANTOVANÉ PROVEDENÍ MAZÁNÍ
    int unloaded_count = 0;
    for (const auto& cand : candidates) {
        if (unloaded_count >= needed_to_unload) {
            break;
        }

        unload_chunk(cand.cz, cand.cx);
        unloaded_count++;
    }
    chunks_loaded-=unloaded_count;
    printf("[UNLOAD SUCCESS] Potreba: %d | Nalezeno kandidatu: %zu | Skutecne smazano: %d\n", 
            needed_to_unload, candidates.size(), unloaded_count);
}
bool init_chunk(int cx, int cy, int pres=1){
    chunks[cx][cy]->pres=1;
    pres=CHUNK_SIZE/pres;
    log("init chunk at "+std::to_string(cx)+", "+std::to_string(cy));
    if (chunks[cx][cy]->loaded){
        log("this one is already loaded");
    }
    if (chunks_loaded==max_chunks_loaded){
        // auto_unload_chunks();
        return false;
    }

    lhh("i1");
    chunks[cx][cy]->heightmap.resize(pres);
    chunks[cx][cy]->heightmap_tex.resize(pres);
    lhh("i2");

    for (auto& a:chunks[cx][cy]->heightmap){
        a.resize(pres);
    }
    for (auto& a:chunks[cx][cy]->heightmap_tex){
        a.resize(pres);
    }
    lhh("i3");

    for (int x=0;x<pres;x++){
        for (int y=0;y<pres;y++){
            chunks[cx][cy]->heightmap[x][y]=0.0f;
        }
    }
    for (int x=0;x<pres;x++){
        for (int y=0;y<pres;y++){
            chunks[cx][cy]->heightmap_tex[x][y]=0;
        }
    }
    lhh("i4");

    chunks[cx][cy]->loaded=true;
    lhh("i5");
    chunks_loaded++;

    return true;
}
std::vector<Vec3> generate_reference_points(int count) {
    std::vector<Vec3> points;
    int failed_attempts = 0;

    while (points.size() < count && failed_attempts < 2000) {
        // 1. Náhodný bod na mapě
        float x = (float)randint(0, MAP_SIZE);
        float z = (float)randint(0, MAP_SIZE);
        float y = mapgen_get_heightmap_height(z, x);

        // 2. Kritérium: Nechceme body ve vodě (předpokládám y > 0)
        if (y < 2.0f) { failed_attempts++; continue; }

        // 3. Kritérium: Nechceme body moc blízko u sebe (aby silnice měly smysl)
        bool too_close = false;
        for (const auto& p : points) {
            float dx = p.x - x;
            float dz = p.z - z;
            if (sqrt(dx*dx + dz*dz) < 200.0f) { // Minimálně 400 jednotek od sebe
                too_close = true;
                break;
            }
        }

        if (!too_close) {
            points.push_back({x, y, z});
        } else {
            failed_attempts++;
        }
    }
    printf("generated %d base roadpoints\n", points.size());
    for (int bullshit=0;bullshit<points.size();bullshit++){
        chaloupky.push_back((Vec2){points[bullshit].x+10.0f, points[bullshit].z+10.0f});
    }
    return points;
}
void plan_road_network(int num_points, std::vector<Vec3>& starts, std::vector<Vec3>& ends) {
    std::vector<Vec3> points = generate_reference_points(num_points);
    if (points.size() < 2) return;

    // A. Propojení do řady (hlavní tah mapou)
    for (size_t i = 0; i < points.size() - 1; i++) {
        starts.push_back(points[i]);
        ends.push_back(points[i+1]);
    }

    // B. Propojení "každý s nejbližším", co ještě není v řadě (křižovatky)
    for (size_t i = 0; i < points.size(); i++) {
        float min_dist = 1000000.0f;
        int best_neighbor = -1;

        for (size_t j = 0; j < points.size(); j++) {
            if (i == j) continue;
            // Nechceme propojovat sousedy, co už jsou v řadě A
            if (abs((int)i - (int)j) <= 1) continue;

            float d = get_dist(points[i], points[j]);
            if (d < min_dist) {
                min_dist = d;
                best_neighbor = j;
            }
        }

        // Pokud najdeme rozumného souseda blízko (např. do 800m), propojíme to
        if (best_neighbor != -1 && min_dist < 800.0f) {
            // Přidáme jen pokud už takové spojení neexistuje (symetrie)
            starts.push_back(points[i]);
            ends.push_back(points[best_neighbor]);
        }
    }
}
#define ROAD_MAX_HEIGHT 600
void plan_road_network_2(float spacing, std::vector<Vec3>& starts, std::vector<Vec3>& ends) {
    float jitter = spacing * 0.35f;

    std::vector<Vec3> points;

    unsigned int seed = MAP_SEED;
    auto rnd = [&]() -> float {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return (float)(seed & 0xFFFF) / (float)0xFFFF;
    };

    for (float gx = spacing * 0.5f; gx < MAP_SIZE; gx += spacing) {
        for (float gz = spacing * 0.5f; gz < MAP_SIZE; gz += spacing) {
            float x = gx + (rnd() * 2.0f - 1.0f) * jitter;
            float z = gz + (rnd() * 2.0f - 1.0f) * jitter;

            x = clamp((int)x, 0, MAP_SIZE);
            z = clamp((int)z, 0, MAP_SIZE);

            float y = mapgen_get_heightmap_height(x, z);
            if (y <= ROAD_MAX_HEIGHT) {
                points.push_back({x, y, z});
            }
        }
    }

    if (points.size() < 2) return;

    int neighbors = 3;
    for (int i = 0; i < (int)points.size(); i++) {
        std::vector<std::pair<float, int>> dists;
        for (int j = 0; j < (int)points.size(); j++) {
            if (i == j) continue;
            float dx = points[i].x - points[j].x;
            float dz = points[i].z - points[j].z;
            dists.push_back({ dx*dx + dz*dz, j });
        }
        std::sort(dists.begin(), dists.end());

        for (int k = 0; k < std::min(neighbors, (int)dists.size()); k++) {
            starts.push_back(points[i]);
            ends.push_back(points[dists[k].second]);
        }
    }
}
// void make_village(float x, float y, int houses){
//     chaloupky.push_back({y, x});
//     printf("added village at %f, %f\n", y, x);
//     // for (int i = -3; i < 3; i++) {
//     //     for (int j = -3; j < 3; j++) {
//     //         add_tree((int)(y + i*4), (int)(x + j*4));
//     //     }
//     // }
// }

// Pomocná funkce pro výpočet vzdálenosti (pokud ji už nemáš jinde)
float get_distance(float x1, float y1, float x2, float y2) {
    return std::sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));
}

void make_village(float center_x, float center_y, int num_houses) {
    // 1. GENEROVÁNÍ CHALOUPCH (Organické rozmístění kolem centra)
    printf("--- Generating Village at %f, %f ---\n", center_x, center_y);
    
    for (int i = 0; i < num_houses; i++) {
        // Rozmístíme chaloupky náhodně v určitém radiusu od centra vesnice
        // Použijeme goniometrické funkce pro kruhové rozptýlení
        float angle = (float)rand() / RAND_MAX * 2.0f * M_PI;
        // Chaloupky budou v okruhu 5 až 25 metrů/pixelů od středu
        float radius = 5.0f + ((float)rand() / RAND_MAX * 20.0f); 
        
        float h_x = center_x + std::cos(angle) * radius;
        float h_y = center_y + std::sin(angle) * radius;
        
        // Pozor: v původním kódu jsi měl push_back({y, x}), 
        // tak to držím stejně, pokud má tvoje struktura pořadí {y, x}
        chaloupky.push_back({h_y, h_x});
        printf("  Added house #%d at Y: %f, X: %f\n", i + 1, h_y, h_x);
    }

    // 2. INTELIGENTNÍ STROMY (Přírodní prstenec okolo)
    // Vygenerujeme les kolem vesnice, ale stromy nesmí spawnovat přímo na domech
    int total_trees_to_try = num_houses * 8; // Množství stromů škálujeme podle velikosti vesnice
    float village_radius = 40.0f;           // Hranice, kam až vesnice sahá

    for (int i = 0; i < total_trees_to_try; i++) {
        // Vygenerujeme náhodný bod v širším okolí vesnice
        float angle = (float)rand() / RAND_MAX * 2.0f * M_PI;
        // Stromy rostou od vnitřku vesnice až kousek za ni (radius 15 až 60)
        float radius = 15.0f + ((float)rand() / RAND_MAX * 45.0f);
        
        int tree_x = (int)(center_x + std::cos(angle) * radius);
        int tree_y = (int)(center_y + std::sin(angle) * radius);

        // Inteligentní kontrola: Je strom příliš blízko nějaké chaloupky?
        bool too_close_to_house = false;
        
        // Projdeme nově vygenerované chaloupky pro tuto vesnici
        // (Pokud jsou v globálním vektoru, bereme poslední 'num_houses' prvků)
        int start_idx = chaloupky.size() - num_houses;
        for (int j = start_idx; j < chaloupky.size(); j++) {
            // bacha na tvoje prohozené {y, x} v struktuře
            float house_y = chaloupky[j].y; 
            float house_x = chaloupky[j].x; 

            if (get_distance((float)tree_x, (float)tree_y, house_x, house_y) < 8.0f) {
                too_close_to_house = true; // Strom je nalepený na domě, nechceme
                break;
            }
        }

        // Pokud je místo bezpečné, zasadíme strom
        if (!too_close_to_house) {
            add_tree(tree_y, tree_x);
        }
    }
}

struct LocationScore {
    int x, y;
    float flatness; // Čím nižší hodnota, tím rovnější terén
};
#include <vector>
#include <algorithm>
#include <cmath>

struct DSU {
    std::vector<int> parent;
    DSU(int n) {
        parent.resize(n);
        for (int i = 0; i < n; i++) parent[i] = i;
    }
    int find(int i) {
        if (parent[i] == i) return i;
        return parent[i] = find(parent[i]);
    }
    bool unite(int i, int j) {
        int root_i = find(i);
        int root_j = find(j);
        if (root_i != root_j) {
            parent[root_i] = root_j;
            return true;
        }
        return false;
    }
};

struct RoadEdge {
    int u, v;
    float dist;
};

void gen_roads() {
    printf("[ROADS] Generuji chytrou síť se zkratkami...\n");

    roadpoints_len = 0;
    roadparts_len = 0;
    roadpoints.clear();
    roadparts.clear();

    std::vector<Vec3> nodes;
    std::vector<RoadEdge> final_network;

    // Calls gen_road and rolls back anything it may have left behind on failure
    auto try_road = [&](const Vec3& a, const Vec3& b) -> bool {
        size_t pts_before   = roadpoints.size();
        size_t parts_before = roadparts.size();
        int    len_pts      = roadpoints_len;
        int    len_parts    = roadparts_len;

        bool ok = gen_road(a, b, 8.0f, false,100.0f);

        if (!ok) {
            roadpoints.erase(roadpoints.begin() + pts_before, roadpoints.end());
            roadparts.erase(roadparts.begin() + parts_before, roadparts.end());
            roadpoints_len = len_pts;
            roadparts_len  = len_parts;
        }
        return ok;
    };

    auto dist_between = [](const Vec3& a, const Vec3& b) {
        float dx = a.x - b.x;
        float dz = a.z - b.z;
        return sqrtf(dx * dx + dz * dz);
    };

    // --- 1. FIXED MAIN POINTS + COMPULSORY ROAD ---
    Vec3 p1 = {3000.0f, 0.0f, 3000.0f};
    Vec3 p2 = {7000.0f, 0.0f, 7000.0f};
    p1.y = mapgen_get_heightmap_height(p1.z, p1.x);
    p2.y = mapgen_get_heightmap_height(p2.z, p2.x);

    nodes.push_back(p1); // Index 0
    nodes.push_back(p2); // Index 1

    if (try_road(p1, p2)) {
        final_network.push_back({0, 1, dist_between(p1, p2)});
    } else {
        printf("[ROADS] WARNING: compulsory road p1 -> p2 failed!\n");
    }

    // --- 2. PLACE VILLAGES ONLY WHERE A ROAD CAN REACH THEM ---
    const int   target_villages = 10;
    const float min_dist        = 2000.0f;
    const int   max_attempts    = 4;   // how many nearest existing nodes we try to connect to

    int villages_built = 0;
    int rejected       = 0;

    for (const auto& cand : flattest_places) {
        if (villages_built >= target_villages){break;}
        if (rejected>target_villages*10){break;}

        Vec3 pos = {(float)cand.y, cand.height, (float)cand.x};

        // Too close to an existing node?
        bool too_close = false;
        for (const auto& node : nodes) {
            if (dist_between(pos, node) < min_dist) { too_close = true; break; }
                    // Too close to the map border?
            const float border_margin = min_dist/2.0f;   // keep villages (and their roads) away from the edge
            if (pos.x < border_margin || pos.x > MAP_SIZE - border_margin ||
                pos.z < border_margin || pos.z > MAP_SIZE - border_margin) {
                too_close = true;
            }
        }
        if (too_close) continue;

        // Existing nodes sorted by distance from the candidate
        std::vector<std::pair<float, int>> order;
        for (int i = 0; i < (int)nodes.size(); i++) {
            order.push_back({dist_between(pos, nodes[i]), i});
        }
        std::sort(order.begin(), order.end());

        // Try the nearest few nodes; the first successful road wins
        int connected_to = -1;
        float road_len = 0.0f;
        for (int k = 0; k < (int)order.size() && k < max_attempts; k++) {
            int target = order[k].second;
            if (try_road(nodes[target], pos)) {
                connected_to = target;
                road_len = order[k].first;
                break;
            }
        }

        if (connected_to < 0) {
            // No road could reach this place -> no village here, try the next candidate
            rejected++;
            continue;
        }

        // Road exists, now it's safe to build the village
        make_village(cand.x, cand.y, 10);
        int new_index = (int)nodes.size();
        nodes.push_back(pos);
        final_network.push_back({new_index, connected_to, road_len});
        villages_built++;

        progress_bar((float)villages_built / (float)target_villages, "Generating villages and roads...");
    }

    if (villages_built < target_villages) {
        printf("[ROADS] WARNING: built only %d/%d villages (%d candidates rejected, no road possible).\n",
               villages_built, target_villages, rejected);
    }

    int N = (int)nodes.size();
    if (N < 2) return;

    // --- 3. SHORTCUTS (DETOUR FACTOR) ---
    std::vector<RoadEdge> edges;
    for (int i = 0; i < N; i++) {
        for (int j = i + 1; j < N; j++) {
            edges.push_back({i, j, dist_between(nodes[i], nodes[j])});
        }
    }
    std::sort(edges.begin(), edges.end(), [](const RoadEdge& a, const RoadEdge& b) {
        return a.dist < b.dist;
    });

    std::vector<std::vector<float>> graph_dist(N, std::vector<float>(N, 1e9f));
    for (int i = 0; i < N; i++) graph_dist[i][i] = 0.0f;
    for (const auto& e : final_network) {
        graph_dist[e.u][e.v] = e.dist;
        graph_dist[e.v][e.u] = e.dist;
    }

    auto update_shortest_paths = [&]() {
        for (int k = 0; k < N; k++)
            for (int i = 0; i < N; i++)
                for (int j = 0; j < N; j++)
                    if (graph_dist[i][k] + graph_dist[k][j] < graph_dist[i][j])
                        graph_dist[i][j] = graph_dist[i][k] + graph_dist[k][j];
    };
    update_shortest_paths();

    for (const auto& edge : edges) {
        if (edge.dist > 2500.0f) continue;

        if (graph_dist[edge.u][edge.v] > edge.dist * 1.8f) {
            // Shortcuts are optional, so if the road fails we just skip it
            if (!try_road(nodes[edge.u], nodes[edge.v])) continue;

            final_network.push_back(edge);
            graph_dist[edge.u][edge.v] = edge.dist;
            graph_dist[edge.v][edge.u] = edge.dist;
            update_shortest_paths();
        }
    }

    printf("[ROADS] Hotovo. %d vesnic, %zu úseků, vygenerováno %d bodů a %d úseků.\n",
           villages_built, final_network.size(), roadpoints_len, roadparts_len);
}
void gen_chunk(int cz, int cx){
    gen_chunk_heightmap(cz,cx);
    // chunk* c = chunks[cz][cx];
}
void find_closest_roadpoint() {
    if (debug.mode == 0) {
        closest_roadpoint_dist = -1.0f;
        closest_roadpoint = -1;
        return;
    }
    
    closest_roadpoint_dist = 100000000.0f;
    closest_roadpoint = -1; // Dobré pro případ, že je seznam prázdný
    
    for (int ind = 0; ind < roadpoints.size(); ind++) {
        float dx = roadpoints[ind].x - z_pos; // Opraveno k -> ind
        float dz = roadpoints[ind].y - x_pos; // Opraveno k -> ind
        
        float dist_sq = (dx * dx) + (dz * dz); // Čtverec vzdálenosti (rychlejší bez sqrt)
        
        if (dist_sq < closest_roadpoint_dist) {
            closest_roadpoint_dist = dist_sq;
            closest_roadpoint = ind;
        }
        // printf("ind:%d %d, dist_sq: %f, closest: %f, dx: %f, dy: %f, roadpoint x,y: %d, %d, pos: %f, %f\n", ind, closest_roadpoint, dist_sq,closest_roadpoint_dist, dx, dz, roadpoints[ind].x, roadpoints[ind].y, x_pos, z_pos);
    }
    
    // Jelikož jsme ukládali čtverec vzdálenosti, 
    // musíme na konci spočítat reálnou odmocninu (pokud ji potřebuješ v reálných metrech/jednotkách):
    if (closest_roadpoint != -1) {
        closest_roadpoint_dist = sqrtf(closest_roadpoint_dist);
    }
}