#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <vector>
#include <cstdio>
#include <cstring>
#include <time.h>
#include <math.h>
#include <dirent.h>
#include <map>
#include <thread>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <functional>
#include <chrono>
#include <future>
#include "sdl_includes.h"
#include "opengl_include.h"
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_sdl2.h"
#include "imgui/backends/imgui_impl_opengl3.h"
#include <algorithm>
#include "../libs/fastnoiselite.h"
#include "constants.h"
#include "types.hpp"
#include "global_vars.hpp"
#define INCLUDES
#include "function_definitions.h"
#include "debug.hpp"
#include "general_functions.hpp"
#include "chunk.hpp"
#include "events.hpp"
#include "minimap.hpp"
#include "gui.hpp"
#include "renderer.hpp"
#include "road.hpp"
#include "heightmap.hpp"
#include "road_mesh.hpp"
#include "heightmap_roads.hpp"
#include "car.hpp"
#include "softsoft.hpp"
#include "fysics.hpp"
#include "sound.hpp"
float bin;
void fps_update(void)
{
    Uint32 now = SDL_GetTicks();
    fps_frames++;

    if (now - fps_last_time >= 200) { // update 2× za sekundu
        fps = fps_frames * 1000.0f / (now - fps_last_time);
        fps_frames = 0;
        fps_last_time = now;
    }
}
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
void disable_console_quick_edit() {
    HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
    DWORD prev_mode;
    if (GetConsoleMode(hInput, &prev_mode)) {
        SetConsoleMode(hInput, (prev_mode & ~ENABLE_QUICK_EDIT_MODE) | ENABLE_EXTENDED_FLAGS);
    }
}
#endif
#include <random>
#include <chrono>
#include <cstdint>

uint32_t generate_unique_seed()
{
    std::random_device rd;
    uint32_t hw_seed = rd();
    uint32_t time_seed = static_cast<uint32_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()
    );

    // Zkombinování obou zdrojů přes XOR a bitový posun
    return hw_seed ^ (time_seed + 0x9e3779b9 + (hw_seed << 6) + (hw_seed >> 2));
}
int main(int argc, char *argv[]) {
	#ifdef _WIN32
	disable_console_quick_edit();
	#endif
	load_settings();
	printf("sdl init...\n");
    // Inicializace SDL2
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL_Init error: %s\n", SDL_GetError());
        return 1;
    }
	MAP_SEED=generate_unique_seed();


