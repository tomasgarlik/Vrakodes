#ifndef GUI_H
#define GUI_H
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
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"
#endif
SDL_Surface* TTF_RenderUTF8_Multiline(TTF_Font* font,const char* text,SDL_Color color) {
    // 1) spočítat počet řádků
    int lines = 1;
    for (const char* c = text; *c; c++)
        if (*c == '\n') lines++;

    // 2) rozdělit text na řádky
    char** rows = (char**)malloc(sizeof(char*) * lines);
    int row = 0;
    const char* start = text;

    for (const char* c = text; ; c++) {
        if (*c == '\n' || *c == '\0') {
            int len = c - start;
            rows[row] = (char*)malloc(len + 1);
            memcpy(rows[row], start, len);
            rows[row][len] = 0;
            row++;
            start = c + 1;
        }
        if (*c == '\0') break;
    }

    // 3) vyrenderovat každý řádek
    SDL_Surface** surfaces = (SDL_Surface**)malloc(sizeof(SDL_Surface*) * lines);

    int max_w = 0;
    int total_h = 0;

    for (int i = 0; i < lines; i++) {
        surfaces[i] = TTF_RenderUTF8_Blended(font, rows[i], color);
        if (!surfaces[i]) return NULL;

        if (surfaces[i]->w > max_w) max_w = surfaces[i]->w;
        total_h += surfaces[i]->h;
    }

    // 4) cílový surface
    SDL_Surface* result =
        SDL_CreateRGBSurfaceWithFormat(
            0, max_w, total_h, 32, SDL_PIXELFORMAT_RGBA32
        );

    // 5) blit řádků pod sebe
    int y = 0;
    for (int i = 0; i < lines; i++) {
        SDL_Rect dst = {0, y, surfaces[i]->w, surfaces[i]->h};
        SDL_BlitSurface(surfaces[i], NULL, result, &dst);
        y += surfaces[i]->h;

        SDL_FreeSurface(surfaces[i]);
        free(rows[i]);
    }

    free(rows);
    free(surfaces);

    return result;
}

bool display_button(int x, int y, int w, int h, const char* text) {
    SDL_Rect buttonRect = {gpx(x), gpx(y), gpx(w), gpx(h)};
    
    // Draw button background (icons[6])
    if (SDL_PointInRect(&mousepoint, &buttonRect)) {
        SDL_SetSurfaceColorMod(icons[6], 200, 200, 200);  // Hover dim
        if (clic) {
            return true;  // Button clicked
        }
    } else {
        SDL_SetSurfaceColorMod(icons[6], 255, 255, 255);  // Normal color
    }
    SDL_BlitScaled(icons[6], NULL, hud_surf, &buttonRect);
    
    // Draw text over button
    SDL_Surface* textSurf = TTF_RenderUTF8_Blended(font, text, (SDL_Color){255, 255, 255, 255});
    if (textSurf) {
        SDL_Rect textPos = {
            buttonRect.x + (buttonRect.w/5),
            buttonRect.y + (buttonRect.h/6),
            buttonRect.w - (buttonRect.w/5)*2,
            buttonRect.h - (buttonRect.h/6)*2
        };
        SDL_BlitScaled(textSurf, NULL, hud_surf, &textPos);
        SDL_FreeSurface(textSurf);
    }
    
    return false;
}
int get_current_menu_index(int index) {
    int global_idx = -1;
    if (current_category_index == -1) {
        if (index >= 0 && index < (int)current_root_items.size()) {
            global_idx = current_root_items[index];
        }
    } else {
        const MenuNode& cat = menu_items[current_category_index];
        if (index >= 0 && index < (int)cat.sub_items.size()) {
            global_idx = cat.sub_items[index];
        }
    }
    return global_idx >= 0 && global_idx < (int)menu_items.size() ? global_idx : -1;
}

void change_selected_skin(int direction) {
    if (moving_menu != 0) return;

    int global_idx = get_current_menu_index(selected_car);
    if (global_idx < 0 || menu_items[global_idx].is_category) return;

    MenuNode& car = menu_items[global_idx];
    if (car.skin_variants.size() < 2) return;

    std::vector<int>::iterator current = std::find(
        car.skin_variants.begin(), car.skin_variants.end(), car.selected_skin
    );
    if (current == car.skin_variants.end()) return;

    int current_index = (int)(current - car.skin_variants.begin());
    int next_index = clamp(current_index + direction, 0, (int)car.skin_variants.size() - 1);
    car.selected_skin = car.skin_variants[next_index];
}

void draw_skin_arrow(int x, int y, const char* text, int direction, bool enabled)
{
    SDL_Rect arrow_rect = {gpx(x), gpx(y), gpx(40), gpx(36)};
    bool hovered = SDL_PointInRect(&mousepoint, &arrow_rect);
    Uint8 shade = enabled ? (hovered ? 100 : 65) : 35;
    SDL_FillRect(hud_surf, &arrow_rect, SDL_MapRGBA(hud_surf->format, shade, shade, shade, 230));

    Uint8 text_shade = enabled ? 255 : 130;
    SDL_Color arrow_color = {text_shade, text_shade, text_shade, 255};
    SDL_Surface* arrow_surface = TTF_RenderUTF8_Blended(font, text, arrow_color);
    if (arrow_surface) {
        SDL_Rect text_rect = {
            arrow_rect.x + (arrow_rect.w - arrow_surface->w) / 2,
            arrow_rect.y + (arrow_rect.h - arrow_surface->h) / 2,
            arrow_surface->w,
            arrow_surface->h
        };
        SDL_BlitSurface(arrow_surface, NULL, hud_surf, &text_rect);
        SDL_FreeSurface(arrow_surface);
    }

    if (hovered && clic) {
        clic = false;
        if (enabled) change_selected_skin(direction);
    }
}

// Pomocná funkce, která bezpečně vrátí ikonu na daném indexu
SDL_Surface* get_current_icon(int index) {
    int global_idx = get_current_menu_index(index);
    if (global_idx >= 0) {
        const MenuNode& item = menu_items[global_idx];
        if (!item.is_category) {
            for (size_t i = 0; i < item.skin_variants.size(); ++i) {
                if (item.skin_variants[i] == item.selected_skin &&
                    i < item.skin_icons.size() && item.skin_icons[i]) {
                    return item.skin_icons[i];
                }
            }
        }
        return item.icon;
    }
    return NULL;
}

bool display_car_choose_menu() {
    // Zjistíme počet dostupných položek v aktuálním zobrazení
    int total_available = (current_category_index == -1) 
        ? (int)current_root_items.size() 
        : (int)menu_items[current_category_index].sub_items.size();



    // Pozadí a Blur
    dest = {0, 0, gpx(800), gpx(600)};
    if (blur_time < BLUR_SPEED) {
        blur_time += 1.0f / fps;
    }
    SDL_SetSurfaceAlphaMod(icons[1], clamp((int)(blur_time * 255.0f), 0, 255));
    SDL_BlitScaled(icons[1], NULL, hud_surf, &dest);

    // Výpočet pozice pro animaci slidingu
    dest = { gpx(100 - menu_delta), gpx(75), gpx(600), gpx(450) };
    
    SDL_Surface* current_surf = get_current_icon(selected_car);
    SDL_Surface* prev_surf = get_current_icon(selected_car - 1);
    SDL_Surface* next_surf = get_current_icon(selected_car + 1);

    if (moving_menu == 1) {
        if (prev_surf) SDL_BlitScaled(prev_surf, NULL, hud_surf, &dest);
        dest = { gpx(900 - menu_delta), gpx(75), gpx(600), gpx(450) };
        if (current_surf) SDL_BlitScaled(current_surf, NULL, hud_surf, &dest);
        
        menu_delta += MENU_ANIMATION_SPEED / fps;
        if (menu_delta > 800) { menu_delta = 0; moving_menu = 0; }
    } 
    else if (moving_menu == -1) {
        if (next_surf) SDL_BlitScaled(next_surf, NULL, hud_surf, &dest);
        dest = { gpx(-700 - menu_delta), gpx(75), gpx(600), gpx(450) };
        if (current_surf) SDL_BlitScaled(current_surf, NULL, hud_surf, &dest);
        
        menu_delta -= MENU_ANIMATION_SPEED / fps;
        if (menu_delta < -800) { menu_delta = 0; moving_menu = 0; }
    } 
    else {
        // Kliknutí na ikonu
        if (SDL_PointInRect(&mousepoint, &dest) && current_surf) {
            SDL_SetSurfaceColorMod(current_surf, 200, 200, 200);
            if (clic) {
                clic = false;
                
                int global_idx = (current_category_index == -1) 
                    ? current_root_items[selected_car] 
                    : menu_items[current_category_index].sub_items[selected_car];
                
                if (menu_items[global_idx].is_category) {
                    // VSTUP DO KATEGORIE
                    current_category_index = global_idx;
                    selected_car = 0;
                    menu_delta = 0;
                } else {
                    // VÝBĚR AUTA -> Start hry
                    blur_time = 0.0f;
                    printf("Spouštím auto z cesty: %s\n", menu_items[global_idx].path.c_str());
                    start_lock = false;
                    return true;
                }
            }
        } else if (current_surf) {
            SDL_SetSurfaceColorMod(current_surf, 255, 255, 255);
        }
        if (current_surf) SDL_BlitScaled(current_surf, NULL, hud_surf, &dest);
    }

    // Šipka VPRAVO
    dest = { gpx(710), gpx(260), gpx(80), gpx(80) };
    if (SDL_PointInRect(&mousepoint, &dest)) {
        SDL_SetSurfaceColorMod(icons[3], 200, 200, 200);
        if (clic && selected_car < total_available - 1 && moving_menu == 0) {
            selected_car += 1;
            menu_delta = 0;
            moving_menu = 1;
            clic = false;
        }
    } else {
        SDL_SetSurfaceColorMod(icons[3], 255, 255, 255);
    }
    SDL_BlitScaled(icons[3], NULL, hud_surf, &dest);

    // Šipka VLEVO
    dest = { gpx(10), gpx(260), gpx(80), gpx(80) };
    if (SDL_PointInRect(&mousepoint, &dest)) {
        SDL_SetSurfaceColorMod(icons[4], 200, 200, 200);
        if (clic && selected_car > 0 && moving_menu == 0) {
            selected_car -= 1;
            menu_delta = 0;
            moving_menu = -1;
            clic = false;
        }
    } else {
        SDL_SetSurfaceColorMod(icons[4], 255, 255, 255);
    }
    SDL_BlitScaled(icons[4], NULL, hud_surf, &dest);

    int global_idx = get_current_menu_index(selected_car);
    if (global_idx >= 0 && !menu_items[global_idx].is_category &&
        menu_items[global_idx].skin_variants.size() > 1) {
        const MenuNode& car = menu_items[global_idx];
        std::vector<int>::const_iterator selected_skin = std::find(
            car.skin_variants.begin(), car.skin_variants.end(), car.selected_skin
        );
        char skin_text[64];
        int selected_index = (int)(selected_skin - car.skin_variants.begin());
        snprintf(skin_text, sizeof(skin_text), "Skin %d/%d",
            selected_index + 1,
            (int)car.skin_variants.size());
        SDL_Surface* skin_surface = TTF_RenderUTF8_Blended(
            font, skin_text, (SDL_Color){255, 255, 255, 255}
        );
        if (skin_surface) {
            SDL_Rect skin_dest = {gpx(350), gpx(535), gpx(150), gpx(30)};
            SDL_BlitScaled(skin_surface, NULL, hud_surf, &skin_dest);
            SDL_FreeSurface(skin_surface);
        }

        draw_skin_arrow(740, 350, "↑", 1, selected_index < (int)car.skin_variants.size() - 1);
        draw_skin_arrow(740, 392, "↓", -1, selected_index > 0);
    }

    // --- TLAČÍTKO ZPĚT ---
    if (current_category_index != -1) {
        if (display_button(gpx(10), gpx(10), gpx(60), gpx(40), "<")) {
            current_category_index = -1; 
            selected_car = 0;            
            menu_delta = 0;
            moving_menu = 0;
            clic = false;
            return false;
        }
    }

    return false;
}
bool display_map_choose_menu(){
	dest={0,0,gpx(800),gpx(600)};
	if (blur_time<BLUR_SPEED){
		blur_time+=1.0f/fps;
	}
	SDL_SetSurfaceAlphaMod(icons[1], clamp((int)(blur_time*255.0f),0,255));
	SDL_BlitScaled(icons[1], NULL, hud_surf, &dest);
	dest={ gpx(100-menu_delta), gpx(75), gpx(600), gpx(450) };
	if (moving_menu==1){
		SDL_BlitScaled(map_icons[selected_map-1], NULL, hud_surf, &dest);
		dest={gpx(900-menu_delta), gpx(75), gpx(600), gpx(450) };
		SDL_BlitScaled(map_icons[selected_map], NULL, hud_surf, &dest);
		menu_delta+=MENU_ANIMATION_SPEED/fps;
		if (menu_delta>800){menu_delta=0;moving_menu=0;}
	} else if (moving_menu==-1){
		SDL_BlitScaled(map_icons[selected_map+1], NULL, hud_surf, &dest);
		dest={gpx(-700-menu_delta), gpx(75), gpx(600), gpx(450) };
		SDL_BlitScaled(map_icons[selected_map], NULL, hud_surf, &dest);
		menu_delta-=MENU_ANIMATION_SPEED/fps;
		if (menu_delta<-800){menu_delta=0;moving_menu=0;}
	} else {
		if (SDL_PointInRect(&mousepoint, &dest)){
			SDL_SetSurfaceColorMod(map_icons[selected_map], 200, 200, 200);
			if (clic){
				blur_time=0.0f;
                printf("selected map: %d\n", selected_map);
                clic=false;
				return true;
			}
		} else {
			SDL_SetSurfaceColorMod(map_icons[selected_map], 255, 255, 255);
		}
		SDL_BlitScaled(map_icons[selected_map], NULL, hud_surf, &dest);
	}
	dest={gpx(710),gpx(260),gpx(80),gpx(80)};
	if (SDL_PointInRect(&mousepoint, &dest)){
		SDL_SetSurfaceColorMod(icons[3], 200, 200, 200);
		if (menu_type==2 && clic){
			selected_map+=1;
			menu_delta=0;
			moving_menu=1;
		}
	} else {
		SDL_SetSurfaceColorMod(icons[3], 255, 255, 255);
	}
	SDL_BlitScaled(icons[3], NULL, hud_surf,&dest);
	dest={gpx(10),gpx(260),gpx(80),gpx(80)};
	if (SDL_PointInRect(&mousepoint, &dest)){
		SDL_SetSurfaceColorMod(icons[4], 200, 200, 200);
		if (menu_type==2 && clic){
			selected_map-=1;
			menu_delta=0;
			moving_menu=-1;
		}
	} else {
		SDL_SetSurfaceColorMod(icons[4], 255, 255, 255);
	}
	SDL_BlitScaled(icons[4], NULL, hud_surf,&dest);
	return false;
}
bool display_intro_screen(){
	dest={0,0,gpx(800),gpx(600)};
	SDL_BlitScaled(icons[0], NULL, hud_surf, &dest);
	dest={gpx(250),gpx(300),gpx(300),gpx(150)};
	if (SDL_PointInRect(&mousepoint,&dest)){
		SDL_SetSurfaceColorMod(icons[2], 200, 200, 200);
		if (clic){
            change_menu(MENU_TYPE_MAP_SELECTION);
			return true;
		}
	} else {
		SDL_SetSurfaceColorMod(icons[2], 255, 255, 255);
	}
	SDL_BlitScaled(icons[2], NULL, hud_surf, &dest);
	
	// Settings button
	dest={gpx(650),gpx(500),gpx(100),gpx(80)};
	if (SDL_PointInRect(&mousepoint,&dest)){
		SDL_SetSurfaceColorMod(icons[5], 200, 200, 200);
		if (clic){
            change_menu(MENU_TYPE_SETTINGS);
			return true;
		}
	} else {
		SDL_SetSurfaceColorMod(icons[5], 255, 255, 255);
	}
	SDL_BlitScaled(icons[5], NULL, hud_surf, &dest);
    



SDL_Color barva = {0, 0, 0}; // Bílá barva (R, G, B)
SDL_Surface* textSurface = TTF_RenderUTF8_Blended(font, VERSION_TEXT, barva);


// Přenesení textu na obrazovku
SDL_Rect textPos = { gpx(5), gpx(570), gpx(130), gpx(25) }; // Pozice textu na HUDu (v pixelech)
SDL_BlitScaled(textSurface, NULL, hud_surf, &textPos);
SDL_FreeSurface(textSurface);


	return false;
}
#endif


