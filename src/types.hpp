#include "vehicle_objects_json.hpp"
#include <atomic>
typedef struct { float w, x, y, z; } Vec4;
typedef struct Vec3 {
    float x=0.0f;
    float y=0.0f;
    float z=0.0f;
    
	Vec3 operator-() const {
        return Vec3{-x, -y, -z};
    }
	
    Vec3 operator-(const Vec3& v) const {
        return {x - v.x, y - v.y, z - v.z};
    }
    
    Vec3 operator+(const Vec3& v) const {
        return {x + v.x, y + v.y, z + v.z};
    }
    
    Vec3 operator*(float s) const {
        return {x * s, y * s, z * s};
    }
};
typedef struct { float x, y; } Vec2;
struct intVec2 {
	int x, y;

	auto operator<=>(const intVec2&) const = default;
};
typedef struct {
    float x;
    float y;
    float z;
	float oldx;
	float oldy;
	float oldz;
	float vx;
	float vy;
	float vz;
    float mass;
	float velocity;
    int group;
	int attribute;
	float accX, accY, accZ;
	bool collide;
	float friction;
    float dt_over_mass;
} point;
typedef struct {
	float x;
	float y;
	float z;
	float nx;
	float ny;
	float nz;
	int fyz_ref_points[4];
	Vec3 fyz_ref_offsets[4];
	float weights[6]; //will be used as default xyz if used in a wheel
	float height_offset;
	float blend_factor;
	int group;
	float u;
	float v;
	Vec3 relative_offset;  // Offset from reference point in local space
} car_vertex;
typedef struct {
	float x;
	float y;
	float z;
    float nx;
    float ny;
    float nz;
	float u;
	float v;
} vertex;
typedef struct {
	int vertices[3];
	float nx;
	float ny;
	float nz;
	int group;
} face;
typedef struct {
    uint16_t p1;
    uint16_t p2;
    float stiffness;
    float damping;
	float rest_len;
} joint_core;
typedef struct {
	uint8_t attribute;
    uint8_t group;
	bool snap;
	bool clamped; //not removing for optimalization, also will be used as a spacer
    float elastic_margin;
	float default_rest_len;
} joint_extra;
typedef struct {
	int p;
	float radius;
	int target;
} ball;
typedef struct {
    int idx[4];
	int group;
} tetrahedron;


#pragma once

// Pomocná krabička pro jeden paprsek z těch 8 raycastů.
// Ukládáme si ji v 480Hz kroku, abychom v rychlém 1500Hz substepu nemuseli znova raycastovat.
struct TireRayHit {
    bool  hit         = false;              // true = paprsek narazil do země, false = kolo je v tomhle místě ve vzduchu
    Vec3  contactPoint= {0.0f, 0.0f, 0.0f}; // přesný bod v 3D světě, kde se guma dotkla země
    Vec3  normal      = {0.0f, 1.0f, 0.0f}; // směr kolmo nahoru od země (např. sklon kopce nebo obrubníku)
    Vec3  rayDir      = {0.0f, -1.0f, 0.0f};// směr, kterým tenhle konkrétní paprsek střílel ze středu kola
    float surfaceGrip = 1.0f;               // jak moc klouže povrch pod paprskem (1.0 = asfalt, 0.6 = hlína, 0.2 = led)
};

struct wheel {
    // =========================================================================
    // 1. DATA Z TVÉHO JSONU (nastaví se při načtení auta)
    // =========================================================================
    
    // Rozměry a váha
    float radius            = 0.40f;      // [m] poloměr celé pneumatiky od středu po běhoun
    float rimRadius         = 0.28f;      // [m] poloměr samotného kovového ráfku (rozdíl radius - rimRadius je výška gumy)
    float mass              = 18.0f;      // [kg] váha celého kola (rozdělí se mezi uzly těhlice, aby auto mělo neodpruženou váhu)