printf("splashscreen\n");
SDL_Window* splashscreen = SDL_CreateWindow("Splash Screen",
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    600, 398, SDL_WINDOW_SHOWN | SDL_WINDOW_BORDERLESS | SDL_WINDOW_ALLOW_HIGHDPI);
if (!splashscreen) {
    SDL_Log("Window creation failed: %s", SDL_GetError());
    return 1;
}
SDL_Renderer* rendere = SDL_CreateRenderer(splashscreen, -1, SDL_RENDERER_ACCELERATED);
if (!rendere) {
    SDL_Log("Renderer creation failed: %s", SDL_GetError());
    SDL_DestroyWindow(splashscreen);
    return 1;
}
SDL_Texture* texture = loadTexture("assets/splashscreen.png", rendere);
if (!texture){
	printf("Error loading splash screen\n");
}
SDL_RenderClear(rendere);
SDL_RenderCopy(rendere, texture, NULL, NULL);
SDL_RenderPresent(rendere);
printf("processing events for splashscreen\n");
SDL_PollEvent(&event);





	if (renderer==0){
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
	} else {
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	}
    // Vytvoření okna
	printf("ttf init...\n");

	TTF_Init();

	font = TTF_OpenFont("fonts/font.ttf", 50);
	font1 = TTF_OpenFont("fonts/font.ttf", 10);

	if (!font) {
        printf("TTF error: %s\n", TTF_GetError());
    } else {
		printf("TTF font loaded succesfully.\n");
	}
	printf("window init...\n");
	Uint32 flags = SDL_WINDOW_SHOWN | 
				SDL_WINDOW_OPENGL | 
				SDL_WINDOW_MAXIMIZED;
	if (fullscreen) {
		flags=flags | SDL_WINDOW_FULLSCREEN;
	}
	if (highdpi){
		flags=flags | SDL_WINDOW_ALLOW_HIGHDPI;
	}
    window = SDL_CreateWindow("Vrakodes", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, flags);
    if (!window) {
        printf("SDL_CreateWindow error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
	SDL_RaiseWindow(splashscreen);
SDL_PollEvent(&event);

	printf("glcontex init...\n");
    // Vytvoření OpenGL kontextu
    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context) {
        printf("SDL_GL_CreateContext error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

printf("initing imgui...\n");
IMGUI_CHECKVERSION();
ImGui::CreateContext();
ImGuiIO& io = ImGui::GetIO();

ImGui_ImplSDL2_InitForOpenGL(window, context);
ImGui_ImplOpenGL3_Init("#version 330"); // nebo "#version 410 core" podle toho, co používáš na Macu






ImFontGlyphRangesBuilder builder;
builder.AddRanges(io.Fonts->GetGlyphRangesDefault());
builder.AddText("ěščřžýáíéúůďťňóĚŠČŘŽÝÁÍÉÚŮĎŤŇÓ\xE2\x80\xB0"); // čeština + znak ‰

ImVector<ImWchar> ranges;
builder.BuildRanges(&ranges);

ImFontConfig config;
config.OversampleH = 1;
config.OversampleV = 1;
config.PixelSnapH = true;
// Na Windows např. Segoe UI nebo Arial, na Linuxu např. /usr/share/fonts/TTF/DejaVuSans.ttf
io.Fonts->AddFontFromFileTTF("fonts/font.ttf", 20.0f, &config, ranges.Data);






	#ifndef __APPLE__
		printf("initing glew (windows)...\n");
		glewExperimental = GL_TRUE; // Nutné pro moderní ovladače
		GLenum err = glewInit();
		if (err != GLEW_OK) {
			printf("Chyba: GLEW se nepovedlo nastartovat: %s\n", glewGetErrorString(err));
			return 1;
		}
	#endif


	if (vsync){
		SDL_GL_SetSwapInterval(1);
	}
	printf("audio init\n");
    SDL_Init(SDL_INIT_AUDIO);
	audio_init();
	Mix_Chunk* test = Mix_LoadWAV("assets/cars/traktor/engine1.wav");
	if (!test) {
		printf("Load failed: %s\n", Mix_GetError());
	} else {
		printf("Loaded successfully\n");
		int ch = Mix_PlayChannel(-1, test, 0); // Play once, not looping
		printf("Playing on channel: %d\n", ch);
		// SDL_Delay(3000); // Wait 3 seconds to hear it
	}
	glClearColor(col(10),col(10),col(190),1.0);
	setup_renderer(WIDTH, HEIGHT);
	init_map_memory();
	load_textures();
	// gen_heightmap();
	GLuint *texttextures = NULL;
	x_pos=100.0f;
	y_pos=1.0f;
	z_pos=100.0f;
	x_rot=45.0f;
	driving_car=0;
	start_lock=true;
	GLuint map_list_terrain;
	GLuint map_list_other;
	GLuint white_list;
    SDL_ShowCursor(SDL_TRUE);
	load_textures();
    SDL_Event event;
	discoverVehicles();
	loadVehicleIcons();
	load_map_icons();
	load_icons();
	hud_surf = SDL_CreateRGBSurfaceWithFormat(0, 800, 600, 32, SDL_PIXELFORMAT_BGRA32);
	volant_pos=0.0f;
	printf("creating car\n");
	// cars.push_back({});
	cars.emplace_back();
	printf("naming car\n");
	strcpy(cars[driving_car].name, "sportcar");
	printf("\n");
	reset_vehicle(cars[driving_car]);
	load_car(cars[driving_car]);
	load_car_mesh(cars[driving_car]);
	load_objects();
	// gen_map_other();
	cars[driving_car].deformation_system=0;
	init_minimap();
	last_x_pos=x_pos;
	last_z_pos=z_pos;
	if (renderer==0){
		white_list = rend_white();
	}
	get_gl_info();
    running = 1;
	map_to_be_generated=false;
	printf("destroying splash screen\n");
	SDL_DestroyRenderer(rendere);
	SDL_DestroyTexture(texture);
	SDL_DestroyWindow(splashscreen);
	x_pos=30;
	z_pos=30;
	y_pos=5;
	for (int i = 0; i < 3; i++) {
		carb.cars[i].resize(cars.size());
	}
	printf("fyz thread\n");
	fysics_thread = std::thread(step_simulation);
	printf("pausing for start\n");
	setPause(true);
	printf("raisewindow\n");
	SDL_RaiseWindow(window);
	pause_zaloha=false;
	printf("starting main loop\n");
    while (running) {
        timestart = SDL_GetTicks64();
		uint64_t last_t=timestart;
		generate_map=false;
		nextframe=false;
		cars[driving_car].niceni=niceni;
		max_chunks_loaded=((float)((render_distance/CHUNK_SIZE)*(render_distance/CHUNK_SIZE))*2.0f);
		if (max_chunks_loaded<default_max_chunks_loaded){
			max_chunks_loaded=default_max_chunks_loaded;
		}
		if (chunks_loaded>max_chunks_loaded){
			auto_unload_chunks();
		}
		debug_data.clear();
		log("processing events");
		result = process_events(screen);
		process_times[0] = SDL_GetTicks64() - last_t;
		last_t = SDL_GetTicks64();
		log("update car mesh");
		if (carb.has_new_data){
			int idx=carb.render_idx;
			carb.render_idx=carb.ready_idx.load();
			carb.ready_idx.store(idx);
			carb.has_new_data.store(false);
		}
		update_car_mesh();
		log("recalculate normals");
		recalculate_normals();
		process_times[1] = SDL_GetTicks64() - last_t;
		last_t = SDL_GetTicks64();
		log("render hud");
		if (render_hud()){
			printf("reloading game stuff\n");
			if (generate_map){
				setPause(true);
				progress_bar(0.0f, "Generating map...");
				mapgen=true;
				tree_pos_cache.clear();
				bush_pos_cache.clear();
				printf("regenerating map\n");
				load_settings();
				MAP_SIZE=DEFAULT_MAP_SIZE;
				if (selected_map==0){
					tex_pres=1;
					render_distance=300.0f;
				}
				obj_textures_count=0;
				objects.clear();
				lqobjects.clear();
				if (selected_map<3){
					load_objects();
				}
				clear_chunks(false);
    			clear_chunks_heightmap();
				if (selected_map<3){

					init_gen_heightmap();
					if (selected_map!=0){
						flattest_places=find_flat_locations(MAP_SIZE,1.0f,100, 200.0f, 10.0f);
					}
					if (selected_map!=MAP_TESTMAP){
						gen_roads();
					}
					// gen_heightmap();
					gen_map_other();
					// update_static_objects();
					load_textures();
					generate_map=false;
					if (selected_map==2){
						clear_chunks_heightmap();
					}
				}
				mapgen=false;
				if (selected_map>2){
					map_name="assets/maps/testmap/map.json";
					load_map(map_name);
					apply_map_from_editor();
				}
				gen_heightmap_roads();
				if (selected_map<3){
					place_trees();
				}
				progress_bar(0.9f, "Finishing...");
				init_collision_boxes();
				if (selected_map==1){
					x_pos=spawnpoint.x;
					z_pos=spawnpoint.y;
					y_pos=get_heightmap_height(x_pos, z_pos)+2.0f;
				} else if (selected_map==0){
					x_pos=40.0f;
					y_pos=1.0f;
					z_pos=35.0f;
				} else if (selected_map==2){
					x_pos=spawnpoint.x;
					z_pos=spawnpoint.y;
					y_pos=get_heightmap_height(x_pos, z_pos)+2.0f;
				}
				bake_minimap();
				put_min_max_to_chunks();
				in_car_mode=1;
				static_plan.clear();
				chunks_with_static_buffers.clear();
				if (check_static_objects_update(static_plan)) {
					// apply_static_objects_update(static_plan, 10);
				}
				last_x_pos=1000000.0f;
				last_z_pos=1000000.0f;
				setPause(false);
				pause_zaloha=false;
			}
			if (shall_load_car){
				// shall_load_car=false;
				setPause(true);
				if (permission_to_add_car){
					printf("adding car");
					permission_to_add_car=false;
					driving_car=cars.size();
					// cars.push_back({});
					cars.emplace_back();
					for (int i = 0; i < 3; i++){
						carb.cars[i].resize(cars.size());
					}
				}
				printf("copying car name (car_names.size() returns %d)\n", car_names.size());
				int global_idx = (current_category_index == -1) 
					? current_root_items[selected_car] 
					: menu_items[current_category_index].sub_items[selected_car];

				// 2. A až teď vytáhneme správné jméno pro zobrazení v HUDu
				progress_bar(0.0f, "Loading car...");
				selected_skin_variant = menu_items[global_idx].selected_skin;
				car_name = car_names[global_idx];
				printf("reseting car\n");
				reset_vehicle(cars[driving_car]);
				// x_shift=0.0f;
				// z_shift=0.0f;
				printf("load car\n");
				load_car(cars[driving_car]);
				printf("load car mesh\n");
				progress_bar(0.2f, "Loading car...");
				load_car_mesh(cars[driving_car]);
				progress_bar(0.3f, "Loading car...");
				calculate_car_deformation(cars[driving_car]);
				progress_bar(0.4f, "Loading car...");
				init_vehicle(cars[driving_car], z_pos,x_pos,y_pos);
				bool spawned=false;
				float upshift=0.1f;
				float celkem_upshift=0.0f;
				bool collidet;
				printf("starting car upshifting spawn\n");
				while (true){
					// spawned=true;
					for (int point_index=0; point_index<cars[driving_car].points_count;point_index++){
						point& p=cars[driving_car].points[point_index];
						Vec3 pos;
						pos.x=p.x;
						pos.y=p.y;
						pos.z=p.z;
						if (p.collide){
							calculate_terrain_collisions(p, 0.1f);
							calculate_OBB_collisions(p, 0.1f, cars[driving_car].x_shift, cars[driving_car].z_shift);
						}
						collidet=false;
						if (p.x!=pos.x || p.y!=pos.y || p.z!=pos.z){
							collidet=true;
							printf("point number %d collided at %f %f %f\n", point_index, p.x, p.y, p.z);
							p.x=pos.x;
							p.y=pos.y;
							p.z=pos.z;
							break;
						}
					}
					if (!collidet){
						printf("car spawned succesfully with no collisions\n");
						break;
					}
					// break;
					for (auto& p:cars[driving_car].points){
						p.y+=upshift;
					}
					printf("upshifting %f\n", celkem_upshift);
					if (celkem_upshift>1000.0f){
						printf("upshift limit reached, breaking\n");
						break;
					}
					celkem_upshift+=upshift;
				}
				printf("upshifting done\n");
				progress_bar(0.5f, "Loading car...");
				create_car_buffers();

				printf("initing this cars audio stuff\n");
				progress_bar(0.6f, "Loading car...");
				audio_load_sound1();
				progress_bar(0.7f, "Loading car...");
				audio_load_sound2();
				progress_bar(0.8f, "Loading car...");
				audio_switch_to_sound1();
				progress_bar(0.9f, "Loading car...");
				audio_start_loop();
				setPause(pause_zaloha);
			}
			game_start=(float)SDL_GetTicks64()/1000.0f;
			printf("starting game\n");
			pause_zaloha=paused;
		}
		log("render hud done, setting camera view");
		z_rot=0.0f;
		if (in_car_mode!=0){
			if (in_car_mode==1){
				float target_x_rot = -get_car_rotation_y(cars[driving_car], driving_car) * RAD_DEG - 270.0f;
				float rot_smoothness = 2.0f/fps;
				float max_sync_limit = 30.0f; // Maximální povolený rozdíl ve stupních
				float diff = target_x_rot - smooth_x_rot;
				while (diff < -180.0f) diff += 360.0f;
				while (diff > 180.0f)  diff -= 360.0f;
				if (diff > max_sync_limit)  diff = max_sync_limit;
				if (diff < -max_sync_limit) diff = -max_sync_limit;
				smooth_x_rot += diff * rot_smoothness;
				x_rot = smooth_x_rot; // Tady to přepíšeme, aby zbytek tvého kódu fungoval
				y_rot = -10.0f;       // To máš zafixované pro sklon
				z_pos = carb.cars[carb.render_idx][driving_car].pos_z + (sin(-x_rot / RAD_DEG) * -cars[driving_car].v3rd.x);
				x_pos = carb.cars[carb.render_idx][driving_car].pos_x - (cos(x_rot / RAD_DEG) * -cars[driving_car].v3rd.x);
				y_pos = carb.cars[carb.render_idx][driving_car].pos_y + cars[driving_car].v3rd.y;


				if (y_pos<get_heightmap_height(x_pos,z_pos)+0.2f){
					y_pos=get_heightmap_height(x_pos,z_pos)+0.2f;
				}
			} else if (in_car_mode==2){
				update_first_person_camera(
					fps,
					smooth_fwd, smooth_up,
					x_rot, y_rot, z_rot,
					x_pos, y_pos, z_pos
				);
			}

		}
		log("done");
		if (!check_in_progress) {
			static Uint64 last_check_time = 0; // stejný typ jako SDL_GetTicks64()
			constexpr int MIN_CHUNKS_PER_FRAME = 1;
			constexpr int MAX_CHUNKS_PER_FRAME = 16; // nastav podle toho, co zvládne 1 snímek bez záseku

			 bool moved = fabsf(last_x_pos - x_pos) > render_distance * rerender_interval ||
						fabsf(last_z_pos - z_pos) > render_distance * rerender_interval;
			 bool timed_out = (timestart - last_check_time) > 1500;

			if (moved || timed_out) {
				last_check_time = timestart;
				max_chunks_to_apply = clamp(max_chunks_to_apply, MIN_CHUNKS_PER_FRAME, MAX_CHUNKS_PER_FRAME);

				if (static_plan.remaining() != 0) {
					if (total_chunks_applyed > 0) {
						float ratio = std::min(10.0f, (float)static_plan.remaining() / (float)total_chunks_applyed);
						int new_max = (int)((float)max_chunks_to_apply * (1.0f + ratio));
						if (new_max <= max_chunks_to_apply) {
							new_max = max_chunks_to_apply + 1;
						} else {
							new_max = clamp(new_max, MIN_CHUNKS_PER_FRAME, max_chunks_to_apply * 2);
						}
						max_chunks_to_apply = clamp(new_max, MIN_CHUNKS_PER_FRAME, MAX_CHUNKS_PER_FRAME);
					} else {
						max_chunks_to_apply = clamp(max_chunks_to_apply + 1, MIN_CHUNKS_PER_FRAME, MAX_CHUNKS_PER_FRAME);
					}
				} else if (frames_used > 0) {
					// Snižuj jen pokud se něco reálně načetlo, ne když hráč jen stál na místě
					float ratio = (float)frames_lost / (float)frames_used;
					int new_max = (int)((float)max_chunks_to_apply / (1.0f + ratio));
					max_chunks_to_apply = clamp(new_max, MIN_CHUNKS_PER_FRAME, MAX_CHUNKS_PER_FRAME);
				}

				total_chunks_applyed = 0;
				frames_lost = 0;
				frames_used = 0;

				check_future = std::async(std::launch::async, []() {
					StaticObjectsPlan temp_plan;
					check_static_objects_update(temp_plan);
					return temp_plan;
				});
				check_in_progress = true;

				last_x_pos = x_pos;
				last_z_pos = z_pos;
			} else {
				// Spouští se jen tehdy, když právě neběží vlákno na pozadí (žádný race s check_future)
				int applied = apply_static_objects_update(static_plan, max_chunks_to_apply);
				total_chunks_applyed += applied;

				if (applied > 0 || static_plan.remaining() != 0) {
					frames_used++;
				} else {
					frames_lost++;
				}
			}
		} else {
			if (check_future.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
				static_plan = check_future.get();
				check_in_progress = false;
			}
		}
		render();
		render_imgui();
		log("swapwindow");
		SDL_GL_SwapWindow(window);
		process_times[2] = SDL_GetTicks64() - last_t;
		last_t = SDL_GetTicks64();
		int render_process_sum=0;
		for (i=0;i<RENDER_PROCESS_COUNT-1;i++){
			render_process_sum+=render_process_times[i];
		}
		render_process_times[RENDER_PROCESS_COUNT-1]=process_times[2]-render_process_sum;
		process_times[3] = SDL_GetTicks64() - last_t;
		last_t = SDL_GetTicks64();
		log("audio");
		audio_set_speed(1.0f+cars[driving_car].velocity/cars[driving_car].sound_divider);
		audio_update();
		process_times[4] = SDL_GetTicks64() - last_t;
		last_t = SDL_GetTicks64();
		//draw_hud(data_on_screen);
		log("simulation");
		// if (!paused && menu_type==0){
		// 	if (slomo){
		// 		step_simulation((1.0f/fps)/slomo_slowness);
		// 	} else {
		// 		if (fps>=MIN_REALTIME_FPS){
		// 			step_simulation(1.0f/fps);
		// 			snprintf(warning_text, sizeof(warning_text), "Simulation running in real-time.");
		// 		} else {
		// 			step_simulation(0.05);
		// 			snprintf(warning_text, sizeof(warning_text), "! Your FPS is to low to run the simulation in real time !\nThe minimum FPS to run in real time is %d.", MIN_REALTIME_FPS);
		// 		}
		// 	}
		// } else if (nextframe && menu_type==0){
		// 	step_simulation(1.0f/SIMULATION_FREQ*collision_skip_rate);
		// }
		if (slomo){
			carb.slomo_slowness.store(slomo_slowness);
		} else {
			carb.slomo_slowness.store(1.0f);
		}
		process_times[5] = SDL_GetTicks64() - last_t;
		last_t = SDL_GetTicks64();
		game_time=((float)timestart/1000.0f)-game_start;
		
		
		voxel_debug=(debug.mode==3);
		process_times[6] = SDL_GetTicks64() - last_t;
		last_t = SDL_GetTicks64();
		framelenght = SDL_GetTicks64() - timestart;
		fps_update();
    }
	if (check_in_progress && check_future.valid()) {
    check_future.wait();
    check_in_progress = false;
}

carb.fyz_stop.store(true);
carb.pause_requested.store(false);
if (fysics_thread.joinable()) {
    fysics_thread.join();
}

ImGui_ImplOpenGL3_Shutdown();
ImGui_ImplSDL2_Shutdown();
ImGui::DestroyContext();

SDL_GL_DeleteContext(context);
SDL_DestroyWindow(window);
SDL_Quit();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