inline void putPixel(SDL_Surface* surf, int x, int y, Uint32 color)
{
    if (x < 0 || y < 0 || x >= surf->w || y >= surf->h) return;
    Uint32* pixels = (Uint32*)surf->pixels;
    int pitch = surf->pitch / 4;
    pixels[y * pitch + x] = color;
}
Uint32 getProcessColor(SDL_PixelFormat* fmt, int i)
{
    // generuje různé barvy podle indexu
    Uint8 r = (i * 97) % 255;
    Uint8 g = (i * 57) % 255;
    Uint8 b = (i * 137) % 255;
    return SDL_MapRGB(fmt, r, g, b);
}


void drawProcessPie(int cx, int cy, int size,
                     uint64_t* times,
                     char names[][256],
                     int count,
                     TTF_Font* font)
{
    if (!hud_surf || !times || count <= 0) return;

    if (SDL_MUSTLOCK(hud_surf)) SDL_LockSurface(hud_surf);

    int radius = size / 2;

    // 🧠 spočítat celkový čas
    int total = 0;
    for (int i = 0; i < count; i++) total += times[i];
    if (total == 0) total = 1;

    // 🎯 kreslení koláče
    float angleStart = 0.0f;

    for (int i = 0; i < count; i++)
    {
        float fraction = (float)times[i] / total;
        float angleEnd = angleStart + fraction * 2.0f * PI;

        Uint32 color = getProcessColor(hud_surf->format, i);

        // vykreslit výseč
        for (int py = -radius; py <= radius; py++)
        {
            for (int px = -radius; px <= radius; px++)
            {
                float dist = sqrtf(px*px + py*py);
                if (dist > radius) continue;

                float ang = atan2f(py, px);
                if (ang < 0) ang += 2.0f * PI;

                if (ang >= angleStart && ang < angleEnd)
                    putPixel(hud_surf, cx + px, cy + py, color);
            }
        }

        angleStart = angleEnd;
    }

    if (SDL_MUSTLOCK(hud_surf)) SDL_UnlockSurface(hud_surf);

    // 🏷️ Kreslení popisků
    angleStart = 0.0f;
    for (int i = 0; i < count; i++)
    {
        float fraction = (float)times[i] / total;
        float angleMid = angleStart + (fraction * PI);

        int tx = cx + cosf(angleMid) * (radius * 0.6f);
        int ty = cy + sinf(angleMid) * (radius * 0.6f);

        SDL_Color white = {255,255,255,255};

        char label[128];
        sprintf(label, "%s", names[i]);

        SDL_Surface* text = TTF_RenderText_Blended(font, label, white);
        if (text && fraction>=0.1f)
        {
            SDL_Rect dst = { tx - text->w/2, ty - text->h/2, 0, 0 };
            SDL_BlitSurface(text, NULL, hud_surf, &dst);
            SDL_FreeSurface(text);
        }

        angleStart += fraction * 2.0f * PI;
    }
}
SDL_Surface* render_text_with_shadow_surface(TTF_Font* font, const char* text,
                                             SDL_Color textColor,
                                             SDL_Color shadowColor,
                                             int shadowOffset)
{
    // povrch pro hlavní text
    SDL_Surface* textSurface = TTF_RenderUTF8_Multiline(font, text, textColor);
    if (!textSurface) return nullptr;

    // povrch pro stín
    SDL_Surface* shadowSurface = TTF_RenderUTF8_Multiline(font, text, shadowColor);
    if (!shadowSurface) {
        SDL_FreeSurface(textSurface);
        return nullptr;
    }

    // vytvoříme nový povrch s dostatečnou velikostí pro stín
    int w = textSurface->w + shadowOffset;
    int h = textSurface->h + shadowOffset;

    SDL_Surface* outSurface = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (!outSurface) {
        SDL_FreeSurface(textSurface);
        SDL_FreeSurface(shadowSurface);
        return nullptr;
    }

    // vyplnit průhledností
    SDL_FillRect(outSurface, NULL, SDL_MapRGBA(outSurface->format, 0, 0, 0, 0));

    // překopírujeme stín
    SDL_Rect shadowRect = { shadowOffset, shadowOffset, shadowSurface->w, shadowSurface->h };
    SDL_BlitSurface(shadowSurface, NULL, outSurface, &shadowRect);

    // překopírujeme hlavní text
    SDL_Rect textRect = { 0, 0, textSurface->w, textSurface->h };
    SDL_BlitSurface(textSurface, NULL, outSurface, &textRect);

    // cleanup
    SDL_FreeSurface(textSurface);
    SDL_FreeSurface(shadowSurface);

    return outSurface;
}
int rend_text(int x, int y, int size, std::string text, SDL_Color color={255,255,255,255}, bool show=true){
    SDL_Surface* textSurf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    
    if (textSurf) {
        // Chceme, aby text byl nad barem a zachoval si svůj poměr stran
        float textAR = (float)textSurf->w / (float)textSurf->h;
        
        // Nastavíme fixní výšku textu (třeba 25px v gpx) a šířku dopočítáme
        SDL_Rect textDest;
        textDest.h = size;
        textDest.w = (int)(textDest.h * textAR);
        
        // Vycentrování textu horizontálně
        textDest.x = x;
        // Pozice kousek nad barem
        textDest.y = y;
        if (show){
            SDL_BlitScaled(textSurf, NULL, hud_surf, &textDest);
        }
        // DŮLEŽITÉ: Tady po sobě musíme uklidit "hovínka", jinak ti vyteče RAM!
        SDL_FreeSurface(textSurf);
        return textDest.w; // Vrátíme šířku textu, abychom mohli posunout další položku
    }
}
int itemy=0;
int setting_item_size=15;
int slider_size=200;
void display_check_box(int x, int y, bool& variable, std::string text){
    int box_border=2;
    rend_text(x+setting_item_size, y, setting_item_size, text);
    SDL_Rect boxRect = { x, y, setting_item_size, setting_item_size };
    SDL_Color boxColor = { 255, 255, 255, 255 };
    SDL_FillRect(hud_surf, &boxRect, SDL_MapRGBA(hud_surf->format, boxColor.r, boxColor.g, boxColor.b, boxColor.a));
    if (variable) {
        SDL_Rect checkRect = { x + box_border, y + box_border, setting_item_size - 2 * box_border, setting_item_size - 2 * box_border };
        SDL_Color checkColor = { 0, 255, 0, 255 };
        SDL_FillRect(hud_surf, &checkRect, SDL_MapRGBA(hud_surf->format, checkColor.r, checkColor.g, checkColor.b, checkColor.a));
    } else {
        SDL_Rect checkRect = { x + box_border, y + box_border, setting_item_size - 2 * box_border, setting_item_size - 2 * box_border };
        SDL_Color checkColor = { 255, 0, 0, 255 };
        SDL_FillRect(hud_surf, &checkRect, SDL_MapRGBA(hud_surf->format, checkColor.r, checkColor.g, checkColor.b, checkColor.a));
    }
    if (SDL_PointInRect(&mousepoint, &boxRect)){
        SDL_SetSurfaceColorMod(hud_surf, 200, 200, 200);
        if (clic){
            variable = !variable;
        }
    }
    itemy+=setting_item_size;
}
// --- NASTAVENÍ ROZMĚRŮ (Tady si to laď) ---
int slider_w = 200;      // Celková šířka lišty
int slider_h = 16;       // Výška ovládací zóny (hitboxu)
int bar_h = 6;           // Tloušťka té vodorovné čáry
int mark_h = 12;         // Výška těch svislých čárek
int knob_w = 8;          // Šířka jezdce
int knob_h = 20;         // Výška jezdce
int padding_x = 15;      // Mezera mezi textem a sliderem
// ------------------------------------------
void display_slider_int(int x, int y, int& variable, int min, int max, std::string text, float exp = 1.0f) {
    // --- NASTAVENÍ ROZMĚRŮ ---
    int slider_w = 200;
    int bar_h = 6;
    int mark_h = 12;
    int knob_w = 8;
    int knob_h = 20;
    int padding_x = 15;

    // 1. Texty a zjištění fixní šířky podle 'max'
    rend_text(x, y, setting_item_size, text + ": " + std::to_string(variable));
    int text_width = rend_text(x, y, setting_item_size, text + ": " + std::to_string(max), {255,255,255,255}, false);
    
    int sliderX = x + text_width + padding_x;
    int sliderY = y + (setting_item_size / 2) - (bar_h / 2);
    SDL_Rect clickRect = { sliderX, y, slider_w, setting_item_size };
    
    // 2. Pozadí lišty
    SDL_Rect barRect = { sliderX, sliderY, slider_w, bar_h };
    SDL_FillRect(hud_surf, &barRect, SDL_MapRGBA(hud_surf->format, 80, 80, 80, 255));
    
    // 3. Vykreslení čárek
    int range = max - min;
    if (range > 0) {
        if (range <= 20) {
            // MALÝ ROZSAH: Vykreslíme čárku pro každou celočíselnou hodnotu
            for (int i = 0; i <= range; i++) {
                // Musíme značku posunout podle exponenciály, aby seděla k logice pohybu!
                float pct = (float)i / (float)range;
                float display_pct = powf(pct, 1.0f / exp); // Inverze exp
                
                int markX = sliderX + (int)(display_pct * slider_w);
                int markY = y + (setting_item_size / 2) - (mark_h / 2);
                SDL_Rect markRect = { markX, markY, 1, mark_h };
                SDL_FillRect(hud_surf, &markRect, SDL_MapRGBA(hud_surf->format, 150, 150, 150, 255));
            }
        } else {
            // VELKÝ ROZSAH: Vykreslíme jen 5 fixních orientačních bodů (0%, 25%, 50%, 75%, 100%)
            for (int i = 0; i <= 1; i++) {
                int markX = sliderX + (i * slider_w / 4);
                int markY = y + (setting_item_size / 2) - (mark_h / 2);
                SDL_Rect markRect = { markX, markY, 1, mark_h };
                SDL_FillRect(hud_surf, &markRect, SDL_MapRGBA(hud_surf->format, 150, 150, 150, 255));
            }
        }
    }

    // 4. Logika ovládání s FLOAT EXPONENCIÁLOU
    if (SDL_PointInRect(&mousepoint, &clickRect)) {
        if (prk) { // Doporučuju prk pro plynulost i u intů
            float pct = (float)(mousepoint.x - sliderX) / (float)slider_w;
            if (pct < 0) pct = 0;
            if (pct > 1) pct = 1;
            
            // Exponenciální přepočet
            float adjusted_pct = powf(pct, exp);
            
            // Výpočet výsledného intu s korektním zaokrouhlením
            variable = min + (int)(adjusted_pct * (float)range + 0.5f);
            
            if (variable < min) variable = min;
            if (variable > max) variable = max;
        }
    }

    // 5. Jezdec (Zpětný výpočet pozice)
    float val_pct = (range > 0) ? (float)(variable - min) / (float)range : 0;
    float display_pct = powf(val_pct, 1.0f / exp); // Inverzní k pow(pct, exp)

    int knobX = sliderX + (int)(display_pct * (float)slider_w);
    int knobY = y + (setting_item_size / 2) - (knob_h / 2);
    SDL_Rect knobRect = { knobX - (knob_w / 2), knobY, knob_w, knob_h };
    
    if (SDL_PointInRect(&mousepoint, &clickRect)) {
        SDL_FillRect(hud_surf, &knobRect, SDL_MapRGBA(hud_surf->format, 100, 255, 100, 255));
    } else {
        SDL_FillRect(hud_surf, &knobRect, SDL_MapRGBA(hud_surf->format, 0, 200, 0, 255));
    }

    itemy += setting_item_size + 5;
}
void display_slider_float(int x, int y, float& variable, float min, float max, std::string text, float exp = 1.0f) {
    // --- NASTAVENÍ ROZMĚRŮ ---
    int slider_w = 200;      
    int bar_h = 6;           
    int mark_h = 12;         
    int knob_w = 8;          
    int knob_h = 20;         
    int padding_x = 15;      
    // -------------------------

    // 1. Texty a stabilní šířka (pomocí tvého triku s 'max' a 'show=false')
    std::stringstream ss;
    ss << text << ": " << std::fixed << std::setprecision(2) << variable;
    rend_text(x, y, setting_item_size, ss.str());
    
    std::stringstream ss2;
    ss2 << text << ": " << std::fixed << std::setprecision(2) << max;
    int text_width = rend_text(x, y, setting_item_size, ss2.str(), {255,255,255,255}, false);

    int sliderX = x + text_width + padding_x;
    int sliderY = y + (setting_item_size / 2) - (bar_h / 2);
    SDL_Rect clickRect = { sliderX, y, slider_w, setting_item_size };
    
    // 2. Pozadí lišty
    SDL_Rect barRect = { sliderX, sliderY, slider_w, bar_h };
    SDL_FillRect(hud_surf, &barRect, SDL_MapRGBA(hud_surf->format, 80, 80, 80, 255));
    // 3. carky
    float range = max - min;
    if (range > 0) {
        if (range <= 20) {
            // MALÝ ROZSAH: Vykreslíme čárku pro každou celočíselnou hodnotu
            for (int i = 0; i <= range; i++) {
                // Musíme značku posunout podle exponenciály, aby seděla k logice pohybu!
                float pct = (float)i / (float)range;
                float display_pct = powf(pct, 1.0f / exp); // Inverze exp
                
                int markX = sliderX + (int)(display_pct * slider_w);
                int markY = y + (setting_item_size / 2) - (mark_h / 2);
                SDL_Rect markRect = { markX, markY, 1, mark_h };
                SDL_FillRect(hud_surf, &markRect, SDL_MapRGBA(hud_surf->format, 150, 150, 150, 255));
            }
        } else {
            // VELKÝ ROZSAH: Vykreslíme jen 5 fixních orientačních bodů (0%, 25%, 50%, 75%, 100%)
            for (int i = 0; i <= 1; i++) {
                int markX = sliderX + (i * slider_w / 4);
                int markY = y + (setting_item_size / 2) - (mark_h / 2);
                SDL_Rect markRect = { markX, markY, 1, mark_h };
                SDL_FillRect(hud_surf, &markRect, SDL_MapRGBA(hud_surf->format, 150, 150, 150, 255));
            }
        }
    }

    // 4. Logika ovládání s EXPONENCIÁLOU
    if (SDL_PointInRect(&mousepoint, &clickRect)) {
        if (prk) { 
            // Lineární procento (kde je myš)
            float pct = (float)(mousepoint.x - sliderX) / (float)slider_w;
            if (pct < 0) pct = 0;
            if (pct > 1) pct = 1;
            
            // Aplikace exponenciály
            // Pokud exp = 1.0, nic se nezmění (lineární)
            // Pokud exp = 2.0, pct se umocní (na začátku slideru jsou malé změny)
            float adjusted_pct = powf(pct, exp);
            
            variable = min + adjusted_pct * (max - min);
        }
    }

    // 5. Výpočet pozice jezdce (musíme jít opačným směrem – z hodnoty na pixely)
    float val_pct = (variable - min) / range;
    if (val_pct < 0) val_pct = 0;
    
    // Zpětná transformace pro zobrazení (odmocnina)
    // pct = val_pct^(1/exp)
    float display_pct = powf(val_pct, 1.0f / exp);
    
    int knobX = sliderX + (int)(display_pct * (float)slider_w);
    int knobY = y + (setting_item_size / 2) - (knob_h / 2);
    SDL_Rect knobRect = { knobX - (knob_w / 2), knobY, knob_w, knob_h };
    
    // Vykreslení jezdce
    if (SDL_PointInRect(&mousepoint, &clickRect)) {
        SDL_FillRect(hud_surf, &knobRect, SDL_MapRGBA(hud_surf->format, 100, 255, 100, 255));
    } else {
        SDL_FillRect(hud_surf, &knobRect, SDL_MapRGBA(hud_surf->format, 0, 200, 0, 255));
    }

    itemy += setting_item_size + 5; 
}
void display_settings(){
    dest={gpx(0),gpx(0),gpx(800),gpx(600)};
    SDL_BlitScaled(icons[0], NULL, hud_surf, &dest);
	if (blur_time<BLUR_SPEED){
		blur_time+=1.0f/fps;
	}
	SDL_SetSurfaceAlphaMod(icons[1], clamp((int)(blur_time*255.0f),0,255));
	SDL_BlitScaled(icons[1], NULL, hud_surf, &dest);
    itemy=100;
    int itemx=10;
    // --- LEVÝ SLOUPEC ---
    display_check_box(itemx, itemy, t_vsync, "Vsync");
    display_check_box(itemx, itemy, t_shadows, "Shadows");
    display_check_box(itemx, itemy, t_antiastropic_filtering, "Antiastropic filtering");
    display_check_box(itemx, itemy, t_fullscreen, "Fullscreen");
    display_check_box(itemx, itemy, t_highdpi, "High DPI");
    display_slider_int(itemx, itemy, t_shader_level, 0, 2, "Shader level");
    // display_slider_int(itemx, itemy, t_renderer, 0, 1, "Renderer");
    display_slider_int(itemx, itemy, t_tex_pres, 1, 20, "Texture precision");
    display_slider_int(itemx, itemy, t_hud_render_interval, 1, 1000, "HUD render interval");
    display_slider_int(itemx, itemy, t_STARTPAUSELENGTH, 5, 60, "Start pause length");
    display_slider_int(itemx, itemy, t_TREE_QUALITY_DISTANCE, 10, 100, "Tree quality distance");
    display_slider_int(itemx, itemy, t_WIDTH, 640, 3840, "Screen width");
    display_slider_int(itemx, itemy, t_HEIGHT, 480, 2160, "Screen height");
    display_slider_int(itemx, itemy, t_MAP_SIZE, 5000, 100000, "Map size");
    display_slider_int(itemx, itemy, t_HUD_WIDTH, 400, 3200, "HUD width");
    display_slider_int(itemx, itemy, t_HUD_HEIGHT, 300, 2400, "HUD height");
    itemy+=100;
    display_slider_int(itemx, itemy, t_collision_skip_rate, 1, 20, "Collision skip rate (frames)");
    // display_slider_float(itemx, itemy, t_RAD_DEG, 1.0f, 100.0f, "RAD_DEG");
    // display_slider_float(itemx, itemy, t_PI, 1.0f, 3.1415926535f, "Pi");
    display_slider_float(itemx, itemy, t_SIMULATION_FREQ, 10.0f, 30000.0f, "Sim Frequency (Hz)", 2.0f);
    display_slider_float(itemx, itemy, t_shift_interval, 50.0f, 5000.0f, "Shift Interval (M)");

    // --- PRAVÝ SLOUPEC ---
    itemx = 405;
    itemy = 100;
    display_slider_float(itemx, itemy, t_render_distance, 1.0f, 100000.0f, "Render Distance (M)", 2.0f);
    display_slider_float(itemx, itemy, t_slomo_slowness, 1.5f, 100.0f, "Slomo Factor", 1.5f);
    display_slider_float(itemx, itemy, t_light_ambient, 0.0f, 1.0f, "Ambient Light");
    display_slider_float(itemx, itemy, t_zoom_fov, 0.1f, 120.0f, "Zoom FOV");
    display_slider_float(itemx, itemy, t_shadow_range, 1.0f, 100000.0f, "Shadow Range", 2.0f);
    display_slider_float(itemx, itemy, t_shadow_jump, 1.0f, 1000.0f, "Shadow map jump (M)", 1.5f);
    display_slider_float(itemx, itemy, t_exposure_multiplyer, 0.1f, 20.0f, "Exposure", 1.5f);
    display_slider_int(itemx, itemy, t_SHADOW_RESOLUTION, 64, 32768, "Shadowmap Resolution", 1.5f);

    // --- TLAČÍTKO ---
    if (display_button(200, HUD_HEIGHT - 50, 80, 30, "Pouzit")) {
        vsync = t_vsync;
        shadows = t_shadows;
        antiastropic_filtering = t_antiastropic_filtering;
        fullscreen = t_fullscreen;
        highdpi = t_highdpi;
        shader_level = t_shader_level;
        renderer = t_renderer;
        tex_pres = t_tex_pres;
        hud_render_interval = t_hud_render_interval;
        STARTPAUSELENGTH = t_STARTPAUSELENGTH;
        TREE_QUALITY_DISTANCE = t_TREE_QUALITY_DISTANCE;
        WIDTH = t_WIDTH;
        HEIGHT = t_HEIGHT;
        MAP_SIZE = t_MAP_SIZE;
        HUD_WIDTH = t_HUD_WIDTH;
        HUD_HEIGHT = t_HUD_HEIGHT;
        collision_skip_rate = t_collision_skip_rate;
        SHADOW_RESOLUTION = t_SHADOW_RESOLUTION;
        RAD_DEG = t_RAD_DEG;
        PI = t_PI;
        SIMULATION_FREQ = t_SIMULATION_FREQ;
        shift_interval = t_shift_interval;
        retina_scale = t_retina_scale;
        min_fps = t_min_fps;
        render_distance = t_render_distance;
        slomo_slowness = t_slomo_slowness;
        light_ambient = t_light_ambient;
        zoom_fov = t_zoom_fov;
        shadow_range = t_shadow_range;
        shadow_jump = t_shadow_jump;
        exposure_multiplyer = t_exposure_multiplyer;
        
        setup_renderer(WIDTH, HEIGHT);
        calculate_dt_over_mass();
    }

    if (display_button(20, HUD_HEIGHT-50, 80, 30, "Ulozit")){
        save_settings();
    }
    if (display_button(110, HUD_HEIGHT-50, 80, 30, "Reset")){
        reset_settings();
    }
    if (display_button(20, 20, 80, 30, "<")){
        menu_go_back();
    }


}
void display_pause_menu(){
    rend_text(300, 50, 50, "Game menu", {255,255,255,255});
    if (display_button(100, 300, 250, 80, "Resume")){
        last_menu_type=MENU_TYPE_NONE;
        menu_type=MENU_TYPE_NONE;
    }
    if (display_button(100, 400, 250, 80, "Settings")){
        change_menu(MENU_TYPE_SETTINGS);
    }
    if (display_button(450, 400, 250, 80, "Quit")){
        quit(0);
    }
    if (display_button(450, 200, 250, 80, "Add vehicle")){
        if (menu_type==3){
			menu_type=0;
		} else {
			menu_type=3;
			blur_time=0.0f;
			permission_to_add_car=true;
		}
    }
    if (display_button(100, 200, 250, 80, "Change vehicle")){
        if (menu_type==3){
			menu_type=0;
		} else {
			menu_type=3;
			blur_time=0.0f;
		}
    }
    if (display_button(450, 300, 250, 80, "Change map")){
        if (menu_type==MENU_TYPE_MAP_SELECTION){
			menu_type=0;
		} else {
			menu_type=MENU_TYPE_MAP_SELECTION;
			blur_time=0.0f;
		}
    }
    if (display_button(450, 500, 250, 80, "More...")){
        show_more_menu=!show_more_menu;
    }
    if (cars.size()>1){
        if (display_button(100,500,250,80,"Delete this vehicle")){
            cars.erase(cars.begin() + driving_car);
            if (driving_car>=cars.size()){
                driving_car--;
            }
        }
    }

}
bool render_hud(){
    log("rendering hud");
    if (menu_type==0){
        hud_render_interval=default_hud_render_interval;
    } else {
        hud_render_interval=5;
    }
    if ((SDL_GetTicks64()-last_hud_render_time>=hud_render_interval) || force_hud_render){
        last_hud_render_time=SDL_GetTicks64();
        bool ret=false;
        // Vymaže plochu na černou barvu (0, 0, 0)
        SDL_FillRect(hud_surf, NULL, SDL_MapRGBA(hud_surf->format, 0, 0, 0,0));
        if (show_minimap){
            draw_minimap_surf();
            draw_minimap_to_hud(600,0);
        }
        if (hud_stuff_render_mode==2){
            find_closest_roadpoint();
            snprintf(
                hud_text,
                sizeof(hud_text),
                "Vrakodes 1.0\nRenderer: %s, %s\nOpenGL version: %s\n \nFPS: %.1f\nChecked boxes: %d\nStep dt: %f\nActive cars: %d\nDriving car: %d\nJoints count: %d\nPoints count: %d\nDebug mode: %d\nChunks loaded: %d, Max: %d\nClosest roadpoint index: %d, dist %f\nPos: %.2f, %.2f, %.2f\nCar pos: %.2f, %.2f, %.2f\nRot: %.2f, %.2f\nEngine f: %.1f\n \nSpeed: %.1fKM/H\nMach: %.4f\nDamage: %.4f\nTime: %.2f\n \n%s",
                info_vkdr,
                info_renderer,
                info_glversion,
                fps,
                checked_collision_boxes,
                step_dt,
                cars.size(),
                driving_car,
                cars[driving_car].joints_count,
                cars[driving_car].points_count,
                debug.mode,
                chunks_loaded,
                max_chunks_loaded,
                closest_roadpoint,
                closest_roadpoint_dist,
                x_pos,
                y_pos,
                z_pos,
                carb.cars[carb.render_idx][driving_car].pos_x,
                carb.cars[carb.render_idx][driving_car].pos_y,
                carb.cars[carb.render_idx][driving_car].pos_z,
                x_rot,
                y_rot,
                player_input.engine_force.load(),
                carb.cars[carb.render_idx][driving_car].velocity,
                carb.cars[carb.render_idx][driving_car].velocity/1200.0f,
                carb.cars[carb.render_idx][driving_car].breaking_score,
                game_time,
                warning_text
            );
            wrap_text(hud_text,30);

            // textSurface =
            //     TTF_RenderUTF8_Multiline(font, text,
            //         (SDL_Color){255,0,0,255});
            textSurface=render_text_with_shadow_surface(font,hud_text,(SDL_Color){0,0,0,255}, (SDL_Color){255,255,255,255}, 4);
            if (!textSurface) {
                printf("TTF error: %s\n", TTF_GetError());
            }
            if (textSurface) {
                SDL_Rect textPos = { gpx(5), gpx(5), gpx(300), gpx(500) }; // Pozice textu na HUDu (v pixelech)
                SDL_BlitScaled(textSurface, NULL, hud_surf, &textPos);
            }
            SDL_FreeSurface(textSurface);
            drawProcessPie(70,550,100,process_times,process_names,PROCESS_COUNT,font1);
            // drawProcessPie(190,550,100,render_process_times,render_process_names,RENDER_PROCESS_COUNT,font1);
        }
        if (menu_type==3){
            if (title){
                dest={gpx(0),gpx(0),gpx(800),gpx(600)};
                SDL_BlitScaled(icons[0], NULL, hud_surf, &dest);
            }
            if (display_car_choose_menu()){
                ret=true;
                last_menu_type=MENU_TYPE_NONE;
                menu_type=MENU_TYPE_NONE;
                title=false;
                shall_load_car=true;
                if (map_to_be_generated){
                    map_to_be_generated=false;
                    generate_map=true;
                }
            }
        } else if (menu_type==2){
            if (title){
                dest={gpx(0),gpx(0),gpx(800),gpx(600)};
                SDL_BlitScaled(icons[0], NULL, hud_surf, &dest);
            }
            if (display_map_choose_menu()){
                ret=true;
                change_menu(MENU_TYPE_CAR_SELECTION);
                title=false;
                map_to_be_generated=true;
            }
        } else if (menu_type==1){
            display_intro_screen();
        } else if (menu_type==MENU_TYPE_SETTINGS){
            display_settings();
        } else if (menu_type==MENU_TYPE_PAUSE){
            display_pause_menu();
        }
        // rend_text(10, 10, 20, std::to_string(menu_type), {255,255,255,255});
        if (paused && menu_type==MENU_TYPE_NONE){
            SDL_Surface* texturface=render_text_with_shadow_surface(font, "PAUSED", {255,255,255,255}, {0,0,0,255}, 2);
            if (texturface) {
                SDL_Rect textPos = { gpx(680), gpx(10), gpx(100), gpx(30) }; // Pozice textu na HUDu (v pixelech)
                SDL_BlitScaled(texturface, NULL, hud_surf, &textPos);
            }
            SDL_FreeSurface(texturface);
        }
        if ((SDL_GetTicks64() - cam_change_time < CAM_CHANGE_TEXT_TIME) && menu_type==MENU_TYPE_NONE){
            std::string cam_text;
            switch (in_car_mode){
                case 0:
                    cam_text="Free camera";
                    break;
                case 1:
                    cam_text="3rd person view";
                    break;
                case 2:
                    cam_text="1st person view";
            }
            SDL_Surface* texturface=render_text_with_shadow_surface(font, cam_text.c_str(), {255,255,255,255}, {0,0,0,255}, 2);
            if (texturface) {
                SDL_Rect textPos = { gpx(630), gpx(40), gpx(150), gpx(30) }; // Pozice textu na HUDu (v pixelech)
                SDL_BlitScaled(texturface, NULL, hud_surf, &textPos);
            }
            SDL_FreeSurface(texturface);
        }
        if (hud_stuff_render_mode!=0 && menu_type==MENU_TYPE_NONE){
            std::string text=std::to_string((int)(carb.cars[carb.render_idx][driving_car].velocity))+" km/h";
            SDL_Surface* texturface=render_text_with_shadow_surface(font, text.c_str(), {255,255,255,255}, {0,0,0,255}, 2);
            if (texturface) {
                SDL_Rect textPos = { gpx(350), gpx(560), gpx(100), gpx(30) }; // Pozice textu na HUDu (v pixelech)
                SDL_BlitScaled(texturface, NULL, hud_surf, &textPos);
            }
            SDL_FreeSurface(texturface);
        }
        if (!paused && menu_type==MENU_TYPE_NONE && carb.nestiham_factor.load()<0.95f){
            std::string text="Simulation isnt able to run in real-time, running at "+std::to_string((int)(carb.nestiham_factor.load()*100.0f))+"%.";
            SDL_Surface* texturface=render_text_with_shadow_surface(font, text.c_str(), {255,255,255,255}, {0,0,0,255}, 2);
            if (texturface) {
                SDL_Rect textPos = { gpx(10), gpx(530), gpx(400), gpx(30) }; // Pozice textu na HUDu (v pixelech)
                SDL_BlitScaled(texturface, NULL, hud_surf, &textPos);
            }
            SDL_FreeSurface(texturface);
        }
        // display_check_box(10, 10, clic, "clic"); // for debug
        clic=false;
        force_hud_render=false;
        log("render hud done");
        return ret;
    }
    force_hud_render=false;
    log("render hud done");
    return false;
}








