    // Tlak a pružení gumy + ráfku
    float pressure          = 32.0f;      // [PSI] aktuální tlak v gumě (když dáš 0.0, guma je proražená a jedeš po ráfku)
    float refPressure       = 32.0f;      // [PSI] normální tlak, pro který platí číslo tireStiffness níž
    float tireStiffness     = 170000.0f;  // [N/m] jak tvrdá je samotná guma (čím víc, tím míň se promáčkne)
    float damping           = 0.75f;       // [0..1] tlumení gumy (aby kolo neskákalo jak basketbalový míč; 0.8 = 80 % tlumení)
    float rimStiffness      = 800000.0f;  // [N/m] tvrdost kovového ráfku, když gumu promáčkneš až na doraz (nebo ji píchneš)
    float rimDamping        = 4500.0f;    // [N*s/m] tlumení nárazu, když ráfek třískne o zem

    // Přilnavost (jak moc kolo drží na silnici vs. driftuje)
    float gripMu            = 1.0f;      // [-] základní přilnavost gumy (1.0 = normální auto, 1.5 = závodní slicky)
    float rimGripMu         = 0.35f;      // [-] přilnavost holého ráfku, když píchneš gumu (klouže a jiskří!)
    float pacejkaB          = 8.0f;      // [-] jak rychle guma „chytne“ při lehkém otočení volantu (víc = ostřejší řízení)
    float pacejkaC          = 1.5f;      // [-] jak moc spadne grip ve smyku (menší = plynulý drift, větší = utrhne se jak na ledě)
    float loadSensitivity   = 0.06f;      // [-] malá korekce: když na kolo zatlačí dvojnásobná váha, grip nestoupne úplně 2x
    float rollingResistance = 0.015f;     // [-] valivý odpor (jak moc guma sama brzdí auto, když nedržíš plyn)

    // Nastavení raycast paprsků
    int   rayCount          = 8;          // kolik paprsků střílí dolů (8 je super kompromis mezi přesností a rychlostí)
    float rayArcAngle       = 120.0f;     // [stupně] jak široký vějíř paprsků míří k zemi (120° = od -60° dopředu po +60° dozadu)

    // Napojení na uzly tvého softbody auta
    int   p1          = 0;         // index 1. uzlu na ose kola (jedna strana náboje/těhlice)
    int   p2          = 1;         // index 2. uzlu na ose kola (druhá strana náboje/těhlice)
    int   pTop        = 2;         // index horního uzlu nad kolem (jen aby kód poznal, kde má auto podběh a kde je zem)


    // =========================================================================
    // 2. DOPOČÍTANÉ HODNOTY PŘI STARTU (spočítá se 1x v initWheel, šetří CPU)
    // =========================================================================
    
    float width             = 0.24f;      // [m] šířka běhounu — spočítá se automaticky jako vzdálenost mezi nodeHub1 a nodeHub2
    float inertia           = 1.82f;      // [kg*m^2] setrvačnost rotace — spočítá se jako 0.5 * mass * radius^2 (jak těžké je kolo roztočit)
    float tireDampingAbs    = 2880.0f;    // [N*s/m] reálné tlumení převedené z tvého damping (0.8) a hmotnosti kola
    float restHubLength     = 0.24f;      // [m] původní délka mezi nodeHub1 a nodeHub2 (pro kontrolu, jestli se těhlice neroztrhla)


    // =========================================================================
    // 3. ŽIVÝ STAV ZA BĚHU SIMULACE (mění se v každém 480Hz / 1500Hz kroku)
    // =========================================================================

    // Rotace kola (pro fyziku tření i pro točení 3D modelu na obrazovce)
    float angularVelocity   = 0.0f;       // [rad/s] jak rychle se kolo právě točí kolem své osy (omega)
    float rotationAngle     = 0.0f;       // [rad] o kolik je kolo právě otočené (0 až 2*PI — tímhle otáčíš 3D mesh kola)

    // Vstup od hráče
    float brakeTorque       = 0.0f;       // [N*m] jak moc hráč drží brzdu / ručku (0 = nebrzdí, např. 2000 = plné brzdy)

