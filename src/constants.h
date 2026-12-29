#define KRAT_ROT 0.012
#define HILL_SIZE 0.8f
#define HILL_NEPRESTNOST 0.2
#define ROUGH 0.9 
#define FYZ_PRES 30
#define CARKA 9
#define NU_OF_FO 1
#define SP 0.3
#define BPP 32
#define RC 0.4
#define GC 0.9
#define BC 1.0
#define FRIC 0.004
#define CHANGE_TEXTURE 5
#define TW 0.06
#define TH 0.1
#define STW 10
#define STH 10
#define VAHA 0.01
#define FAR_DISTANCE 100000
#define ROT_SPEED 300
#define FYZ_ROT_MIN 0.05
#define FYZ_ROT_SPEED 0.03
#define SPEED 0.02
#define TARGET_FPS 60
#define TIMEDELAY 1000/TARGET_FPS
#define FYZ_PRESTNOST 0.1
#define FYZ_PRESTNOST_ROT 0.1
#define EARTH_TOP 3
#define EARTH_FRONT 4
#define SAND_TOP 5
#define SAND_FRONT 6
#define FRONT 1 << 0
#define BACK 1 << 1
#define LEFT 1 << 2
#define RIGHT 1 << 3
#define TOP 1 << 4
#define BOTTOM 1 << 5
#define COVERED_SIZE 8
#define BLOCK_SIZE 1
#define MAX_PARTS 20000
#define CAR_MAX_VERTICES 1000000
#define CAR_MAX_POLY 1000000
#define MAX_WHEELS 100
#define DEBUG_JOINT_FORCE 7
#define DEBUG_JOINT_FORCE_PER_STIFFNESS 8
#define DEBUG_MODES 9
#define MAX_VEHICLES 1000
#define MENU_ANIMATION_SPEED 5000
#define MAX_ICONS 7
#define BLUR_SPEED 3.0f
#define MAX_COLLISION_BOXES 100000
#define CHUNK_SIZE 256
#define OBB_SUBCHUNK_FRACTION 16
#define SUBCHUNKS_SIZE CHUNK_SIZE/OBB_SUBCHUNK_FRACTION
#define CHUNK_SYSTEM
#define FPS_CHECK_INTERVAL 10000
#define POINT_PREDICTION 5.0f
#define MAX_ROADPARTS 100000
#define MAX_MAPS 4
#define PROCESS_COUNT 7
#define RENDER_PROCESS_COUNT 7
#define flotel float
#define flaot float
#define ATTRIBUTE_LB 1
#define ATTRIBUTE_RB 2
#define ATTRIBUTE_LF 3
#define ATTRIBUTE_RF 4
#define ATTRIBUTE_SS 5
#define ATTRIBUTE_LS 6
#define ATTRIBUTE_UP 7
#define ATTRIBUTE_ICJ 8
#define ATTRIBUTE_CJ 9
#define VERSION_TEXT "Version 1.4 alpha"
#define DEBUG_COLOR 0
#define DEBUG_SPHERE 1
#define DEBUG_CYLINDER 2
#define DEBUG_LINE 3
#define DEBUG_CUBE 4
#define DEBUG_MESH 5
#define NEAR_DISTANCE 0.1f    // Minimální vzdálenost pro vykreslování
#define ROAD_SUBDIVISIONS 3
#define CAM_CHANGE_TEXT_TIME 1000
#define MIN_REALTIME_FPS 15
#define MAX_GROUPS 10
// #define STARTPAUSELENGTH 15
// #define SIMULATION_FREQ 2400.0f
// #define TREE_QUALITY_DISTANCE 20
// #define MAP_SIZE 20000
// #define HUD_WIDTH 800
// #define HUD_HEIGHT 600
// #define WIDTH 1280
// #define HEIGHT 720
// #define HALF_PI 3.141592/2
// #define RAD_DEG 57.2957795131
// #define HD2 HEIGHT / 2
// #define WD2 WIDTH / 2

#define MENU_TYPE_NONE 0
#define MENU_TYPE_INTRO 1
#define MENU_TYPE_MAP_SELECTION 2
#define MENU_TYPE_CAR_SELECTION 3
#define MENU_TYPE_PAUSE 4
#define MENU_TYPE_SETTINGS 5

#define MINIMAP_SIZE 200

#define MAP_TESTMAP 0
#define MAP_REDMAP 1
#define MAP_MOUNTAINMAP 2
// #define LOGGING
// Barvy textu (Písmo)
#define BLACK      "\033[30m"
#define WHITE      "\033[37m"

// Barvy pozadí (Background)
#define BG_BLACK   "\033[40m"
#define BG_RED     "\033[41m"
#define BG_GREEN   "\033[42m"
#define BG_YELLOW  "\033[43m"
#define BG_BLUE    "\033[44m"
#define BG_MAGENTA "\033[45m"
#define BG_CYAN    "\033[46m"
#define BG_WHITE   "\033[47m"

#define RESET      "\033[0m"

#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"


#define OBJ_TREE_IDX 0
// #define OBJ__IDX
#define OBJ_CHALOUPKA_IDX 1
#define OBJ_HIGHTREE_IDX 2
#define OBJ_SMRK_IDX 3
#define OBJ_KLADY_IDX 4
#define OBJ_SMALLBUSH_IDX 5
#define OBJ_KOPRIVA_IDX 6
#define OBJ_RETARDER_IDX 7
#define OBJ_DEADBUSH_IDX 8

#define MAX_PROMILE 2.5f