void apply_map_changes(){
    clear_chunks(false);
    static_plan.clear();
    check_static_objects_update(static_plan);
    apply_map_from_editor();
    init_collision_boxes();
}

// Stav editoru (editor_tree_dirty je v global_vars.hpp)
static bool editor_world_dirty = false;
#include <map>

struct TreeItem {
    int idx;
    std::string label;
};

struct FolderNode {
    std::map<std::string, FolderNode> children; // složky seřazené abecedně
    std::vector<TreeItem> items;                // objekty přímo v této složce
};

struct SavedGroupObjPos {
    int idx;
    Vec3 pos;
    decltype(editorObject::start) start;
    decltype(editorObject::end) end;
    decltype(editorObject::slope_y) slope_y;
};

static FolderNode object_tree_root;
static int selected_idx = -1;
static std::string selected_group_path;
static char editor_filter[64] = "";

static bool group_dragging = false;
static Vec3 group_drag_start_avg = { 0.0f, 0.0f, 0.0f };
static Vec3 group_drag_cur_pos = { 0.0f, 0.0f, 0.0f };
static std::vector<SavedGroupObjPos> group_drag_saved;

static bool open_add_obj_popup = false;
static int add_popup_step = 0; // 0 = výběr type, 1 = zadání hodnot
static editorObject add_draft = {};