    // Aktuální báze (směry kola v 3D světě spočítané z nodeHub1, nodeHub2 a nodeHubTop)
    Vec3  hubCenter         = {0.0f, 0.0f, 0.0f}; // přesný střed kola (průměr nodeHub1 a nodeHub2)
    Vec3  axleDir           = {1.0f, 0.0f, 0.0f}; // směr osy otáčení kola (jednotkový vektor z nodeHub1 do nodeHub2)
    Vec3  forwardDir        = {0.0f, 0.0f, 1.0f}; // směr dopředu (tečna k zemi ve směru jízdy)
    Vec3  downDir           = {0.0f, -1.0f, 0.0f};// směr dolů k asfaltu (střed vějíře raycastů)

    // Mezipaměť z 480Hz raycastů (čte ji rychlý 1500Hz substep)
    static constexpr int MAX_RAYS = 16;   // pevný limit pole, ať v hot-loopu neděláš pomalý std::vector
    TireRayHit rayHits[MAX_RAYS];         // výsledky všech 8 paprsků z posledního 480Hz kroku
    int   activeContacts    = 0;          // kolik paprsků z těch 8 se zrovna dotýká země (0 = auto letí ve vzduchu)

    // Info pro efekty, zvuk a poškození (aby hra věděla, kdy pouštět kouř a jiskry)
    float currentLoad       = 0.0f;       // [N] jakou silou zrovna auto tlačí tímhle kolem na zem
    float slipRatio         = 0.0f;       // [-] podélný prokluz (když zabrzdíš smykem, vyskočí nahoru -> pískání gum)
    float slipAngle         = 0.0f;       // [rad] boční úhel driftu (když letíš bokem -> kouř od kol)
    bool  onRim             = false;      // true = guma je píchlá nebo proražená na doraz -> pouštěj jiskry od ráfku!


	int vertex_first=0; //index of the first car_vertex of this wheels mesh
	int vertex_last=0; // -||- last
};
struct volant {
    int p1=0;
    int p2=0;
    int pRef=0;
    int vertex_first=0;
    int vertex_last=0;
    bool exists=false;
    float sensetivity=1.0f;
};
struct PlayerInput {
    std::atomic<float> volant_pos{0.0f};
    std::atomic<float> engine_force{0.0f};
    std::atomic<bool> rucka{false};
};
typedef struct {
	point points[MAX_PARTS];
	joint_core joints_core[MAX_PARTS];
	joint_extra joints_extra[MAX_PARTS];
	face col_faces[MAX_PARTS];
	ball balls[MAX_PARTS];
	std::vector<vehicle_object> vehicle_objects;
	car_vertex vertices[CAR_MAX_VERTICES];
	face faces[CAR_MAX_POLY];
	wheel wheels[MAX_WHEELS];
	int wheels_count;
	int faces_count;
	int vertices_count; //including wheels
	int body_vertices_count; //doesnt include wheels, only the vertices of G0-G...
	bool outlines;
	int crs;
	float pos_x;
	float pos_y;
	float pos_z;
	float oldx;
	float oldy;
	float oldz;
	float velocity;
	float rot_x;
	float rot_y;
	float rot_z;
	float volant_pos=0.0f;
	float engine_force=0.0f;
	float breaking_score;
	int points_count;
	int joints_count; //all joints including snapped ones
	int active_joints_count; //joints that are not snapped
	int icj_count;
	int col_faces_count;
	int balls_count;
	int wheel_LB;
	int wheel_RB;
	int wheel_LF;
	int wheel_RF;
	GLuint texture;
	GLuint roughness;
	int deformation_system;
	float sound_divider;
	tetrahedron* tetrahedra;
	int tetrahedra_count;
	int deformation_method;

	float engine_power=200.0f;
	int steering_type=0;
	float max_steer=0.2f;
	float steer_speed=1.0f;
	char name[64];
	float niceni=0.0;
	GLuint vbo;
	GLuint vao;
	Vec3 v3rd={-3.5, 1.5};
	Vec3 vcab={0.5, 0.2};
	int spawn_type=0;
	int up_point=0;
	int volumes_count;
	std::vector<float> point_strain;
	std::vector<unsigned int> point_strain_joint_count;
	std::vector<float> vertex_strain;
	float bound;
	float bounds_min_x;
	float bounds_min_y;
	float bounds_min_z;
	float bounds_max_x;
	float bounds_max_y;
	float bounds_max_z;
	float force_clamp=50000.0f;
	float x_shift=0.0f;
	float z_shift=0.0f;
	bool flat_shading=true;
    Vec3 debug_last_poses[MAX_PARTS]={};
    volant volant={};
    int vbo_faces_capacity = 0;
    bool rucka=false;
} cardata;
typedef struct {
	float sx;
	float sy;
	float sz;
	float ex;
	float ey;
	float ez;
	float rx;
	float ry;
	float rz;

	float cx, cy, cz;
    float hx, hy, hz;
    float cosY, sinY, cosX, sinX, cosZ, sinZ;

	float friction;

	
	float m0, m1, m2;
    float m3, m4, m5;
    float m6, m7, m8;

	float im0, im1, im2;
    float im3, im4, im5;
    float im6, im7, im8;

    float max_r;
    bool center_entered=false;
    bool matrix_entered = false;
} collision_box;
struct ObjVertex { float x,y,z; };
struct ObjUV     { float u,v; };
struct ObjNormal { float x,y,z; };
struct ObjFace {
    int v[3];
    int vt[3];
    int vn[3];
};
typedef struct {
	int x;
	int y;
	float h;
	int group;
} roadpoint;
typedef struct {
	int p1;
	int p2;
	float width;
	int subdivisions;
} roadpart;
struct RoadDebugTriangle {
    Vec3 a;
    Vec3 b;
    Vec3 c;
};

