#ifndef EVENTS_HPP
#define EVENTS_HPP
#ifndef INCLUDES
#define INCLUDES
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
#include "sdl_includes.h"
#include "opengl_include.h"
#include <algorithm>
#include "../libs/fastnoiselite.h"
#include "constants.h"
#include "types.hpp"
#include "global_vars.hpp"
#include "general_functions.hpp"
#include "gui.hpp"
#include "renderer.hpp"
#include "map.hpp"
#include "heightmap.hpp"
#include "car.hpp"
#include "softsoft.hpp"
#include "fysics.hpp"
#include "sound.hpp"
#endif
void toggle_strain_display_mode();
void change_selected_skin(int direction);

// === Efekt opilosti v ovládání (zpoždění řízení/plynu/brzdy + občasné kývání) ===
struct DrunkInputEvent {
	Uint32 apply_ms;
	int value;
};

struct DrunkDelayQueue {
	static const int CAP = 64;
	DrunkInputEvent events[CAP];
	int head = 0, tail = 0, count = 0;
	int last_raw = 0;
	int delayed = 0;

	void reset(int val) {
		head = tail = count = 0;
		last_raw = val;
		delayed = val;
	}

	int update(int raw, Uint32 sim_ms, Uint32 delay_ms) {
		if (raw != last_raw) {
			last_raw = raw;
			Uint32 target_ms = sim_ms + delay_ms;

			// Zachovat pořadí i pokud drunk_intensity zrovna klesá
			if (count > 0) {
				int last_idx = (tail - 1 + CAP) % CAP;
				if ((Sint32)(target_ms - events[last_idx].apply_ms) < 0) {
					target_ms = events[last_idx].apply_ms;
				}
			}

			if (count < CAP) {
				events[tail].apply_ms = target_ms;
				events[tail].value = raw;
				tail = (tail + 1) % CAP;
				count++;
			} else {
				delayed = events[head].value;
				events[head].apply_ms = target_ms;
				events[head].value = raw;
				head = (head + 1) % CAP;
				tail = head;
			}
		}

		while (count > 0 && (Sint32)(sim_ms - events[head].apply_ms) >= 0) {
			delayed = events[head].value;
			head = (head + 1) % CAP;
			count--;
		}

		return delayed;
	}
};

static inline float drunk_rand01() {
	return (float)rand() / (float)RAND_MAX;
}