// Rozdělí "fjdk/a/mlem" na {"fjdk", "a", "mlem"} (ignoruje prázdné části a "\")
static std::vector<std::string> split_name_path(const std::string& raw) {
    std::vector<std::string> parts;
    std::string current;
    for (char ch : raw) {
        if (ch == '/' || ch == '\\') {
            if (!current.empty()) {
                parts.push_back(current);
                current.clear();
            }
        } else {
            current += ch;
        }
    }
    if (!current.empty()) {
        parts.push_back(current);
    }
    return parts;
}

static void rebuild_objects_tree(FolderNode& root) {
    root = FolderNode{};
    for (int i = 0; i < static_cast<int>(editorObjects.size()); ++i) {
        const auto& eo = editorObjects[i];
        std::vector<std::string> parts = split_name_path(eo.name);

        if (parts.empty()) {
            // Prázdné name -> kořenová úroveň se záložním názvem
            root.items.push_back({ i, eo.type + " #" + std::to_string(i) });
            continue;
        }

        FolderNode* node = &root;
        // Všechny části kromě poslední vytvoří/otevřou složky (groupy)
        for (size_t p = 0; p + 1 < parts.size(); ++p) {
            node = &node->children[parts[p]];
        }
        node->items.push_back({ i, parts.back() });
    }
}
static Vec3 get_editor_object_pos(const editorObject& eo) {
    if (eo.type == "tree_rect" || eo.type == "bush_rect") {
        return {
            0.5f * static_cast<float>(eo.start.x + eo.end.x),
            eo.pos.y,
            0.5f * static_cast<float>(eo.start.y + eo.end.y)
        };
    }
    if (eo.type == "slope") {
        return { eo.pos.x, static_cast<float>(eo.slope_y.x), eo.pos.z };
    }
    return eo.pos;
}

static void apply_delta_from_base(editorObject& eo, const SavedGroupObjPos& base, const Vec3& delta) {
    if (eo.type == "tree_rect" || eo.type == "bush_rect") {
        int idx = static_cast<int>(roundf(delta.x));
        int idz = static_cast<int>(roundf(delta.z));
        eo.start.x = base.start.x + idx;
        eo.end.x   = base.end.x   + idx;
        eo.start.y = base.start.y + idz;
        eo.end.y   = base.end.y   + idz;
        eo.pos.y   = base.pos.y   + delta.y;
    } else if (eo.type == "slope") {
        int idx = static_cast<int>(roundf(delta.x));
        int idy = static_cast<int>(roundf(delta.y));
        int idz = static_cast<int>(roundf(delta.z));
        eo.pos.x     = base.pos.x + static_cast<float>(idx);
        eo.pos.z     = base.pos.z + static_cast<float>(idz);
        eo.slope_y.x = base.slope_y.x + idy;
        eo.slope_y.y = base.slope_y.y + idy;
        eo.pos.y     = static_cast<float>(eo.slope_y.x);
    } else {
        eo.pos.x = base.pos.x + delta.x;
        eo.pos.y = base.pos.y + delta.y;
        eo.pos.z = base.pos.z + delta.z;
    }
}

static void move_group_objects_by_delta(const std::vector<int>& indices, const Vec3& delta) {
    for (int idx : indices) {
        if (idx < 0 || idx >= static_cast<int>(editorObjects.size())) continue;
        editorObject& eo = editorObjects[idx];
        SavedGroupObjPos base = { idx, eo.pos, eo.start, eo.end, eo.slope_y };
        apply_delta_from_base(eo, base, delta);
    }
}