struct RoadDebugSegment {
    Vec3 a;
    Vec3 b;
};
struct mesh {
	std::vector<ObjVertex> vertices;
	std::vector<ObjNormal> normals;
	std::vector<ObjUV> uvs;
	std::vector<ObjFace> faces;
	unsigned int texture;
	unsigned int texture_type;
	float x;
	float y;
	float z;
	bool castShadow;
	bool lod_hide=false;
	mesh() : texture(0), texture_type(0), x(0.0f), y(0.0f), z(0.0f), castShadow(true) {}
};
struct MeshBuffer {
    GLuint vbo = 0;
    GLuint vao = 0;
    GLuint ebo = 0;
    GLsizei indexCount = 0;
    GLuint textureID = 0;
    GLuint roughnessID = 0;
    GLuint metallicID = 0;
    GLuint specularID = 0;
    GLuint normalID = 0;
    bool castsShadow = true;
	GLuint vertexCount = 0; //not used
};
typedef struct {
	std::vector<collision_box> collision_boxes;
} obb_subchunk;
typedef struct {
	std::vector<int> objects={};
	std::vector<Vec3> object_poses={};
	std::vector<Vec3> object_rots={};
    std::vector<std::vector<float>> heightmap={};
	std::vector<std::vector<uint8_t>> heightmap_tex={};
	std::vector<mesh> static_objects={};
	std::vector<MeshBuffer> staticBuffers={};
	obb_subchunk obb_subchunks[SUBCHUNKS_SIZE][SUBCHUNKS_SIZE]={};
	int lod=0;
	int magic = 0xDEADBEEF;
	bool loaded=false;
	bool generated=false;
	bool permanent=false;
	int pres=1;
	int tex_pres=1;
	bool shall_render=true; //false if the chunk is behind the camera and shoud not be rendered
	int ter_x=0;
	int ter_z=0;
	float min=0.0f;
	float max=10000000.0f;
} chunk;
struct TerrainVertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
};
struct TerrainChunk {
    GLuint vbo;
    GLuint ebo;
    GLsizei indexCount;
};
inline TerrainChunk terrainChunks[10];
struct RoadTarget {
    Vec3 start;
    Vec3 end;
};
typedef struct {
    int type;
    std::vector<float> data;
} debug_obj;
struct Candidate {
	Vec3 pos;
	float last_angle;
	float total_score;
	std::vector<Vec3> path; // steps taken so far in this lookahead
}; //old candidate struct
typedef struct {
    std::string path;              // Cesta ke složce
    std::string name;              // Název auta / kategorie
    SDL_Surface* icon = nullptr;   // Načtená ikona
    bool is_category = false;      // True, pokud je to kategorie
    int selected_skin = 1;
    std::vector<int> skin_variants;
    std::vector<SDL_Surface*> skin_icons;
    
    // Indexy aut, která patří do této kategorie (odkazují do vektoru menu_items)
    std::vector<int> sub_items;
} MenuNode;
struct FlatCandidate {
    int x, y;
    float height;
    float variance; // Čím nižší, tím rovnější
};
struct RoadTask {
    Vec3 start;
    Vec3 end;
};
struct OBBHit {
    bool  hit       = false;
    Vec3  surfPoint = {0.0f, 0.0f, 0.0f}; // bod na povrchu boxu ve World Space
    Vec3  normal    = {0.0f, 1.0f, 0.0f}; // normála stěny ve World Space
    int   hitAxis   = 1;                    // 0 = lokální X, 1 = lokální Y (strop/podlaha), 2 = lokální Z
    float friction  = 0.0f;                 // b.friction z boxu
    const collision_box* box = nullptr;     // odkaz na trefený box (pro resolve)
};
struct ChunkLoadTask {
    int cz, cx;       // warpnute indexy (do chunks[][] a chunks_with_static_buffers)
    int ccz, ccx;     // ne-warpnute souradnice sveta (presne jako v puvodnim volani update_static_objects_chunk)
    int target_lod;
};

