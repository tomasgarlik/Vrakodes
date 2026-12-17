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
#endif
// #define RETURN_ALL
inline void lh(std::string text){
    // text="[h] "+text;
    // log(text);
}
inline float get_heightmap_pixel(int x, int z, float x_shift=0.0f, float z_shift=0.0f) {
    #ifdef RETURN_ALL
    return 1.0f;
    #endif
    // 1. Ošetření posunu (shiftu)
    x += (int)x_shift;
    z += (int)z_shift;
    lh("p2");

    // 2. Korektní Wrap-around (místo fmodf)
    // Takhle se to dělá u intů pro mapy, co se opakují
    x %= MAP_SIZE; if (x < 0) x += MAP_SIZE;
    z %= MAP_SIZE; if (z < 0) z += MAP_SIZE;
    lh("p3");

    // 3. Totální jistota indexů (Clamp)
    int cx = x / CHUNK_SIZE;
    int cz = z / CHUNK_SIZE;
    lh("p4");

    if (!chunks[cz][cx]->loaded){
        lh("p5");

        if (!init_chunk(cz,cx,1)){
            lh("p6");
            return -1.0f;
        };
    }
    lh("p8");
    if (!chunks[cz][cx]->generated){
        lh("p8.5");
        gen_chunk(cz,cx);
    }
    lh("p8.almost9");
    
    // Tohle je ten kritický fix pro tvůj Segfault:
    if (cx >= CHUNKS_SIZE) cx = CHUNKS_SIZE - 1;
    if (cz >= CHUNKS_SIZE) cz = CHUNKS_SIZE - 1;
    lh("p9");

    int lx = x % CHUNK_SIZE;
    int lz = z % CHUNK_SIZE;
    lh("p10");
    
    return chunks[cz][cx]->heightmap[lz][lx];
}
inline float get_heightmap_height(float x, float z, float x_shift=0.0f, float z_shift=0.0f) {
    #ifdef RETURN_ALL
    return 1.0f;
    #endif
    int gx0 = (int)x;
    int gz0 = (int)z;

    // fx a fz MUSÍ být 0.0 až 1.0
    float fx = x - (float)gx0;
    float fz = z - (float)gz0;

    // Načteme 4 sousední body i PŘES HRANICE chunků
    float h1 = get_heightmap_pixel(gx0,     gz0, x_shift, z_shift);
    float h2 = get_heightmap_pixel(gx0 + 1, gz0, x_shift, z_shift);
    float h3 = get_heightmap_pixel(gx0,     gz0 + 1, x_shift, z_shift);
    float h4 = get_heightmap_pixel(gx0 + 1, gz0 + 1, x_shift, z_shift);

    float top = h1 * (1.0f - fx) + h2 * fx;
    float bottom = h3 * (1.0f - fx) + h4 * fx;
    return top * (1.0f - fz) + bottom * fz;
}
inline float mapgen_get_heightmap_height(float x, float z, float x_shift=0.0f, float z_shift=0.0f) {
    #ifdef RETURN_ALL
    return 1.0f;
    #endif
    if (selected_map==MAP_MOUNTAINMAP){
        return gen_mountains_pixel(x,z,false);
    }
    return get_heightmap_height(x,z);
}
inline void set_heightmap_height(int x, int z, float val) {
    #ifdef RETURN_ALL
    return;
    #endif
    x = fmodf(x, MAP_SIZE); 
    if (x < 0) x += MAP_SIZE;
    z = fmodf(z, MAP_SIZE); 
    if (z < 0) z += MAP_SIZE;
    if (x >= 0 && x < MAP_SIZE && z >= 0 && z < MAP_SIZE) {
        if (!chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->loaded){init_chunk(z / CHUNK_SIZE,x / CHUNK_SIZE,1);}
        chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->heightmap[z % CHUNK_SIZE][x % CHUNK_SIZE] = val;
    }
}
/* x and z are world space, not chunk coordinates*/
inline void set_chunk_permanency(int x, int z, bool permanent){
    #ifdef RETURN_ALL
    return;
    #endif
    x = fmodf(x, MAP_SIZE); 
    if (x < 0) x += MAP_SIZE;
    z = fmodf(z, MAP_SIZE); 
    if (z < 0) z += MAP_SIZE;
    if (x >= 0 && x < MAP_SIZE && z >= 0 && z < MAP_SIZE) {
        if (!chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->loaded){init_chunk(z / CHUNK_SIZE,x / CHUNK_SIZE,1);}
        chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->permanent = permanent;
    }
}
inline void set_chunk_tex_pres(int x, int z, int tex_pres){
    #ifdef RETURN_ALL
    return;
    #endif
    x = fmodf(x, MAP_SIZE); 
    if (x < 0) x += MAP_SIZE;
    z = fmodf(z, MAP_SIZE); 
    if (z < 0) z += MAP_SIZE;
    if (x >= 0 && x < MAP_SIZE && z >= 0 && z < MAP_SIZE) {
        if (!chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->loaded){init_chunk(z / CHUNK_SIZE,x / CHUNK_SIZE,1);}
        chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->tex_pres = tex_pres;
    }
}
inline int get_chunk_tex_pres(int x, int z){
    #ifdef RETURN_ALL
    return 1.0f;
    #endif
    x = fmodf(x, MAP_SIZE); 
    if (x < 0) x += MAP_SIZE;
    z = fmodf(z, MAP_SIZE); 
    if (z < 0) z += MAP_SIZE;
    if (x >= 0 && x < MAP_SIZE && z >= 0 && z < MAP_SIZE) {
        if (!chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->loaded){init_chunk(z / CHUNK_SIZE,x / CHUNK_SIZE,1);}
        return chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->tex_pres;
    }
    return -1;
}
inline void add_heightmap_height(int x, int z, float val) {
    #ifdef RETURN_ALL
    return;
    #endif
    lh("add heightmap height");
    x = fmodf(x, MAP_SIZE); 
    if (x < 0) x += MAP_SIZE;
    z = fmodf(z, MAP_SIZE); 
    if (z < 0) z += MAP_SIZE;
    if (x >= 0 && x < MAP_SIZE && z >= 0 && z < MAP_SIZE) {

        int cx = x / CHUNK_SIZE;
        int cz = z / CHUNK_SIZE;
        
        if (!chunks[cz][cx]->loaded){
            lh("5");

            if (!init_chunk(cz, cx, 1)){
                lh("6");
            };
            lh("7");
        }

        // Tady jsi měl v kódu "=" místo "+=", opravil jsem to:
        chunks[cz][cx]->heightmap[z % CHUNK_SIZE][x % CHUNK_SIZE] += val;
    }
    lh("add heightmap height done");

}
inline void set_heightmap_texture(int x, int z, int val) {
    #ifdef RETURN_ALL
    return;
    #endif
    x = fmodf(x, MAP_SIZE); 
    if (x < 0) x += MAP_SIZE;
    z = fmodf(z, MAP_SIZE); 
    if (z < 0) z += MAP_SIZE;
    if (x >= 0 && x < MAP_SIZE && z >= 0 && z < MAP_SIZE) {
        if (!chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->loaded){init_chunk(z / CHUNK_SIZE,x / CHUNK_SIZE,1);}
        chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->heightmap_tex[z % CHUNK_SIZE][x % CHUNK_SIZE] = val;
    }
}
inline uint8_t get_heightmap_texture(int x, int z, float x_shift=0.0f, float z_shift=0.0f) {
    // #ifdef RETURN_ALL
    // return 1.0f;
    // #endif

    x+=(int)x_shift;
    z+=(int)z_shift;

    x = fmodf(x, MAP_SIZE); 


    if (x < 0) x += MAP_SIZE;

    z = fmodf(z, MAP_SIZE); 
    if (z < 0) z += MAP_SIZE;
    if (x >= 0 && x < MAP_SIZE && z >= 0 && z < MAP_SIZE) {
        if (!chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->loaded){
            if (!init_chunk(z / CHUNK_SIZE,x / CHUNK_SIZE,1)){
                return 0;
            };
        }

        if (!chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->generated){
            gen_chunk(z / CHUNK_SIZE,x / CHUNK_SIZE);
        }
        return chunks[z / CHUNK_SIZE][x / CHUNK_SIZE]->heightmap_tex[z % CHUNK_SIZE][x % CHUNK_SIZE];
    }


    return 0;
}