static const FolderNode* find_folder_node(const FolderNode& root, const std::string& path) {
    std::vector<std::string> parts = split_name_path(path);
    if (parts.empty()) return nullptr;
    const FolderNode* node = &root;
    for (const auto& part : parts) {
        auto it = node->children.find(part);
        if (it == node->children.end()) return nullptr;
        node = &it->second;
    }
    return node;
}

static void collect_folder_object_indices(const FolderNode& node, std::vector<int>& out) {
    for (const auto& item : node.items) {
        out.push_back(item.idx);
    }
    for (const auto& kv : node.children) {
        collect_folder_object_indices(kv.second, out);
    }
}

static Vec3 compute_group_average_pos(const std::vector<int>& indices) {
    Vec3 sum = { 0.0f, 0.0f, 0.0f };
    int count = 0;
    for (int idx : indices) {
        if (idx < 0 || idx >= static_cast<int>(editorObjects.size())) continue;
        Vec3 p = get_editor_object_pos(editorObjects[idx]);
        sum.x += p.x;
        sum.y += p.y;
        sum.z += p.z;
        count++;
    }
    if (count > 0) {
        float inv = 1.0f / static_cast<float>(count);
        sum.x *= inv;
        sum.y *= inv;
        sum.z *= inv;
    }
    return sum;
}

static void reset_group_drag() {
    group_dragging = false;
    group_drag_saved.clear();
}
void get_editor_selected_indices(std::vector<int>& out) {
    out.clear();
    if (!editor_mode) return;

    if (!selected_group_path.empty()) {
        if (editor_tree_dirty) {
            rebuild_objects_tree(object_tree_root);
            editor_tree_dirty = false;
        }
        const FolderNode* group_node = find_folder_node(object_tree_root, selected_group_path);
        if (group_node) {
            collect_folder_object_indices(*group_node, out);
        }
    } else if (selected_idx >= 0 && selected_idx < static_cast<int>(editorObjects.size())) {
        out.push_back(selected_idx);
    }
}
static void draw_folder_node(
    const FolderNode& node,
    const std::string& parent_path,
    int& current_idx,
    std::string& current_group
) {
    for (const auto& kv : node.children) {
        const std::string full_path = parent_path.empty()
            ? kv.first
            : (parent_path + "/" + kv.first);

        ImGuiTreeNodeFlags flags =
            ImGuiTreeNodeFlags_OpenOnArrow |
            ImGuiTreeNodeFlags_OpenOnDoubleClick |
            ImGuiTreeNodeFlags_SpanAvailWidth;
        if (full_path == current_group) {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        bool open = ImGui::TreeNodeEx(kv.first.c_str(), flags);
        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
            current_group = full_path;
            current_idx = -1;
            reset_group_drag();
        }
        if (open) {
            draw_folder_node(kv.second, full_path, current_idx, current_group);
            ImGui::TreePop();
        }
    }

    for (const auto& item : node.items) {
        ImGui::PushID(item.idx);
        if (ImGui::Selectable(item.label.c_str(), item.idx == current_idx)) {
            current_idx = item.idx;
            current_group.clear();
            reset_group_drag();
        }
        ImGui::PopID();
    }
}
static void draw_folder_node(const FolderNode& node, int& current_idx) {
    for (const auto& kv : node.children) {
        if (ImGui::TreeNode(kv.first.c_str())) {
            draw_folder_node(kv.second, current_idx);
            ImGui::TreePop();
        }
    }

    for (const auto& item : node.items) {
        ImGui::PushID(item.idx);
        if (ImGui::Selectable(item.label.c_str(), item.idx == current_idx)) {
            current_idx = item.idx;
        }
        ImGui::PopID();
    }
}

// Výchozí hodnoty pro nově přidaný objekt podle typu
static editorObject make_default_object(const std::string& type) {
    editorObject eo = {};
    eo.type = type;
    eo.size = { 1.0f, 1.0f, 1.0f };
    eo.friction = 0.5f;
    eo.cast_shadow = true;

    if (type == "tree_rect" || type == "bush_rect") {
        eo.count = 10;
        eo.start = { 0, 0 };
        eo.end = { 10, 10 };
    } else if (type == "ramp") {
        eo.size = { 5.0f, 1.0f, 2.0f };
        eo.segments = 5;
        eo.angle = 30.0f;
    } else if (type == "loop") {
        eo.segments = 30;
        eo.width = 10.0f;
        eo.thickness = 2.0f;
        eo.length = 3.0f;
        eo.friction = 0.7f;
    } else if (type == "slope") {
        eo.size = { 10.0f, 0.0f, 10.0f };
        eo.slope_y = { 0, 10 };
    } else if (type == "model") {
        eo.model_id = 0;
        eo.pos = { 0.0f, 0.0f, 0.0f };
        eo.rot = { 0.0f, 0.0f, 0.0f };
        eo.obbs={};
    }
    return eo;
}

// Vykreslí pole pro Name + parametry podle eo.type (použije se v inspectoru i v + okně)
static bool draw_object_fields(editorObject& eo, bool* name_committed = nullptr) {
    bool changed = false;

    char name_buf[256];
    std::strncpy(name_buf, eo.name.c_str(), sizeof(name_buf) - 1);
    name_buf[sizeof(name_buf) - 1] = '\0';
    if (ImGui::InputText("Name", name_buf, sizeof(name_buf))) {
        eo.name = name_buf;
    }
    if (name_committed && ImGui::IsItemDeactivatedAfterEdit()) {
        *name_committed = true;
    }

    ImGui::Separator();

    if (eo.type == "cube") {
        changed |= ImGui::DragFloat3("Pos", &eo.pos.x, 0.1f);
        changed |= ImGui::DragFloat3("Size", &eo.size.x, 0.1f, 0.01f, 1000.0f);
        changed |= ImGui::DragFloat3("Rot", &eo.rot.x, 0.5f);
        changed |= ImGui::InputInt("Texture", &eo.texture);
        changed |= ImGui::SliderFloat("Friction", &eo.friction, 0.0f, 2.0f);
        changed |= ImGui::Checkbox("Cast shadow", &eo.cast_shadow);

    } else if (eo.type == "tree_rect" || eo.type == "bush_rect") {
        changed |= ImGui::DragInt("Count", &eo.count, 1.0f, 1, 5000);
        changed |= ImGui::DragInt2("Start [X, Z]", &eo.start.x);
        changed |= ImGui::DragInt2("End [X, Z]", &eo.end.x);

    } else if (eo.type == "klady") {
        changed |= ImGui::DragFloat3("Pos", &eo.pos.x, 0.1f);
        ImGui::TextDisabled("Pozn.: použije se hlavně X a Z.");

    } else if (eo.type == "ramp") {
        changed |= ImGui::DragFloat3("Pos", &eo.pos.x, 0.1f);
        changed |= ImGui::DragFloat3("Size", &eo.size.x, 0.1f, 0.01f, 500.0f);
        changed |= ImGui::DragInt("Segments", &eo.segments, 0.2f, 1, 200);
        changed |= ImGui::DragFloat("Angle", &eo.angle, 0.5f);
        changed |= ImGui::DragFloat("Start angle", &eo.start_angle, 0.5f);
        changed |= ImGui::DragFloat("Rot Y", &eo.rot.y, 0.5f);
        changed |= ImGui::SliderFloat("Friction", &eo.friction, 0.0f, 2.0f);

    } else if (eo.type == "loop") {
        changed |= ImGui::DragFloat3("Pos", &eo.pos.x, 0.1f);
        changed |= ImGui::DragInt("Steps", &eo.segments, 0.2f, 1, 200);
        changed |= ImGui::DragFloat("Width", &eo.width, 0.1f);
        changed |= ImGui::DragFloat("Thickness", &eo.thickness, 0.1f);
        changed |= ImGui::DragFloat("Length", &eo.length, 0.1f);
        changed |= ImGui::SliderFloat("Friction", &eo.friction, 0.0f, 2.0f);

    } else if (eo.type == "retarder" || eo.type == "stopsign") {
        changed |= ImGui::DragFloat3("Pos", &eo.pos.x, 0.1f);
        changed |= ImGui::DragFloat("Rot Y", &eo.rot.y, 0.5f);

    } else if (eo.type == "slope") {
        int s_pos[2]  = { static_cast<int>(eo.pos.x), static_cast<int>(eo.pos.z) };
        int s_size[2] = { static_cast<int>(eo.size.x), static_cast<int>(eo.size.z) };

        if (ImGui::DragInt2("Start [X, Z]", s_pos)) {
            eo.pos.x = static_cast<float>(s_pos[0]);
            eo.pos.z = static_cast<float>(s_pos[1]);
            changed = true;
        }
        if (ImGui::DragInt2("Size [X, Z]", s_size, 1.0f, 1, 4096)) {
            eo.size.x = static_cast<float>(s_size[0]);
            eo.size.z = static_cast<float>(s_size[1]);
            changed = true;
        }
        if (ImGui::DragInt2("Y [start, end]", &eo.slope_y.x)) {
            eo.pos.y = static_cast<float>(eo.slope_y.x);
            changed = true;
        }
    } else if (eo.type == "model") {
        if (ImGui::InputInt("Model ID", &eo.model_id)) {
            if (eo.model_id < 0) eo.model_id = 0;
            if (!objects.empty() && eo.model_id >= static_cast<int>(objects.size())) {
                eo.model_id = static_cast<int>(objects.size()) - 1;
            }
            changed = true;
        }
        changed |= ImGui::DragFloat3("Pos", &eo.pos.x, 0.005f);
        changed |= ImGui::DragFloat3("Rot", &eo.rot.x, 0.1f);

        ImGui::Separator();
        ImGui::Text("OBB boxy (%zu)", eo.obbs.size());

        int delete_obb_idx = -1;
        for (int i = 0; i < static_cast<int>(eo.obbs.size()); ++i) {
            collision_box& b = eo.obbs[i];
            ImGui::PushID(i); // oddělí ID widgetů mezi jednotlivými boxy

            char header[32];
            std::snprintf(header, sizeof(header), "OBB #%d", i);
            if (ImGui::CollapsingHeader(header, ImGuiTreeNodeFlags_DefaultOpen)) {
                changed |= ImGui::DragFloat3("Center (lok.)", &b.cx, 0.1f);
                changed |= ImGui::DragFloat3("Scale", &b.hx, 0.1f, 0.01f, 1000.0f);
                changed |= ImGui::DragFloat3("Rot", &b.rx, 0.5f);
                changed |= ImGui::SliderFloat("Friction", &b.friction, 0.0f, 2.0f);

                if (ImGui::Button("Smazat box")) {
                    delete_obb_idx = i;
                }
            }

            ImGui::PopID();
        }

        if (delete_obb_idx >= 0) {
            eo.obbs.erase(eo.obbs.begin() + delete_obb_idx);
            changed = true;
        }

        if (ImGui::Button("+ Přidat OBB box")) {
            collision_box nb = {};
            nb.center_entered = true;
            nb.cx = 0.0f; nb.cy = 0.0f; nb.cz = 0.0f;
            nb.hx = 1.0f; nb.hy = 1.0f; nb.hz = 1.0f; // výchozí scale 1×1×1
            nb.rx = 0.0f; nb.ry = 0.0f; nb.rz = 0.0f;
            nb.friction = 0.5f;
            eo.obbs.push_back(nb);
            changed = true;
        }
    }

    return changed;
}
// =============================================================================
// REŽIM 2 BODŮ (A / B) PRO SKLÁDÁNÍ ŘAD OBJEKTŮ
// =============================================================================
struct EditorMat3 {
    float m[3][3];
};


static Vec3 ab_mat3_mul(const EditorMat3& M, Vec3 v) {
    return {
        M.m[0][0] * v.x + M.m[0][1] * v.y + M.m[0][2] * v.z,
        M.m[1][0] * v.x + M.m[1][1] * v.y + M.m[1][2] * v.z,
        M.m[2][0] * v.x + M.m[2][1] * v.y + M.m[2][2] * v.z
    };
}

// Stejné pořadí rotací (Y -> X -> Z) jako OBB v debug.hpp
static EditorMat3 ab_euler_deg_to_mat3(Vec3 rot_deg) {
    const float d2r = PI / 180.0f;
    float rx = rot_deg.x * d2r;
    float ry = rot_deg.y * d2r;
    float rz = rot_deg.z * d2r;

    float sx = sinf(rx), cx = cosf(rx);
    float sy = sinf(ry), cy = cosf(ry);
    float sz = sinf(rz), cz = cosf(rz);

    EditorMat3 R;
    R.m[0][0] =  cz * cy - sz * sx * sy;
    R.m[0][1] = -sz * cx;
    R.m[0][2] =  cz * sy + sz * sx * cy;

    R.m[1][0] =  sz * cy + cz * sx * sy;
    R.m[1][1] =  cz * cx;
    R.m[1][2] =  sz * sy - cz * sx * cy;

    R.m[2][0] = -cx * sy;
    R.m[2][1] =  sx;
    R.m[2][2] =  cx * cy;
    return R;
}