struct ChunkReloadTask {
    int cz, cx;       // warpnute indexy
    int ccz, ccx;       // warpnute indexy
    int target_lod;
};

struct StaticObjectsPlan {
    std::vector<std::pair<int, int>> to_unload; // (cz, cx) - warpnute
    std::vector<ChunkReloadTask>     to_reload;
    std::vector<ChunkLoadTask>       to_load;

    void clear() {
        to_unload.clear();
        to_reload.clear();
        to_load.clear();
    }

    bool empty() const {
        return to_unload.empty() && to_reload.empty() && to_load.empty();
    }
	int remaining() const {
        return (int)(to_unload.size() + to_reload.size() + to_load.size());
    }
};
struct PostProcessEffects {
    bool show_fx = false;

    // =========================================================
    // 1. OMAMNÉ LÁTKY (vstupy pro UI)
    // =========================================================
    float drunk_intensity     = 0.0f;   // Alkohol (0.0 .. 2.5 promile)
    float max_promile         = 2.5f;

    float lsd_amount          = 0.0f;   // LSD (0.0 .. 250.0 µg)

    float thc_amount          = 0.0f;   // THC / Konopí (0.0 .. 1.0)
    float stimulant_amount    = 0.0f;   // Stimulanty: kokain / pervitin (0.0 .. 1.0)
    float sedative_amount     = 0.0f;   // Opiáty / tlumivé léky / únava (0.0 .. 1.0)
    float dissociative_amount = 0.0f;   // Disociativa: ketamin / N2O (0.0 .. 1.0)
    float deliriant_amount    = 0.0f;   // Delirogeny / horečka / otrava (0.0 .. 1.0)


    // Maxima pro přepočet do rozsahu 0.0 .. 1.0 pro shader
    float max_lsd          = 250.0f;
    float max_thc          = 50.0f;
    float max_stimulant    = 150.0f;
    float max_sedative     = 200.0f;
    float max_dissociative = 200.0f;
    float max_deliriant    = 100.0f;


    // =========================================================
    // 2. ZRAKOVÉ VADY (vstupy pro UI)
    // =========================================================
    float myopia              = 0.0f;   // Krátkozrakost (0.0 .. 1.0)
    float hyperopia           = 0.0f;   // Dalekozrakost (0.0 .. 1.0)
    float astigmatism         = 0.0f;   // Astigmatismus (0.0 .. 1.0)
    float astigmatism_deg     = 45.0f;  // Úhel astigmatismu (0.0 .. 180.0 °)

