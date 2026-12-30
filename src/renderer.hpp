// #include "VKDR_1.hpp"
#include "function_definitions.h"
inline void setup_renderer(int width, int height){
    if (renderer==0){
        VKDR2_setup(width, height);
    } else if (renderer=1){
        VKDR2_setup(width, height);
    }
}
inline void render(){
    log("render");
    if (renderer==0){
        VKDR2_render();
    } else if (renderer==1){
        VKDR2_render();
    }
    log("render done");
}
inline void get_gl_info(){
    if (renderer==0){
        VKDR2_get_gl_info();
    } else if (renderer==1){
        VKDR2_get_gl_info();
    }
}
inline void makeStaticBuffers(chunk* c,std::vector<mesh> objects){
    if (renderer==0){
        VKDR2_MakeStaticBuffers(c,objects);
    } else if (renderer==1){
        VKDR2_MakeStaticBuffers(c,objects);
    }
}
inline void create_car_buffers(){
    if (renderer==1){
        VKDR2_CreateCarBuffers();
    }
}