static Vec3 ab_mat3_to_euler_deg(const EditorMat3& R) {
    float sx = fmaxf(-1.0f, fminf(1.0f, R.m[2][1]));
    float rx = asinf(sx);
    float cx = cosf(rx);

    float ry = 0.0f;
    float rz = 0.0f;
    if (fabsf(cx) > 1e-4f) {
        ry = atan2f(-R.m[2][0], R.m[2][2]);
        rz = atan2f(-R.m[0][1], R.m[1][1]);
    } else {
        rz = 0.0f;
        ry = atan2f(R.m[0][2], R.m[0][0]);
    }

    const float r2d = 180.0f / PI;
    return { rx * r2d, ry * r2d, rz * r2d };
}

static bool ab_get_local_horiz_forward(const Vec3& local_a, const Vec3& local_b, Vec3& out_f0) {
    float dx = local_b.x - local_a.x;
    float dz = local_b.z - local_a.z;
    float len = sqrtf(dx * dx + dz * dz);
    if (len < 1e-4f) return false;
    out_f0 = { dx / len, 0.0f, dz / len };
    return true;
}
// Sestaví matici R = R_worldY(yaw) * R_perp(pitch), nulový roll kolem AB
static EditorMat3 ab_build_mat_from_yaw_pitch(Vec3 f0, float yaw_deg, float pitch_deg) {
    const float d2r = PI / 180.0f;
    float yaw = yaw_deg * d2r;
    float pitch = pitch_deg * d2r;

    float sy = sinf(yaw),   cy = cosf(yaw);
    float sp = sinf(pitch), cp = cosf(pitch);

    auto rot_world_y = [sy, cy](Vec3 v) -> Vec3 {
        return { v.x * cy + v.z * sy, v.y, -v.x * sy + v.z * cy };
    };

    // Lokální báze: r0 (kolmá vodorovná), u0 (+Y), f0 (směr A -> B v XZ)
    Vec3 r0  = {  f0.z, 0.0f, -f0.x };
    Vec3 u_p = { -sp * f0.x, cp, -sp * f0.z };
    Vec3 f_p = {  cp * f0.x, sp,  cp * f0.z };

    Vec3 r_w = rot_world_y(r0);
    Vec3 u_w = rot_world_y(u_p);
    Vec3 f_w = rot_world_y(f_p);

    // Sloupce matice R (obrazy lokálních os X, Y, Z)
    Vec3 col0 = { f0.z * r_w.x + f0.x * f_w.x, f0.z * r_w.y + f0.x * f_w.y, f0.z * r_w.z + f0.x * f_w.z };
    Vec3 col1 = u_w;
    Vec3 col2 = { -f0.x * r_w.x + f0.z * f_w.x, -f0.x * r_w.y + f0.z * f_w.y, -f0.x * r_w.z + f0.z * f_w.z };

    EditorMat3 R;
    R.m[0][0] = col0.x; R.m[0][1] = col1.x; R.m[0][2] = col2.x;
    R.m[1][0] = col0.y; R.m[1][1] = col1.y; R.m[1][2] = col2.y;
    R.m[2][0] = col0.z; R.m[2][1] = col1.z; R.m[2][2] = col2.z;
    return R;
}

static void ab_extract_yaw_pitch(const EditorMat3& R, Vec3 f0, float& out_yaw_deg, float& out_pitch_deg) {
    Vec3 fw = ab_mat3_mul(R, f0);
    const float r2d = 180.0f / PI;

    float fy = fmaxf(-1.0f, fminf(1.0f, fw.y));
    out_pitch_deg = asinf(fy) * r2d;

    float hlen = sqrtf(fw.x * fw.x + fw.z * fw.z);
    if (hlen > 1e-4f) {
        float wx = fw.x / hlen;
        float wz = fw.z / hlen;
        float sin_y = f0.z * wx - f0.x * wz;
        float cos_y = f0.x * wx + f0.z * wz;
        out_yaw_deg = atan2f(sin_y, cos_y) * r2d;
    } else {
        out_yaw_deg = 0.0f;
    }
}

static float ab_wrap_deg(float a) {
    while (a >  180.0f) a -= 360.0f;
    while (a < -180.0f) a += 360.0f;
    return a;
}

static bool ab_cube_enabled = false;
static Vec3 ab_cube_local_a = { 0.0f, 0.0f, -2.0f };
static Vec3 ab_cube_local_b = { 0.0f, 0.0f,  2.0f };

static bool ab_resolve_anchors(editorObject& eo, bool*& out_enabled, Vec3*& out_a, Vec3*& out_b) {
    if (eo.type == "model") {
        out_enabled = &eo.has_ab;
        out_a = &eo.ab_a;
        out_b = &eo.ab_b;
        return true;
    }
    if (eo.type == "cube") {
        out_enabled = &ab_cube_enabled;
        out_a = &ab_cube_local_a;
        out_b = &ab_cube_local_b;
        return true;
    }
    return false;
}

static bool ab_get_anchors(const editorObject& eo, Vec3& out_a, Vec3& out_b) {
    if (eo.type == "model") {
        if (!eo.has_ab) return false;
        out_a = eo.ab_a;
        out_b = eo.ab_b;
        return true;
    }
    if (eo.type == "cube") {
        if (!ab_cube_enabled) return false;
        out_a = ab_cube_local_a;
        out_b = ab_cube_local_b;
        return true;
    }
    return false;
}

