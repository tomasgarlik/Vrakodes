#pragma once
#include <string>
#include <vector>
#include <SDL.h>
#include <SDL_opengl.h>
#include "constants.h"   // pokud na něm závisí types.hpp
#include "types.hpp"
void change_driving_car_vars();
void quit(int code);
int handle_key(SDL_Keysym keysym, SDL_Window* screen);
int process_events(SDL_Window* screen, bool enable_pause=true);
void audio_update();
void render();
bool render_hud();
void step_simulation();
void gen_heightmap();
void gen_map_other();
void load_textures();
void init_collision_boxes();
void update_car_mesh();
void calculate_car_deformation(cardata& car);
void recalculate_normals();
void load_car(cardata& car);
void load_car_mesh(cardata& car);
void create_car_buffers();
void reset_vehicle(cardata& car);
void display_fps();
bool display_car_choose_menu();
bool display_map_choose_menu();
bool display_intro_screen();
void render_progress_bar(float progress, const std::string& text);
inline void putPixel(SDL_Surface* surf, int x, int y, Uint32 color);
bool audio_load_sound1();
bool audio_load_sound2();
void audio_start_loop();
void audio_switch_to_sound1();
void audio_switch_to_sound2();
void setup_renderer(int width, int height);
bool init_chunk(int,int,int);
void gen_chunk(int,int);
void log(std::string);
void gen_chunk_heightmap(int cx, int cy);
float gen_mountains_pixel(int,int,bool);
void add_stopsign(float x, float y, float z, float roty);
void find_closest_roadpoint();
inline OBBHit query_OBB_collision(float px, float py, float pz, float x_shift, float z_shift);
void simulate_wheels(cardata& car, float dt);
inline int get_wrapped_chunk_idx(float pos, float chunk_size, int map_chunks_size);
inline void setPause(bool pause);

// LOADING.cpp
void load_car(cardata& car);
void load_car_mesh(cardata& car);
void discoverVehicles();
int load_texture(const char *filename);
GLuint load_texture_PNG(const char *filename);
void loadVehicleIcons();
void load_icons();
void load_map_icons();
mesh load_obj(const char* obj_path,const char* texture_path, bool lod_hide=false);
bool load_map(const std::string& json_path);
void apply_map_from_editor();
bool save_map(const std::string& json_path);

//car.hpp
void group_icj_joints(cardata& c);
void init_wheels(cardata& car);
void init_car_volant(cardata& car);
//map.hpp
bool init_chunk(int cx, int cy, int pres);
void init_map_memory();
unsigned int rend_white();
void auto_unload_chunks();
void clear_chunks(bool completely);
void gen_roads();
void clear_chunks_heightmap();
void check_for_chunks_visible(const float proj[16], const float view[16]);
void create_cube(float x, float y, float z, float scx, float scy, float scz, float rx, float ry, float rz, int tex_id, bool castShadow);
void create_cube(float x, float y, float z, float scx, float scy, float scz, float rx, float ry, float rz, int tex_id, float friction, bool castShadow);
void load_objects();
void progress_bar(float progress, const std::string& text);
bool check_static_objects_update(StaticObjectsPlan& plan);
int apply_static_objects_update(StaticObjectsPlan& plan, int max_chunks_per_frame);
void add_tree(int x, int y);
void place_trees();
void add_object_to_world(float x, float y, float z, int object_id, Vec3 rot={0.0f,0.0f,0.0f});
void add_bush(int x, int y);
void add_klady(int x, int y);
void add_retarder(float x, float y, float z, float roty);
void create_ramp(float x, float y, float z, int steps, float width, float thickness, float length, float angle, float Yrot, float friction, float startangle);
void create_loop(float x, float y, float z, int steps, float width, float thickness, float length, float friction);
void add_collision_box_to_world(collision_box box);

//road.hpp
bool gen_road(Vec3 road_start, Vec3 road_end, float width, bool force_generate, float roadpart_size);
// V souboru .h (tady jsou výchozí hodnoty)
void gen_road_2(Vec3 start, Vec3 end, float width, float roadpart_size,
                int samples = 15, float max_offset_ratio = 0.35f,
                float height_weight = 2.0f, float dist_weight = 0.5f);

//vkdr2
void VKDR2_setup(int width,int height);
void VKDR2_render();
void VKDR2_get_gl_info();
void VKDR2_MakeStaticBuffers(chunk* c, const std::vector<mesh>& objects);
void VKDR2_CreateCarBuffers();

void bake_minimap();

//fysics
void calculate_dt_over_mass();