    float protanopia          = 0.0f;   // Barvoslepost: červená (0.0 .. 1.0)
    float deuteranopia        = 0.0f;   // Barvoslepost: zelená (0.0 .. 1.0)
    float tritanopia          = 0.0f;   // Barvoslepost: modrá (0.0 .. 1.0)
    float achromatopsia       = 0.0f;   // Úplná barvoslepost / ČB (0.0 .. 1.0)

    // =========================================================
    // 3. VYPOČÍTANÉ HODNOTY PRO SHADER (plní updatePostProcessEffects)
    // =========================================================
    float color_matrix[9]     = { 1,0,0, 0,1,0, 0,0,1 };
    float wave_amp            = 0.0f;   // LSD duhové vlny
    float sway_amp            = 0.0f;   // Bimbání a vlnění obrazu (alkohol, THC)
    float double_vision       = 0.0f;   // Dvojité vidění a aberace (alkohol)
    float jitter_amp          = 0.0f;   // Rychlý mikrotřes (stimulanty, delirogeny)
    float lens_warp           = 0.0f;   // >0 rybí oko (THC), <0 tunelové prohnutí (ketamin)
    float tunnel_vignette     = 0.0f;   // Tunelové vidění (stimulanty)
    float eyelid_close        = 0.0f;   // Zavírající se víčka (opiáty / únava)
    float grain_amp           = 0.0f;   // Šum a temné záblesky (delirogeny / horečka)
    float exposure_mult       = 1.0f;   // Násobič jasu (stimulanty vs. sedativa)
    float trail_intensity     = 0.0f;   // Síla motion bluru v fboAccum (0.0 .. 1.0)

    float eff_myopia          = 0.0f;   // Výsledná krátkozrakost (vada + drogy)
    float eff_hyperopia       = 0.0f;   // Výsledná dalekozrakost (vada + drogy)
    float eff_astigmatism     = 0.0f;   // Výsledný astigmatismus
};
struct debuginfostruct {
    bool hide_group[MAX_GROUPS]={};
    int mode=0;
    float joint_rendered_thickness=0.01;
    float obb_rendered_thickness=0.05;
    float motion_amp=20.0f;
    bool enable_motion_amp=false;
    std::atomic<bool> debug_enabled{false};
};
struct editorObject {
    std::string name = "";
    std::string type;
    Vec3 pos;
    Vec3 rot;
    Vec3 size;
    int texture = 0;
    float friction = 0.5f;
    bool cast_shadow = true;   // + pro cube
    intVec2 start;
    intVec2 end;
    intVec2 slope_y;           // + pro slope (start y, end y)
    int count = 0;
    int segments = 0;          // u loop slouží jako steps
    float angle = 0.0f;
    float start_angle = 0.0f;  // + pro ramp
    float width = 0.0f;
    float thickness = 0.0f;    // + pro loop
    float length = 0.0f;
    int model_id = 0;
    std::vector<collision_box> obbs={};
    bool has_ab = false;
    Vec3 ab_a = { 0.0f, 0.0f, -2.0f };
    Vec3 ab_b = { 0.0f, 0.0f,  2.0f };
};
struct carrenderdata {
    Vec3 points[MAX_PARTS];
    joint_core joints_core[MAX_PARTS];
    joint_extra joints_extra[MAX_PARTS];
    float pos_x;
	float pos_y;
	float pos_z;
    float velocity;
    float breaking_score;
};
struct carsTripplebuffer {
    std::vector<carrenderdata> cars[3];
    std::atomic<bool> has_new_data{false};
    std::atomic<int> ready_idx{0};
    int fysics_idx=1;
    int render_idx=2;
    std::atomic<bool> fyz_paused{false};
    std::atomic<bool> pause_requested{false};
    std::atomic<float> slomo_slowness{1.0f};
    std::atomic<float> nestiham_factor{1.0f};
    std::atomic<bool> fyz_stop{false};
};
struct PhysicsWorkerState {
    std::atomic<int> begin{0};
    std::atomic<int> end{0};
    std::atomic<bool> ready{false};
    std::atomic<bool> finished{true};
    std::atomic<bool> stop{false};
};