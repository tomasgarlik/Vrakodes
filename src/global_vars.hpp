#pragma once

#include <atomic>
#include <thread>
#include <memory>
#include <chrono>
#include <future>
inline int covered[COVERED_SIZE];
inline int i;
inline int j;
inline int k;
inline int l;
inline unsigned int textures[20];

struct PhysicsWorkerState {
    std::atomic<int> begin{0};
    std::atomic<int> end{0};
    std::atomic<bool> ready{false};
    std::atomic<bool> finished{true};
    std::atomic<bool> stop{false};
};

inline std::vector<std::unique_ptr<PhysicsWorkerState>> physics_workers;
inline std::vector<std::thread> physics_thread_pool;
inline int max_simulation_threads = 4;

inline std::vector<cardata> cars;
inline point p1;
inline point p2;
inline point p3;
inline point p4;

// float heightmap[MAP_SIZE][MAP_SIZE];
inline int mountain_texture=9;
inline float last_ch;
inline float volant_pos;
inline SDL_Window * screen;
inline SDL_Window * screenm;
inline SDL_Event event;
inline TTF_Font * font;
inline TTF_Font * font1;
inline int load_num_textures=1;
inline int display_text=0;
inline int ret=0;
inline float fps_time;
inline float y_rot=0.0f;
inline float x_rot=0.0f;
inline float z_rot=0.0f;
inline float x_pos;
inline float y_pos=5;
inline float z_pos;
inline float speed=0;
inline float last_time=0;
inline float now_time;
inline float this_y;
inline float ifl;
inline float jfl;
inline float kfl;
inline float lfl;
inline float shi;
inline int crashed;
inline int rubish;
inline int frame;
inline int prk=0;
inline int x_mouse;
inline int y_mouse;
inline int shift=0;
inline int num_textures[20];
inline int in_car_mode=0;
inline int bin1;
inline int bin2;
inline int bin3;
inline int bin4;
inline int bin5;
inline int bin6;
inline int bin7;
inline int bin8;
inline int bin9;
inline int bin69;
inline int result;
inline uint32_t timestart;
inline int framelenght;
inline float height0;
inline float height1;
inline float height2;
inline float height3;
inline int mouseX;
inline int mouseY;
inline int lastMouseX;
inline int lastMouseY;
inline int deltaX;
inline int deltaY;
inline Uint32 fps_last_time = 0;
inline int fps_frames = 0;
inline float fps = 0.0f;
inline float engine_force=0;
inline bool gas_down;
inline bool steering;
inline int generated;
// float h_heightmap[MAX_MAP_SIZE][MAX_MAP_SIZE];
inline float smooth_x_rot=0.0f;
inline float smooth_y_rot=0.0f;
inline float smooth_z_rot=0.0f;
inline Vec3 smooth_up  = { 0.0f, 1.0f, 0.0f };
inline Vec3 smooth_fwd = { 0.0f, 0.0f, 1.0f };
inline collision_box collision_boxes[MAX_COLLISION_BOXES];
inline int collision_boxes_len=0;
inline bool paused=false;
inline bool nextframe=false;
inline int menu_type=1;
inline SDL_Surface* vehicle_icons[MAX_VEHICLES];
inline SDL_Surface* icons[MAX_ICONS];
inline SDL_Surface* map_icons[MAX_MAPS];
inline SDL_Surface* hud_surf;
inline std::vector<std::string> car_names={};
inline int number_of_vehicles;
inline int selected_car=0;
inline int selected_skin_variant=1;
inline int selected_map=0;
inline int moving_menu=0;
inline int menu_delta=0;
inline SDL_Rect dest;
inline int running;
inline SDL_Window *window;
inline SDL_Point mousepoint;
inline bool downed=false;
inline SDL_Surface * textSurface;
inline GLuint texture;
inline bool clic;
inline float blur_time=0.0f;
inline bool title=true;
inline GLfloat metal_specular[] = { 0.3f, 0.3f, 0.3f, 1.0f };
inline GLfloat other_specular[] = { 0.05f, 0.05f, 0.05f, 1.0f };
inline float w1;
inline float w2;
inline float w3;
inline float w4;
inline float tree_h;
inline float game_time=0.0f;
inline float game_start;
inline float last_x_pos;
inline float last_z_pos;
inline int last_fps_check_time=0.0f;;
inline float min_render_distance=50.0f;
inline int a;
inline int b;
inline int c;
inline int d;
inline int r;
inline int g;
inline int x_mousse;
inline int y_mousse;
inline float fi;
inline std::vector<roadpoint> roadpoints;
inline int roadpoints_len=0;
inline std::vector<roadpart> roadparts;
inline int roadparts_len=0;
inline char info_vendor[256]="meh";
inline char info_renderer[256]="some kind of GPU";
inline char info_vkdr[256]="IDK";
inline char info_glversion[256]="more than 1.0";
inline char warning_text[512]=" ";
inline std::vector<mesh> objects;
inline std::vector<mesh> lqobjects;
inline uint64_t process_checkpoints[50];
inline uint64_t process_times[50];
inline char process_names[][256]={
    "process_events",
    "car_mesh_deformation",
    "render",
    "some_stuff",
    "audio_update",
    "simulation",
    "bits_and_bobs"
};
inline uint64_t render_process_times[50];
inline uint64_t temp_render_process_times[50];
inline char render_process_names[][256]={
    "lighting_setup",
    "other_objects",
    "shadows",
    "car",
    "debug",
    "HUD",
    "waiting_for_GPU"
};
inline int checked_collision_boxes;
inline int collision_boxes_count;
inline bool generate_map;
inline bool map_to_be_generated;
inline int obj_textures[1000]={};
inline int obj_textures_count=0;
inline int hud_stuff_render_mode=1;
inline int last_hud_render_time=0;
inline int hud_render_interval=10;
inline bool force_hud_render=false;
inline float chaloupka_x=0.0f;
inline float chaloupka_z=0.0f;
inline float chaloupka_y=0.0f;
inline float rerender_interval=0.03;
inline float last_fps=50.0f;
inline std::vector<Vec2> chaloupky;
inline bool slomo=false;
inline int simulation_steps=100;
inline int driving_car=0;
inline bool last_time_gas=false;
inline float engine_power=200.0f;
inline int steering_type=0;
inline float max_steer=0.2f;
inline float steer_speed=1.0f;
inline std::string car_name="";
inline float niceni=0.0;
inline bool start_lock=false;
inline bool permission_to_add_car=false;
inline bool voxel_debug=true;
inline GLuint voxel_list;
inline float voxel_size=0.3f;
inline std::vector<Vec3> voxels;
inline char hud_text[1024];
inline GLuint white_list;
inline std::vector<MeshBuffer> staticObjectBuffers;
inline GLuint normal_fallback;
inline bool shadowmap_debug=false;
inline GLuint generic_texture;
inline float NEAR=0.5f;
inline std::vector<std::vector<int>> cars_collided_faces;
inline float step_dt=1.0f;
inline bool auto_exposure=false;
inline float FOV=80.0f;
inline float default_fov=90.0f;
inline bool shall_calculate_collisions=true;
inline int collision_skip_rate=4;
inline int col_skip_frame=0;
inline bool post_process=true;
inline bool startpause=false;
inline bool pause_zaloha=false;
inline std::vector<debug_obj> debug_data;
inline std::vector<RoadDebugTriangle> road_debug_triangles;
inline std::vector<RoadDebugSegment> road_debug_segments;
inline debuginfostruct debug;
inline bool escape=false;
inline int last_menu_type=MENU_TYPE_INTRO;
inline float lod_factor=2.0f;
inline int map_lod_level_size=300;
inline int other_lod_level_size=100;
inline int chunks_loaded=0;
inline int max_chunks_loaded=10000;
inline int default_max_chunks_loaded=1000000000;
inline int unload_bulk=100;
inline int chunks_unload_margin=0.4f;
inline bool mapgen=true; //true when the map is generating, affects the heightmap
inline int mapgen_spacing=50;
inline uint64_t cam_change_time=0;
inline std::vector<FlatCandidate> flattest_places={};
inline bool shall_load_car=false;