bool get_editor_ab_world_points(Vec3& outA, Vec3& outB) {
    if (!editor_mode) return false;
    if (!selected_group_path.empty()) return false;
    if (selected_idx < 0 || selected_idx >= static_cast<int>(editorObjects.size())) return false;

    const editorObject& eo = editorObjects[selected_idx];
    Vec3 local_a, local_b;
    if (!ab_get_anchors(eo, local_a, local_b)) return false;

    EditorMat3 R = ab_euler_deg_to_mat3(eo.rot);
    Vec3 offA = ab_mat3_mul(R, local_a);
    Vec3 offB = ab_mat3_mul(R, local_b);
    outA = { eo.pos.x + offA.x, eo.pos.y + offA.y, eo.pos.z + offA.z };
    outB = { eo.pos.x + offB.x, eo.pos.y + offB.y, eo.pos.z + offB.z };
    return true;
}
// Vykreslí UI sekci v inspectoru; vrací true, pokud se objekt změnil
static bool draw_ab_anchor_controls(editorObject& eo, bool& out_chain_duplicate) {
    bool* enabled = nullptr;
    Vec3* local_a = nullptr;
    Vec3* local_b = nullptr;
    if (!ab_resolve_anchors(eo, enabled, local_a, local_b)) return false;

    bool changed = false;
    ImGui::Separator();
    const char* cb_label = (eo.type == "model")
        ? "Body A / B (uloží se k objektu)"
        : "Režim 2 bodů (A / B)";
    ImGui::Checkbox(cb_label, enabled);
    if (!(*enabled)) return false;

    ImGui::PushID("ab_tool");

    ImGui::DragFloat3("Local A", &local_a->x, 0.02f, 0.0f, 0.0f, "%.3f");
    ImGui::DragFloat3("Local B", &local_b->x, 0.02f, 0.0f, 0.0f, "%.3f");

    if (eo.type == "cube") {
        if (ImGui::Button("Cube ±X")) {
            *local_a = { -eo.size.x * 0.5f, 0.0f, 0.0f };
            *local_b = {  eo.size.x * 0.5f, 0.0f, 0.0f };
        }
        ImGui::SameLine();
        if (ImGui::Button("Cube ±Z")) {
            *local_a = { 0.0f, 0.0f, -eo.size.z * 0.5f };
            *local_b = { 0.0f, 0.0f,  eo.size.z * 0.5f };
        }
    }

    Vec3 f0;
    if (!ab_get_local_horiz_forward(*local_a, *local_b, f0)) {
        ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "A a B nesmí mít stejné X a Z.");
        ImGui::PopID();
        return false;
    }

    EditorMat3 R = ab_euler_deg_to_mat3(eo.rot);
    Vec3 offA = ab_mat3_mul(R, *local_a);
    Vec3 offB = ab_mat3_mul(R, *local_b);
    Vec3 worldA = { eo.pos.x + offA.x, eo.pos.y + offA.y, eo.pos.z + offA.z };
    Vec3 worldB = { eo.pos.x + offB.x, eo.pos.y + offB.y, eo.pos.z + offB.z };

    float yaw = 0.0f, pitch = 0.0f;
    ab_extract_yaw_pitch(R, f0, yaw, pitch);

    // --- BOD A (zelený) ---
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.4f, 1.0f), "Bod A (Rot otáčí A kolem B)");

    Vec3 editA = worldA;
    if (ImGui::DragFloat3("Pos A", &editA.x, 0.02f, 0.0f, 0.0f, "%.3f")) {
        eo.pos.x += (editA.x - worldA.x);
        eo.pos.y += (editA.y - worldA.y);
        eo.pos.z += (editA.z - worldA.z);
        changed = true;
    }

    float yawA = yaw;
    float pitchA = -pitch;
    bool rotA_changed = false;
    rotA_changed |= ImGui::DragFloat("Yaw A (World Y)", &yawA, 0.25f, 0.0f, 0.0f, "%.2f°");
    rotA_changed |= ImGui::DragFloat("Pitch A", &pitchA, 0.25f, -85.0f, 85.0f, "%.2f°");
    if (rotA_changed) {
        EditorMat3 R_new = ab_build_mat_from_yaw_pitch(f0, ab_wrap_deg(yawA), -pitchA);
        Vec3 newOffB = ab_mat3_mul(R_new, *local_b);
        eo.rot = ab_mat3_to_euler_deg(R_new);
        eo.pos = { worldB.x - newOffB.x, worldB.y - newOffB.y, worldB.z - newOffB.z };
        changed = true;
    }

    // --- BOD B (červený) ---
    ImGui::Separator();
    ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Bod B (Rot otáčí B kolem A)");

    if (changed) {
        R = ab_euler_deg_to_mat3(eo.rot);
        offA = ab_mat3_mul(R, *local_a);
        offB = ab_mat3_mul(R, *local_b);
        worldA = { eo.pos.x + offA.x, eo.pos.y + offA.y, eo.pos.z + offA.z };
        worldB = { eo.pos.x + offB.x, eo.pos.y + offB.y, eo.pos.z + offB.z };
        ab_extract_yaw_pitch(R, f0, yaw, pitch);
    }

    Vec3 editB = worldB;
    if (ImGui::DragFloat3("Pos B", &editB.x, 0.02f, 0.0f, 0.0f, "%.3f")) {
        eo.pos.x += (editB.x - worldB.x);
        eo.pos.y += (editB.y - worldB.y);
        eo.pos.z += (editB.z - worldB.z);
        changed = true;
    }

    float yawB = yaw;
    float pitchB = pitch;
    bool rotB_changed = false;
    rotB_changed |= ImGui::DragFloat("Yaw B (World Y)", &yawB, 0.25f, 0.0f, 0.0f, "%.2f°");
    rotB_changed |= ImGui::DragFloat("Pitch B", &pitchB, 0.25f, -85.0f, 85.0f, "%.2f°");
    if (rotB_changed) {
        EditorMat3 R_new = ab_build_mat_from_yaw_pitch(f0, ab_wrap_deg(yawB), pitchB);
        Vec3 newOffA = ab_mat3_mul(R_new, *local_a);
        eo.rot = ab_mat3_to_euler_deg(R_new);
        eo.pos = { worldA.x - newOffA.x, worldA.y - newOffA.y, worldA.z - newOffA.z };
        changed = true;
    }

    // --- AKCE: PROHOZENÍ O 180° A NAVÁZÁNÍ ŘADY ---
    ImGui::Spacing();
    if (ImGui::Button("Prohodit A <-> B (180°)", ImVec2(-1.0f, 0.0f))) {
        EditorMat3 R_cur = ab_euler_deg_to_mat3(eo.rot);
        Vec3 curOffB = ab_mat3_mul(R_cur, *local_b);
        Vec3 oldWorldB = { eo.pos.x + curOffB.x, eo.pos.y + curOffB.y, eo.pos.z + curOffB.z };

        float curYaw = 0.0f, curPitch = 0.0f;
        ab_extract_yaw_pitch(R_cur, f0, curYaw, curPitch);

        EditorMat3 R_flip = ab_build_mat_from_yaw_pitch(f0, ab_wrap_deg(curYaw + 180.0f), -curPitch);
        Vec3 newOffA = ab_mat3_mul(R_flip, *local_a);

        eo.rot = ab_mat3_to_euler_deg(R_flip);
        eo.pos = { oldWorldB.x - newOffA.x, oldWorldB.y - newOffA.y, oldWorldB.z - newOffA.z };
        changed = true;
    }

    if (ImGui::Button("Duplikovat za B (navázat)", ImVec2(-1.0f, 0.0f))) {
        out_chain_duplicate = true;
    }

    ImGui::PopID();
    return changed;
}
void draw_editor_right_panel(float menu_bar_height) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float panel_w = 340.0f;

    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x + vp->Size.x - panel_w, vp->Pos.y + menu_bar_height), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(panel_w, vp->Size.y - menu_bar_height), ImGuiCond_Always);

    ImGuiWindowFlags panel_flags =
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse;

    if (!ImGui::Begin("Editor", nullptr, panel_flags)) {
        ImGui::End();
        return;
    }

    if (editor_tree_dirty) {
        rebuild_objects_tree(object_tree_root);
        editor_tree_dirty = false;
    }

    // =========================================================================
    // 1. HORNÍ ČÁST: BROWSER (Objects)
    // =========================================================================
    const float browser_h = ImGui::GetContentRegionAvail().y * 0.45f;
    ImGui::BeginChild("##editor_browser", ImVec2(0.0f, browser_h), true);

    ImGui::InputText("Hledat", editor_filter, sizeof(editor_filter));

    if (ImGui::CollapsingHeader("Objects", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushID("objs");

        if (editor_filter[0] != '\0') {
            for (int i = 0; i < static_cast<int>(editorObjects.size()); ++i) {
                const auto& eo = editorObjects[i];
                const std::string display = eo.name.empty()
                    ? (eo.type + " #" + std::to_string(i))
                    : eo.name;
                if (display.find(editor_filter) != std::string::npos ||
                    eo.type.find(editor_filter) != std::string::npos ||
                    (eo.type == "model" && std::to_string(eo.model_id).find(editor_filter) != std::string::npos)) {
                    ImGui::PushID(i);
                    if (ImGui::Selectable(display.c_str(), i == selected_idx)) {
                        selected_idx = i;
                        selected_group_path.clear();
                        reset_group_drag();
                    }
                    ImGui::PopID();
                }
            }
        } else {
            draw_folder_node(object_tree_root, "", selected_idx, selected_group_path);
        }

        ImGui::Spacing();
        if (ImGui::Button("+##add_object", ImVec2(-1.0f, 0.0f))) {
            add_popup_step = 0;
            open_add_obj_popup = true;
        }

        ImGui::PopID();
    }

    ImGui::EndChild();

    // =========================================================================
    // PŘIPNUTÁ LIŠTA: REBUILD (vždy viditelný mezi browserem a properties)
    // =========================================================================
    ImGui::Spacing();
    if (editor_world_dirty) {
        ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0.85f, 0.42f, 0.08f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.95f, 0.52f, 0.14f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  ImVec4(0.75f, 0.34f, 0.05f, 1.0f));
    }
    if (ImGui::Button(editor_world_dirty ? "Rebuild (neaplikované změny)" : "Rebuild", ImVec2(-1.0f, 28.0f))) {
        apply_map_changes();
        editor_world_dirty = false;
    }
    if (editor_world_dirty) {
        ImGui::PopStyleColor(3);
    }
    ImGui::Spacing();

    // =========================================================================
    // 2. DOLNÍ ČÁST: PARAMETRY VYBRANÉHO OBJEKTU NEBO GROUPY
    // =========================================================================
    ImGui::BeginChild("##editor_inspector", ImVec2(0.0f, 0.0f), true);

    bool do_duplicate = false;
    bool do_delete = false;
    bool do_chain_duplicate = false;
    if (!selected_group_path.empty()) {
        const FolderNode* group_node = find_folder_node(object_tree_root, selected_group_path);
        std::vector<int> group_indices;
        if (group_node) {
            collect_folder_object_indices(*group_node, group_indices);
        }

        if (group_indices.empty()) {
            selected_group_path.clear();
            reset_group_drag();
            ImGui::TextDisabled("Vyber položku nebo groupu v sekci Objects.");
        } else {
            ImGui::Text("Group: %s (%zu obj.)", selected_group_path.c_str(), group_indices.size());
            ImGui::Separator();

            Vec3 avg = compute_group_average_pos(group_indices);
            Vec3 display_pos = group_dragging ? group_drag_cur_pos : avg;

            bool pos_changed = ImGui::DragFloat3("Pos", &display_pos.x, 0.1f);

            if (ImGui::IsItemActivated() && !group_dragging) {
                group_dragging = true;
                group_drag_start_avg = avg;
                group_drag_cur_pos = display_pos;
                group_drag_saved.clear();
                group_drag_saved.reserve(group_indices.size());
                for (int idx : group_indices) {
                    if (idx < 0 || idx >= static_cast<int>(editorObjects.size())) continue;
                    const editorObject& eo = editorObjects[idx];
                    group_drag_saved.push_back({ idx, eo.pos, eo.start, eo.end, eo.slope_y });
                }
            }

            if (pos_changed) {
                if (group_dragging) {
                    group_drag_cur_pos = display_pos;
                    Vec3 total_delta = {
                        display_pos.x - group_drag_start_avg.x,
                        display_pos.y - group_drag_start_avg.y,
                        display_pos.z - group_drag_start_avg.z
                    };
                    for (const auto& base : group_drag_saved) {
                        if (base.idx < 0 || base.idx >= static_cast<int>(editorObjects.size())) continue;
                        apply_delta_from_base(editorObjects[base.idx], base, total_delta);
                    }
                } else {
                    Vec3 delta = {
                        display_pos.x - avg.x,
                        display_pos.y - avg.y,
                        display_pos.z - avg.z
                    };
                    move_group_objects_by_delta(group_indices, delta);
                }
                editor_world_dirty = true;
            }

            if (group_dragging && !ImGui::IsItemActive()) {
                reset_group_drag();
            }

            if (ImGui::Button("Přesunout na kameru")) {
                Vec3 cur_avg = compute_group_average_pos(group_indices);
                Vec3 delta = {
                    x_pos - cur_avg.x,
                    y_pos - cur_avg.y,
                    z_pos - cur_avg.z
                };
                move_group_objects_by_delta(group_indices, delta);
                reset_group_drag();
                editor_world_dirty = true;
            }
        }
    } else if (selected_idx >= 0 && selected_idx < static_cast<int>(editorObjects.size())) {
        editorObject& eo = editorObjects[selected_idx];

        ImGui::Text("%s  (#%d)", eo.type.c_str(), selected_idx);
        if (ImGui::Button("Duplikovat")) do_duplicate = true;
        ImGui::SameLine();
        if (ImGui::Button("Smazat")) do_delete = true;
        ImGui::Separator();

        bool name_committed = false;
        if (draw_object_fields(eo, &name_committed)) {
            editor_world_dirty = true;
        }
        if (name_committed) {
            editor_tree_dirty = true;
        }
        if (draw_ab_anchor_controls(eo, do_chain_duplicate)) {
            editor_world_dirty = true;
        }
    } else {
        ImGui::TextDisabled("Vyber položku nebo groupu v sekci Objects.");
    }

    if (do_duplicate) {
        editorObject copy = editorObjects[selected_idx];
        if (!copy.name.empty()) copy.name += "_copy";
        editorObjects.push_back(copy);
        selected_idx = static_cast<int>(editorObjects.size()) - 1;
        editor_tree_dirty = true;
        editor_world_dirty = true;
    } else if (do_delete) {
        editorObjects.erase(editorObjects.begin() + selected_idx);
        if (selected_idx >= static_cast<int>(editorObjects.size())) {
            selected_idx = static_cast<int>(editorObjects.size()) - 1;
        }
        editor_tree_dirty = true;
        editor_world_dirty = true;
    } else if (do_chain_duplicate) {
        const editorObject& src = editorObjects[selected_idx];
        Vec3 local_a, local_b;
        if (ab_get_anchors(src, local_a, local_b)) {
            editorObject copy = src; // zkopíruje i has_ab, ab_a, ab_b
            if (!copy.name.empty()) copy.name += "_next";

            EditorMat3 R = ab_euler_deg_to_mat3(src.rot);
            Vec3 offA = ab_mat3_mul(R, local_a);
            Vec3 offB = ab_mat3_mul(R, local_b);
            Vec3 oldWorldB = { src.pos.x + offB.x, src.pos.y + offB.y, src.pos.z + offB.z };

            copy.pos = { oldWorldB.x - offA.x, oldWorldB.y - offA.y, oldWorldB.z - offA.z };

            editorObjects.push_back(copy);
            selected_idx = static_cast<int>(editorObjects.size()) - 1;
            editor_tree_dirty = true;
            editor_world_dirty = true;
        }
    }


    ImGui::EndChild();

    // =========================================================================
    // 3. POPUP: PŘIDAT OBJECT (2 kroky: type -> hodnoty)
    // =========================================================================
    if (open_add_obj_popup) {
        ImGui::OpenPopup("Přidat object");
        open_add_obj_popup = false;
    }

    if (ImGui::BeginPopupModal("Přidat object", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (add_popup_step == 0) {
            static const char* const kTypes[] = {
                "model", "cube", "tree_rect", "bush_rect", "klady",
                "ramp", "loop", "retarder", "stopsign", "slope"
            };

            ImGui::Text("1. Vyber typ objektu:");
            ImGui::Separator();
            for (const char* t : kTypes) {
                if (ImGui::Button(t, ImVec2(220.0f, 0.0f))) {
                    add_draft = make_default_object(t);
                    add_popup_step = 1;
                }
            }
            ImGui::Separator();
            if (ImGui::Button("Zrušit", ImVec2(220.0f, 0.0f))) {
                ImGui::CloseCurrentPopup();
            }
        } else {
            ImGui::Text("2. Zadej hodnoty pro: %s", add_draft.type.c_str());
            ImGui::Separator();
            draw_object_fields(add_draft);
            ImGui::Separator();
            if (ImGui::Button("Zpět")) add_popup_step = 0;
            ImGui::SameLine();
            if (ImGui::Button("Přidat")) {
                editorObjects.push_back(add_draft);
                selected_idx = static_cast<int>(editorObjects.size()) - 1;
                selected_group_path.clear();
                reset_group_drag();
                editor_tree_dirty = true;
                editor_world_dirty = true;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Zrušit")) {
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }

    ImGui::End();
}


void render_imgui(){
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();

    // 2. Tady si zavolej své vlastní funkce, které vykreslují tvé menu/inventář
    // např. DrawMainMenu(); DrawInventory();




    if (show_more_menu && menu_type==MENU_TYPE_PAUSE){
        ImGui::Begin("Extra functions");

        // 1. Tlačítko, které po kliknutí vyvolá popup menu
        // if (ImGui::Button("Otevřít akční menu")) {
        //     ImGui::OpenPopup("MojeVyskakovaciMenu");
        // }

        // // 2. Samotné vyskakovací menu
        // if (ImGui::BeginPopup("MojeVyskakovaciMenu")) {
        
        if (ImGui::MenuItem("sfh")) {
            // akce
        }

        ImGui::Separator();

        // TADY JE TO VYKLÁPĚNÍ DOPRAVA:
        if (ImGui::BeginMenu("Vehicle")) {
            if (ImGui::MenuItem("Add vehicle...")) {
                if (menu_type==3){
                    menu_type=0;
                } else {
                    menu_type=3;
                    blur_time=0.0f;
                    permission_to_add_car=true;
                }
            }
            if (ImGui::MenuItem("Change vehicle...")) {
                if (menu_type==3){
                    menu_type=0;
                } else {
                    menu_type=3;
                    blur_time=0.0f;
                }
            }
            if (cars.size()>1){
                if (ImGui::MenuItem("Delete this vehicle")) {
                    cars.erase(cars.begin() + driving_car);
                }
                if (driving_car>=cars.size()){
                    driving_car--;
                }
            }
            if (ImGui::BeginMenu("Tower vehicle...")) {
                static int num_clones = 3;
                static float spacing = 2.0f;
                ImGui::InputInt("Number of clones", &num_clones);
                ImGui::InputFloat("Spacing", &spacing);
                if (num_clones < 1) num_clones = 1;

                if (ImGui::Button("Make")) {
                    if (driving_car >= 0 && driving_car < static_cast<int>(cars.size())) {
                        const size_t src = static_cast<size_t>(driving_car);
                        cars.reserve(cars.size() + static_cast<size_t>(num_clones));

                        for (int i = 1; i <= num_clones; i++) {
                            cars.push_back(cars[src]); // kopie jde rovnou na heap, ne na stack
                            cardata& new_car = cars.back();
                            for (int j = 0; j < new_car.points_count; j++) {
                                new_car.points[j].y += static_cast<float>(i) * spacing;
                            }
                            new_car.vao = 0;
                            new_car.vbo = 0;
                        }
                    }
                    // calculate_car_deformation();
				    create_car_buffers();
                    for (int i = 0; i < 3; i++){
						carb.cars[i].resize(cars.size());
					}
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Move vehicle...")) {
                if (ImGui::Button("Move vehicle to camera pos")){
                    cardata& car=cars[driving_car];
                    Vec3 delta={
                        x_pos-car.pos_x,
                        y_pos-car.pos_y,
                        z_pos-car.pos_z
                    };
                    for (int i=0;i<car.points_count;i++){
                        point& p=car.points[i];
                        p.x+=delta.x;
                        p.y+=delta.y;
                        p.z+=delta.z;
                    }
                }
                if (ImGui::BeginMenu("Move vehicle Δ...")){
                    static float dx=0.0f;
                    static float dy=0.0f;
                    static float dz=0.0f;
                    ImGui::DragFloat("X",&dx);
                    ImGui::DragFloat("Y",&dy);
                    ImGui::DragFloat("Z",&dz);
                    if (ImGui::Button("Apply")){
                        cardata& car=cars[driving_car];
                        for (int i=0;i<car.points_count;i++){
                            point& p=car.points[i];
                            p.x+=dx;
                            p.y+=dy;
                            p.z+=dz;
                        }
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Move vehicle to pos...")){
                    cardata& car=cars[driving_car];
                    static float x=car.pos_x;
                    static float y=car.pos_y;
                    static float z=car.pos_z;
                    ImGui::DragFloat("X",&x);
                    ImGui::DragFloat("Y",&y);
                    ImGui::DragFloat("Z",&z);
                    if (ImGui::Button("Apply")){
                        Vec3 delta={
                            x-car.pos_x,
                            y-car.pos_y,
                            z-car.pos_z
                        };
                        for (int i=0;i<car.points_count;i++){
                            point& p=car.points[i];
                            p.x+=delta.x;
                            p.y+=delta.y;
                            p.z+=delta.z;
                        }
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
            if (ImGui::Button("Duplicate vehicle and move to camera pos")) {
                if (driving_car >= 0 && driving_car < static_cast<int>(cars.size())) {
                    const size_t src = static_cast<size_t>(driving_car);
                    cars.reserve(cars.size() + static_cast<size_t>(1));

                    cars.push_back(cars[src]); // kopie jde rovnou na heap, ne na stack
                    cardata& new_car = cars.back();
                    Vec3 delta={
                        x_pos-new_car.pos_x,
                        y_pos-new_car.pos_y,
                        z_pos-new_car.pos_z
                    };
                    for (int j = 0; j < new_car.points_count; j++) {
                        point& p=new_car.points[j];
                        p.x+=delta.x;
                        p.y+=delta.y;
                        p.z+=delta.z;
                    }
                    new_car.vao = 0;
                    new_car.vbo = 0;
                }
                // calculate_car_deformation();
                create_car_buffers();
                for (int i = 0; i < 3; i++){
                    carb.cars[i].resize(cars.size());
                }


            }
            // if (ImGui::BeginMenu("Accelerate vehicle...")){
            //     ImGui::EndMenu();
            // }
            if (ImGui::BeginMenu("Change engine power")) {
                ImGui::SliderFloat("Multiplyer", &slider_val, 0.2f, 5.0f);
                if (ImGui::Button("Apply")) {
                    cars[driving_car].engine_power*=slider_val;
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Change stiffness")) {
                if (ImGui::BeginMenu("Change stiffness and damping except wheels")) {
                    ImGui::SliderFloat("Multiplyer", &slider_val, 0.2f, 5.0f);
                    ImGui::Text("Warning: high values may cause explotions");
                    if (ImGui::Button("Apply")) {
                        for (int i=0;i<cars[driving_car].active_joints_count;i++){
                            if (cars[driving_car].joints_extra[i].group!=1){
                                cars[driving_car].joints_core[i].stiffness*=slider_val;
                                cars[driving_car].joints_core[i].damping*=slider_val;
                            }
                        }
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Change stiffness and damping include wheels")) {
                    ImGui::SliderFloat("Multiplyer", &slider_val, 0.2f, 5.0f);
                    ImGui::Text("Warning: high values may cause explotions");
                    if (ImGui::Button("Apply")) {
                        for (int i=0;i<cars[driving_car].active_joints_count;i++){
                            cars[driving_car].joints_core[i].stiffness*=slider_val;
                            cars[driving_car].joints_core[i].damping*=slider_val;
                        }
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Change only stiffness except wheels")) {
                    ImGui::SliderFloat("Multiplyer", &slider_val, 0.2f, 5.0f);
                    ImGui::Text("Warning: high values may cause explotions");
                    if (ImGui::Button("Apply")) {
                        for (int i=0;i<cars[driving_car].active_joints_count;i++){
                            if (cars[driving_car].joints_extra[i].group!=1){
                                cars[driving_car].joints_core[i].stiffness*=slider_val;
                            }
                        }
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Change only stiffness including wheels")) {
                    ImGui::SliderFloat("Multiplyer", &slider_val, 0.2f, 5.0f);
                    ImGui::Text("Warning: high values may cause explotions");
                    if (ImGui::Button("Apply")) {
                        for (int i=0;i<cars[driving_car].active_joints_count;i++){
                            cars[driving_car].joints_core[i].stiffness*=slider_val;
                        }
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Change mass")) {
                ImGui::SliderFloat("Multiplyer", &slider_val, 0.2f, 5.0f);
                ImGui::Text("Warning: low values may cause explotions");
                if (ImGui::Button("Apply")) {
                    for (int i=0;i<cars[driving_car].points_count;i++){
                        cars[driving_car].points[i].mass*=slider_val;
                    }
                }
                ImGui::EndMenu();
            }
            // if (ImGui::BeginMenu("Change deformation system")) {
            //     ImGui::InputInt("System", &cars[driving_car].deformation_system);
            //     if (ImGui::Button("Calculate car deformation")) {
            //         calculate_car_deformation();
            //     }
            //     ImGui::EndMenu();
            // }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Debug")) {
            if (ImGui::BeginMenu("Joint line thickness")) {
                ImGui::SliderFloat("Thickness", &debug.joint_rendered_thickness, 0.001f, 0.1f, "%.3f");
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("OBB line thickness")) {
                ImGui::SliderFloat("Thickness", &debug.obb_rendered_thickness, 0.001f, 0.1f, "%.3f");
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Hide groups")){
                for (int group = 0; group < MAX_GROUPS; group++) {
                    char label[32];
                    snprintf(label, sizeof(label), "Hide group %d", group);
                    ImGui::Checkbox(label, &debug.hide_group[group]);
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Motion amplification")) {
                ImGui::Checkbox("Motion amplification", &debug.enable_motion_amp);
                if (debug.enable_motion_amp){
                    ImGui::SliderFloat("Multiplyer", &debug.motion_amp, 1.0f, 100.0f);
                }
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Effects")){
            ImGui::Checkbox("Effects", &post_process_fx.show_fx);
            if (post_process_fx.show_fx){
                if (ImGui::BeginMenu("Drugs")) {
                    ImGui::SliderFloat("Alcohol", &post_process_fx.drunk_intensity, 0.0f, MAX_PROMILE, "%.2f ‰");
                    ImGui::SliderFloat("LSD", &post_process_fx.lsd_amount, 0.0f, 250.0f, "%.0f µg");
                    ImGui::SliderFloat("THC", &post_process_fx.thc_amount, 0.0f, 50.0f, "%.1f mg");
                    ImGui::SliderFloat("Stimulants (Kokain, Pervitin)", &post_process_fx.stimulant_amount, 0.0f, 150.0f, "%.1f mg");
                    ImGui::SliderFloat("Opium", &post_process_fx.sedative_amount, 0.0f, 200.0f, "%.1f mg");
                    ImGui::SliderFloat("Ketamin", &post_process_fx.dissociative_amount, 0.0f, 200.0f, "%.1f mg");
                    ImGui::SliderFloat("Deliriant", &post_process_fx.deliriant_amount, 0.0f, 100.0f, "%.1f mg");
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Eye defects")) {
                    ImGui::SliderFloat("myopia", &post_process_fx.myopia, 0.0f, 2.0f);
                    ImGui::SliderFloat("hyperopia", &post_process_fx.hyperopia, 0.0f, 2.0f);
                    ImGui::SliderFloat("astigmatism", &post_process_fx.astigmatism, 0.0f, 1.0f);
                    ImGui::SliderFloat("astigmatism angle", &post_process_fx.astigmatism_deg, 0.0f, 180.0f);
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Colourblindness")) {
                    ImGui::SliderFloat("protanopia", &post_process_fx.protanopia, 0.0f, 1.0f);
                    ImGui::SliderFloat("deuteranopia", &post_process_fx.deuteranopia, 0.0f, 1.0f);
                    ImGui::SliderFloat("tritanopia", &post_process_fx.tritanopia, 0.0f, 1.0f);
                    ImGui::SliderFloat("achromatopsia", &post_process_fx.achromatopsia, 0.0f, 1.0f);
                    ImGui::EndMenu();
                }
            }
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem("Konec")) {}

        // ImGui::EndPopup(); // Zavře hlavní vyskakovací menu
        // }

        ImGui::End();
    }
    if (editor_mode){
        float menu_bar_height = 0.0f;

        if (ImGui::BeginMainMenuBar()) {
            menu_bar_height = ImGui::GetWindowSize().y;

            if (ImGui::BeginMenu("Soubor")) {
                if (ImGui::MenuItem("Save map", "")) {
                    // save_map_json(current_map_path);
                    save_map(map_name);
                }
                if (ImGui::MenuItem("Znovu načíst JSON", "Ctrl+R")) {
                    // load_map_json(current_map_path);
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Zavřít editor", "F2")) {
                    editor_mode = false;
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Přidat")) {
                if (ImGui::MenuItem("Cube")) { /* přidat před kameru */ }
                if (ImGui::MenuItem("Ramp")) { /* přidat před kameru */ }
                if (ImGui::MenuItem("Loop")) { /* přidat před kameru */ }
                ImGui::Separator();
                if (ImGui::MenuItem("Retarder")) { /* ... */ }
                if (ImGui::MenuItem("Stopsign")) { /* ... */ }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Zobrazení")) {
                // Automaticky přepíná bool a zobrazuje fajfku
                // ImGui::MenuItem("Debug okno", "F3", &show_debug);
                // ImGui::MenuItem("Kolizní boxy", nullptr, &show_colliders);
                ImGui::EndMenu();
            }

            // Volitelný text / stav přímo na liště
            ImGui::Separator();
            // ImGui::Text("Mapa: %s", current_map_path.c_str());

            ImGui::EndMainMenuBar();
        }
        draw_editor_right_panel(50);
    }
    
    // 3. Render
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
void display_background(bool blured=true){
    dest={0,0,gpx(800),gpx(600)};
	SDL_BlitScaled(icons[1], NULL, hud_surf, &dest);
}
void render_progress_bar(float progress, const std::string& text) {
    // 1. Základní nastavení rozměrů
    int screenW = gpx(800);
    int screenH = gpx(600);

    // 3. Definice Progress Baru (vycentrovaný)
    int barW = gpx(400);
    int barH = gpx(30);
    int barX = (screenW - barW) / 2;
    int barY = (screenH - barH) / 2;

    // Pozadí baru (Tmavě fialová)
    SDL_Rect bgRect = { barX, barY, barW, barH };
    Uint32 bgColor = SDL_MapRGBA(hud_surf->format, 40, 0, 60, 200);
    SDL_FillRect(hud_surf, &bgRect, bgColor);

    // Vnitřní výplň
    if (progress > 0.01f) {
        if (progress > 1.0f) progress = 1.0f;
        SDL_Rect fillRect = { barX, barY, (int)(barW * progress), barH };
        Uint32 fillColor = SDL_MapRGBA(hud_surf->format, 160, 32, 240, 255);
        SDL_FillRect(hud_surf, &fillRect, fillColor);
    }

    // 4. Renderování textu pomocí tvého objektu 'font'
    if (!text.empty()) {
        SDL_Color textColor = { 255, 255, 255, 255 }; // Bílá
        // Vytvoříme surface s textem (používám Blended pro hezké vyhlazování)
        SDL_Surface* textSurf = TTF_RenderUTF8_Blended(font, text.c_str(), textColor);
        
        if (textSurf) {
            // Chceme, aby text byl nad barem a zachoval si svůj poměr stran
            float textAR = (float)textSurf->w / (float)textSurf->h;
            
            // Nastavíme fixní výšku textu (třeba 25px v gpx) a šířku dopočítáme
            SDL_Rect textDest;
            textDest.h = gpx(25); 
            textDest.w = (int)(textDest.h * textAR);
            
            // Vycentrování textu horizontálně
            textDest.x = (screenW - textDest.w) / 2;
            // Pozice kousek nad barem
            textDest.y = barY - textDest.h - gpx(10);

            SDL_BlitScaled(textSurf, NULL, hud_surf, &textDest);

            // DŮLEŽITÉ: Tady po sobě musíme uklidit "hovínka", jinak ti vyteče RAM!
            SDL_FreeSurface(textSurf);
        }
    }
}
void progress_bar(float progress, const std::string& text) {
    display_background();
    render_progress_bar(progress, text);
    run_essencials();
}
SDL_Texture* loadTexture(const char* file, SDL_Renderer* renderer) {
    SDL_Surface* surface = IMG_Load(file);
    if (!surface) {
        // SDL_Log("IMG_Load failed: %s", IMG_GetError());
        return nullptr;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);

    if (!texture) {
        // SDL_Log("SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
        return nullptr;
    }

    return texture;
}