static void update_drunk_inputs(bool fx_enabled, float promile_raw,
                                int raw_steer_dir, bool raw_gas, bool raw_brake,
                                int current_car, bool is_paused,
                                int& out_steer_dir, bool& out_gas, bool& out_brake,
                                float& out_sway_target, float& out_sway_delta) {
	static bool was_active = false;
	static DrunkDelayQueue steer_q;
	static DrunkDelayQueue pedal_q;
	static int last_car = -1;

	static Uint32 last_tick_ms = 0;
	static Uint32 sim_ms = 0;

	static bool sway_active = false;
	static float sway_timer = 0.0f;
	static float sway_duration = 1.0f;
	static float sway_amp = 0.0f;
	static float sway_cooldown = 2.0f;
	static float prev_sway = 0.0f;

	int raw_pedals = (raw_gas ? 1 : 0) | (raw_brake ? 2 : 0);

	// Když je fx.show_fx vypnuté nebo je hráč střízlivý, nic se nepočítá
	if (!fx_enabled || promile_raw <= 0.05f) {
		if (was_active) {
			steer_q.reset(raw_steer_dir);
			pedal_q.reset(raw_pedals);
			last_tick_ms = 0;
			sway_active = false;
			sway_timer = 0.0f;
			prev_sway = 0.0f;
			sway_cooldown = 1.5f;
			was_active = false;
		}
		out_steer_dir = raw_steer_dir;
		out_gas = raw_gas;
		out_brake = raw_brake;
		out_sway_target = 0.0f;
		out_sway_delta = 0.0f;
		return;
	}

	// První snímek po zapnutí efektu nebo přepnutí auta (TAB) -> čistý start od aktuálních kláves
	if (!was_active || current_car != last_car) {
		steer_q.reset(raw_steer_dir);
		pedal_q.reset(raw_pedals);
		last_car = current_car;
		last_tick_ms = SDL_GetTicks();
		sway_active = false;
		sway_timer = 0.0f;
		prev_sway = 0.0f;
		sway_cooldown = 1.5f;
		was_active = true;

		out_steer_dir = raw_steer_dir;
		out_gas = raw_gas;
		out_brake = raw_brake;
		out_sway_target = 0.0f;
		out_sway_delta = 0.0f;
		return;
	}

	Uint32 now_tick = SDL_GetTicks();
	Uint32 dt_ms = now_tick - last_tick_ms;
	last_tick_ms = now_tick;
	if (dt_ms > 100) dt_ms = 100; // ochrana při záseku / alt-tabu
	float dt = (float)dt_ms * 0.001f;

	if (!is_paused) {
		sim_ms += dt_ms;
	}

	float promile = clamp(promile_raw, 0.0f, 5.0f);
	// Zpoždění roste kvadraticky:
	// 0.2‰ -> 13 ms, 0.5‰ -> 50 ms, 1.0‰ -> 155 ms, 1.5‰ -> 315 ms, 2.0‰ -> 530 ms, 2.5‰ -> 800 ms
	Uint32 delay_ms = (Uint32)clamp(45.0f * promile + 110.0f * promile * promile, 0.0f, 1000.0f);

	// --- 1) Zpoždění řízení i pedálů ---
	out_steer_dir = steer_q.update(raw_steer_dir, sim_ms, delay_ms);
	int delayed_pedals = pedal_q.update(raw_pedals, sim_ms, delay_ms);
	out_gas = (delayed_pedals & 1) != 0;
	out_brake = (delayed_pedals & 2) != 0;

	// --- 2) Náhodné plynulé kývání volantu do stran ---
	float sway_val = prev_sway;
	if (!is_paused) {
		if (!sway_active) {
			sway_val = 0.0f;
			sway_cooldown -= dt;
			if (sway_cooldown <= 0.0f) {
				sway_active = true;
				sway_timer = 0.0f;
				// Pomalejší, táhlejší ujetí z pruhu místo rychlého škubnutí (1.2 - 2.7 s)
				sway_duration = 1.20f + drunk_rand01() * 1.50f;

				// Kvadratická síla: 0.5‰ -> ~4°, 1.0‰ -> ~16°, 1.5‰ -> ~36°, 2.0‰ -> ~65°, 2.5‰ -> ~101°
				float max_amp = clamp(promile * promile * 0.025f, 0.0f, 0.25f);

				float dir_sign = (rand() % 2 == 0) ? 1.0f : -1.0f;
				sway_amp = dir_sign * (0.4f + 0.6f * drunk_rand01()) * max_amp;
			}
		} else {
			sway_timer += dt;
			float p = sway_timer / sway_duration;
			if (p >= 1.0f) {
				sway_active = false;
				sway_val = 0.0f;
				// Delší pauzy u nízkých hodnot: 0.5‰ -> 3.9–9.0 s, 2.5‰ -> 1.4–3.2 s
				float base_wait = clamp(7.5f - promile * 2.1f, 1.5f, 7.5f);
				sway_cooldown = base_wait * (0.6f + drunk_rand01() * 0.8f);
			} else {
				sway_val = sway_amp * 0.5f * (1.0f - cosf(6.2831853f * p));
			}
		}
	}

	out_sway_target = sway_val;
	out_sway_delta = sway_val - prev_sway;
	prev_sway = sway_val;
}
void quit(int code)
{
    SDL_Quit();
    exit(code);
}
int handle_key(SDL_Keysym keysym, SDL_Window* screen)
{

    switch (keysym.sym) {
	case SDL_WINDOWEVENT:
		if (event.window.event==SDL_WINDOWEVENT_CLOSE){
			SDL_Quit();
			running=false;
			SDL_DestroyWindow(window);
			exit(0);
		}
		break;
	case SDLK_LSHIFT:
		shift=1;
		break;
	case SDLK_q:
		x_rot=0.0;
		y_rot=0.0;
		break;
	case SDLK_x:
		slomo=!slomo;
		break;
	case SDLK_c:
		//nothig happens here
		break;
	case SDLK_z:
		shadowmap_debug=!shadowmap_debug;
		break;
	// case SDLK_F2:
	// 	rubish = system("scrot");
	// 	break;
	case SDLK_F3:
		debug.mode++;
		if (debug.mode>DEBUG_MODES-1){
			debug.mode=0;
		}
		break;
	case SDLK_F2:
		editor_mode=!editor_mode;
		break;
	case SDLK_TAB:
		printf("driving car %d\n", driving_car);
		driving_car++;
		if (driving_car>=cars.size()){
			driving_car=0;
		}
		printf("driving car %d\n", driving_car);
		change_driving_car_vars();
		break;
	case SDLK_h:
		in_car_mode++;
		if (in_car_mode>2){in_car_mode=0;}
		if (in_car_mode==0 || in_car_mode==1){
			NEAR=0.5f;
		} else if (in_car_mode==2){
			NEAR=0.1f;
		}
		SDL_WarpMouseInWindow(screen,WD2,HD2);
		cam_change_time=SDL_GetTicks();
		force_hud_render=true;
		break;
	case SDLK_p:
		paused=!paused;
		    printf("PAUSING: faces=%d vertices=%d points=%d joints=%d active joints=%d\n", 
           cars[driving_car].faces_count, cars[driving_car].vertices_count, cars[driving_car].points_count, cars[driving_car].joints_count, cars[driving_car].active_joints_count);
		force_hud_render=true;
		break;
	// case SDLK_l:
	// 	slomo=!slomo;
	// 	break;
	case SDLK_RIGHT:
		if (menu_type==3){
			selected_car++;
			menu_delta=0;
			moving_menu=1;
			break;
		}
		if (menu_type==2){
			selected_map++;
			menu_delta=0;
			moving_menu=1;
			break;
		}
		nextframe=true;
		break;
	case SDLK_LEFT:
		if (menu_type==3){
			selected_car--;
			menu_delta=0;
			moving_menu=-1;
			break;
		}
		if (menu_type==2){
			selected_map--;
			menu_delta=0;
			moving_menu=-1;
			break;
		}
		break;
	case SDLK_UP:
		if (menu_type==3){
			change_selected_skin(1);
			break;
		}
		break;
	case SDLK_DOWN:
		if (menu_type==3){
			change_selected_skin(-1);
			break;
		}
		break;
	case SDLK_r:
		if (menu_type==3){
			menu_type=0;
		} else {
			menu_type=3;
			blur_time=0.0f;
			permission_to_add_car=true;
		}
		break;
	case SDLK_v:
		if (menu_type==3){
			menu_type=0;
		} else {
			menu_type=3;
			blur_time=0.0f;
		}
		break;
	case SDLK_o:
		hud_stuff_render_mode++;
		if (hud_stuff_render_mode>2){
			hud_stuff_render_mode=0;
		}
		break;
	case SDLK_b:
		technical_render=!technical_render;
		break;
	case SDLK_n:
		toggle_strain_display_mode();
		break;
	case SDLK_1:
		// x_pos=chaloupka_x;
		// z_pos=chaloupka_z;
		// y_pos=chaloupka_y;
		x_pos=chaloupky[1].x;
		z_pos=chaloupky[1].y;
		y_pos=get_heightmap_height(x_pos, z_pos)+2.0f;
		break;
	case SDLK_2:
		// x_pos=chaloupka_x;
		// z_pos=chaloupka_z;
		// y_pos=chaloupka_y;
		x_pos=3000;
		z_pos=3000;
		y_pos=get_heightmap_height(x_pos, z_pos)+2.0f;
		break;
	case SDLK_F4:
		printf("FPS: %f\nrender process times\n", fps);
		for (i=0;i<RENDER_PROCESS_COUNT;i++){
			printf("    %s: %d \n", render_process_names[i], render_process_times[i]);
		}
		printf("\n\nprocess times\n");
		for (i=0;i<PROCESS_COUNT;i++){
			printf("    %s: %d \n", process_names[i], process_times[i]);
		}
		break;
	case SDLK_m:
		show_minimap=!show_minimap;
		break;
	case SDLK_e:
		cars[driving_car].rucka=!cars[driving_car].rucka;
		break;
	case SDLK_ESCAPE:

		// quit(0);
		escape=true;
		if (menu_type==MENU_TYPE_NONE){
			menu_type=MENU_TYPE_PAUSE;
			pause_zaloha=paused;
			paused=true;
		} else if (menu_type==MENU_TYPE_PAUSE){
			menu_type=MENU_TYPE_NONE;
			paused=pause_zaloha;
		}
		break;
    }
    return ret;
}
int process_events(SDL_Window* screen)
{
	ret=0;
	steering=false;
	// clic=false;
	// While at least one event present
ImGuiIO& io = ImGui::GetIO(); 

	while (SDL_PollEvent(&event)) {
		ImGui_ImplSDL2_ProcessEvent(&event);

		if (io.WantCaptureMouse && (
			event.type == SDL_MOUSEBUTTONDOWN ||
			event.type == SDL_MOUSEBUTTONUP ||
			event.type == SDL_MOUSEWHEEL ||
			event.type == SDL_MOUSEMOTION)) {
			continue;
		}
		if (io.WantTextInput&&(event.type==SDL_KEYDOWN||event.type==SDL_KEYUP)){
			continue;
		}
		switch (event.type) {
			case SDL_QUIT:
				quit(0);
				ret=10;
				break;
			case SDL_KEYDOWN:
				ret=handle_key(event.key.keysym,screen);
				break;
			case SDL_KEYUP:
				if (event.key.keysym.sym==SDLK_LSHIFT){
					shift=0;
				}
				break;
			case SDL_MOUSEMOTION:
				x_mouse=event.motion.x;
				y_mouse=event.motion.y;
				SDL_GetMouseState(&mouseX, &mouseY);
				// mousepoint={(int)((float)mouseX*retina_scale), (int)((float)mouseY*retina_scale)};
				mousepoint={(int)(((float)mouseX/(float)WIDTH)*(float)HUD_WIDTH), (int)(((float)mouseY/(float)HEIGHT)*(float)HUD_HEIGHT)};
				if (menu_type==0){
					if (in_car_mode){
						// volant_pos=-((x_mouse-WD2)*CITLIVOST_RIZENI);

					} else {
						x_rot+=(float)(x_mouse-WD2)/WIDTH*ROT_SPEED;
						y_rot-=(float)(y_mouse-HD2)/WIDTH*ROT_SPEED;
					}
				    SDL_ShowCursor(SDL_FALSE);
					y_rot=clamp(y_rot,-90.0f,90.0f);
				} else {
				    SDL_ShowCursor(SDL_TRUE);
				}
				// deltaX = event.motion.x - lastMouseX;
                // deltaY = event.motion.y - lastMouseY;
                // y_mouse += deltaX * 0.1f;  // Rotace do stran
                // x_mouse -= deltaY * 0.1f;  // Rotace nahoru/dolů
                // if (x_mouse > 90.0f){x_mouse = 90.0f;}
                // if (x_mouse < -90.0f){ x_mouse = -90.0f;}
                // lastMouseX = event.motion.x;
                // lastMouseY = event.motion.y;
			case SDL_MOUSEBUTTONDOWN:
				if (event.button.button==1){
					prk=1;
					clic=true;
				}
				break;
			case SDL_MOUSEBUTTONUP:
				if (event.button.button==1){
					prk=0;
					// clic=true;
				}
				break;

		}
	}
	float mult=1.03f;
	if (prk){
		if (shift) {
			// Let dozadu: zvětšíme zápornou rychlost a ještě trochu přidáme
			speed = (speed * mult) - SP; 
		} else {
			// Let dopředu: zvětšíme kladnou rychlost a ještě trochu přidáme
			speed = (speed * mult) + SP;
		}
	} else {
		speed=0.0f;
	}
	//printf("%f",speed);
	//printf("%d",event.button.button);
	if (menu_type==0){
		if (in_car_mode==0){
			x_pos-=sin_deg(x_rot+90)*sin_deg(y_rot-90)*speed/fps;
			y_pos+=sin_deg(y_rot)*speed/fps;
			z_pos-=sin_deg(x_rot)*sin_deg(y_rot-90)*speed/fps;
			SDL_WarpMouseInWindow(screen,WD2,HD2);
			if (debug.mode==0){
				y_pos=clamp(y_pos,get_heightmap_height(x_pos, z_pos)+0.1f, 10000000.0f);
			}
		}
	}



	const Uint8* keys = SDL_GetKeyboardState(NULL);

	float step = steer_speed*2.0f/fps;
	bool raw_gas = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP];
	bool raw_brake = keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN];

	int raw_steer_dir = 0;
	if (keys[SDL_SCANCODE_D] || (keys[SDL_SCANCODE_RIGHT] && !paused)) {
		raw_steer_dir -= 1;
	}
	if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) {
		raw_steer_dir += 1;
	}

	int steer_dir = raw_steer_dir;
	bool gas_active = raw_gas;
	bool brake_active = raw_brake;
	float sway_target = 0.0f;
	float sway_delta = 0.0f;

	update_drunk_inputs(post_process_fx.show_fx, post_process_fx.drunk_intensity,
	                    raw_steer_dir, raw_gas, raw_brake,
	                    driving_car, paused,
	                    steer_dir, gas_active, brake_active,
	                    sway_target, sway_delta);

	if (gas_active) {
		cars[driving_car].engine_force = cars[driving_car].engine_power;
		if (cars[driving_car].velocity < 30.0f) {
			cars[driving_car].engine_force += cars[driving_car].engine_force * (1.0f - (cars[driving_car].velocity / 30.0f)) * 1.1f;
		}
		if (!last_time_gas) {
			audio_switch_to_sound2();
			last_time_gas = true;
		}
	} else {
		if (last_time_gas) {
			audio_switch_to_sound1();
			last_time_gas = false;
		}
		cars[driving_car].engine_force = 0.0f;
	}

	if (brake_active) {
		cars[driving_car].engine_force = -cars[driving_car].engine_power;
	}

	float& vp = cars[driving_car].volant_pos;
	if (steer_dir != 0) {
		steering = true;
		bool turning_out = (vp * steer_dir >= 0.0f);
		float active_step = turning_out ? (step * (0.35f + 1.3f * fabsf(vp))) : step;
		vp += active_step * (float)steer_dir + sway_delta;
	}

	if (keys[SDL_SCANCODE_F]) {
		FOV = zoom_fov;
	} else {
		FOV = default_fov;
	}

	if (!steering) {
		float diff = sway_target - vp;
		if (diff > step) {
			vp += step;
		} else if (diff < -step) {
			vp -= step;
		} else {
			vp = sway_target;
		}
	}
	cars[driving_car].volant_pos=clamp(cars[driving_car].volant_pos,-1.0f, 1.0f);
	if (cars.size() >= 2) {
		cardata& c = (driving_car == 1) ? cars[0] : cars[1];
		float c_step = c.steer_speed * 2.0f / fps;

		if (keys[SDL_SCANCODE_I]) {
			c.engine_force = c.engine_power;
		} else {
			c.engine_force = 0.0f;
		}
		if (keys[SDL_SCANCODE_K]) {
			c.engine_force = -c.engine_power;
		}

		bool c_steering = false;
		int c_steer_dir = 0;
		if (keys[SDL_SCANCODE_L]) {
			c_steer_dir -= 1;
		}
		if (keys[SDL_SCANCODE_J]) {
			c_steer_dir += 1;
		}

		float& cvp = c.volant_pos;
		if (c_steer_dir != 0) {
			c_steering = true;
			bool turning_out = (cvp * c_steer_dir >= 0.0f);
			float active_step = turning_out ? (c_step * (0.35f + 1.3f * fabsf(cvp))) : c_step;
			cvp += active_step * (float)c_steer_dir;
		}

		if (!c_steering) {
			if (cvp > c_step) {
				cvp -= c_step;
			} else if (cvp < -c_step) {
				cvp += c_step;
			} else {
				cvp = 0.0f;
			}
		}

		c.volant_pos = clamp(c.volant_pos, -1.0f, 1.0f);
	}
	selected_car=clamp(selected_car,0,number_of_vehicles-1);



	return ret;
}
void run_essencials(){
    process_events(screen);
    // render_hud();
    render();
    SDL_GL_SwapWindow(window);
}
#endif