inline std::vector<MenuNode> menu_items;
inline std::vector<int> current_root_items; // Indexy položek pro aktuální zobrazení

inline int current_category_index = -1;
inline int MAP_SEED=1337;
inline intVec2 spawnpoint={3000,3000}; //x,z, not z,x


// settings
inline bool vsync=true;
inline bool shadows=true;
inline bool antiastropic_filtering=true;
inline bool fullscreen=false;
inline bool highdpi=false;
inline int shader_level=1;
inline int renderer=1;
inline int default_hud_render_interval=200;
inline int tex_pres=5;
inline int STARTPAUSELENGTH=1;
inline int TREE_QUALITY_DISTANCE=20;
inline int DEFAULT_MAP_SIZE=19968;
inline int MAP_SIZE=DEFAULT_MAP_SIZE;
inline int HUD_WIDTH=800;
inline int HUD_HEIGHT=600;
inline int WIDTH=1280;
inline int HEIGHT=720;
inline int HD2=HEIGHT / 2;
inline int WD2=WIDTH / 2;
inline int SHADOW_RESOLUTION=2048;
inline float RAD_DEG=57.2957795131;
inline float PI=3.14159265358979323846264338327950288;
inline float SIMULATION_FREQ=2400.0f;
inline float shift_interval=500.0f;
inline float retina_scale=2.0f;
inline float min_fps=30.0f;
inline float render_distance=5000.0f;
inline float slomo_slowness=10.0f;
inline float light_ambient=0.3f;
inline float zoom_fov=25.0f;
inline float shadow_range=100.0f;
inline float shadow_jump=20.0f;
inline float exposure_multiplyer=1.5;
inline bool technical_render=false;
inline int closest_roadpoint=-1;
inline float closest_roadpoint_dist=-1.0f;
inline bool show_more_menu=false;
inline float slider_val = 1.0f;


inline bool t_vsync = vsync, t_shadows = shadows, t_antiastropic_filtering = antiastropic_filtering, t_fullscreen = fullscreen, t_highdpi = highdpi;
inline int t_shader_level = shader_level, t_renderer = renderer, t_tex_pres = tex_pres, t_hud_render_interval = hud_render_interval, t_STARTPAUSELENGTH = STARTPAUSELENGTH, t_TREE_QUALITY_DISTANCE = TREE_QUALITY_DISTANCE, t_WIDTH = WIDTH, t_HEIGHT = HEIGHT, t_MAP_SIZE = MAP_SIZE, t_HUD_WIDTH = HUD_WIDTH, t_HUD_HEIGHT = HUD_HEIGHT, t_collision_skip_rate = collision_skip_rate, t_SHADOW_RESOLUTION = SHADOW_RESOLUTION;
inline float t_RAD_DEG = RAD_DEG, t_PI = PI, t_SIMULATION_FREQ = SIMULATION_FREQ, t_shift_interval = shift_interval, t_retina_scale = retina_scale, t_min_fps = min_fps, t_render_distance = render_distance, t_slomo_slowness = slomo_slowness, t_light_ambient = light_ambient, t_zoom_fov = zoom_fov, t_shadow_range = shadow_range, t_shadow_jump = shadow_jump, t_exposure_multiplyer = exposure_multiplyer;

inline int CHUNKS_SIZE=(MAP_SIZE/CHUNK_SIZE);
inline std::vector<std::vector<chunk*>> chunks;
inline std::vector<Vec2> major_road_points={};
inline SDL_Surface* minimap_surf;
inline bool show_minimap=false;
inline std::vector<std::pair<int,std::pair<Vec2, Vec2>>> major_road_segments;
inline std::vector<std::pair<int,int>> chunks_with_static_buffers={};
inline StaticObjectsPlan static_plan;
inline int max_chunks_to_apply=1; //how many chunks per frame to apply static buffer changes
inline int total_chunks_applyed=0; //how many chunks per frame to apply static buffer changes
inline int frames_used=0;
inline int frames_lost=0;
inline std::future<StaticObjectsPlan> check_future;
inline bool check_in_progress = false;
inline std::vector<Vec2> tree_pos_cache={};
inline std::vector<Vec2> bush_pos_cache={};
inline float minimap_heightmap[MINIMAP_SIZE][MINIMAP_SIZE];
inline float minimap_min=10000000.0f;
inline float minimap_max=0.0f;
inline PostProcessEffects post_process_fx={};
inline bool editor_mode=false;
inline std::vector<editorObject> editorObjects={};
inline bool editor_tree_dirty = true;
inline bool editor_obj_tree_dirty = true;
inline std::string map_name="";