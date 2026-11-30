#pragma once
#include "raylib.h"
#include "raymath.h"
#include <vector>

// Surface material ids understood by the lit shader (see shaders.h).
enum Mat {
    M_PAINT = 0, M_STEEL = 1, M_CONCRETE = 2, M_CONTAINER = 3, M_GRATE = 4, M_ROCK = 5,
    M_LEAVES = 6, M_WOOD = 7, M_WATER = 8, M_WATERFALL = 9, M_WINDOWS = 10, M_SKIN = 11,
    M_HAZARD = 13, M_EMISSIVE = 12, M_METAL = 14, M_LEOPARD = 15, M_FABRIC = 16,
    M_CONVEYOR = 17, M_ICE = 18, M_LAVA = 19, M_SNOWROCK = 20, M_BASALT = 21
};
enum MeshId { MESH_CUBE, MESH_SPHERE, MESH_GEM, MESH_CYLINDER, MESH_CONE, MESH_COUNT };

struct DrawCmd {
    int mesh;
    Matrix transform;
    Vector3 color;
    int mat;
    float emissive;
    Vector3 size;      // box size for edge bevel shading (0 = none)
    float flash;
    bool castShadow;
};

struct PointLight { Vector3 pos; float radius; Vector3 color; float intensity; };

enum ParticleBlend { P_ADD, P_ALPHA };
struct Particle {
    Vector3 pos, vel;
    Vector3 color;
    float life, maxLife, size, endSize, gravity, drag;
    int blend;
    bool cube;     // lit debris cube rather than a glowing billboard
    Vector3 spin;
    Vector3 angle;
};

// Everything that defines how a stage is lit and graded.
struct StageLook {
    Vector3 skyTop, skyHorizon, sunColor, skyAmb, groundAmb, fogColor;
    Vector3 sunDir;          // direction the sunlight travels
    Vector2 sunScreen;       // sun/moon position on screen (0..1)
    float sunSize, stars, clouds, fogDensity, exposure, bloom;
    Vector3 skySun;          // colour of the sky disc
    Vector3 grade;
};

class Renderer {
public:
    bool init(int width, int height);
    void shutdown();
    void resize(int width, int height);

    void begin();
    // Draw primitives. `m` is the full model transform (unit mesh -> world).
    void draw(int mesh, Matrix m, Vector3 color, int mat, float emissive = 0, float flash = 0, bool shadow = true);
    // Axis-aligned or transformed box with bevel shading.
    void box(Vector3 center, Vector3 size, Vector3 color, int mat, float emissive = 0, float flash = 0, bool shadow = true);
    void boxM(Matrix parent, Vector3 center, Vector3 size, Vector3 rotDeg, Vector3 color, int mat, float emissive = 0, float flash = 0);
    void shape(int mesh, Matrix parent, Vector3 center, Vector3 size, Vector3 rotDeg, Vector3 color, int mat, float emissive = 0, float flash = 0);
    void light(Vector3 pos, float radius, Vector3 color, float intensity);
    void water(Vector3 center, Vector2 size, Vector3 color, int mat = M_WATER);

    void emit(const Particle& p);
    void updateParticles(float dt);
    void clearParticles() { particles.clear(); }

    void render(const Camera3D& cam, const StageLook& look, float time, float camX, float hurt, float slowmo);
    int width() const { return w; }
    int height() const { return h; }

private:
    int w = 0, h = 0;
    Shader lit{}, depth{}, sky{}, bright{}, blur{}, post{}, particle{};
    Mesh meshes[MESH_COUNT]{};
    Matrix meshFix[MESH_COUNT]{};
    Mesh waterMesh{};
    Material litMat{}, depthMat{};
    RenderTexture2D scene{}, bloomA{}, bloomB{}, bloomC{}, bloomD{}, shadow{};
    Texture2D softDot{};
    int shadowRes = 2048;
    std::vector<DrawCmd> cmds;
    std::vector<PointLight> lights;
    std::vector<Particle> particles;
    struct WaterCmd { Vector3 c; Vector3 color; int mat; };
    std::vector<WaterCmd> waters;
    // uniform locations
    int uMatId = -1, uEmissive = -1, uPartSize = -1, uFlash = -1, uViewPos = -1, uSunDir = -1, uSunColor = -1;
    int uSkyAmb = -1, uGroundAmb = -1, uFogColor = -1, uFogDensity = -1, uTime = -1, uLightVP = -1;
    int uShadowMap = -1, uShadowRes = -1, uLightCount = -1, uLightPos = -1, uLightCol = -1, uTimeV = -1, uMatIdV = -1;

    void loadTargets();
    void unloadTargets();
    void drawList(bool shadowPass);
    void drawParticles(const Camera3D& cam);
    void fullscreen(RenderTexture2D& dst, Shader& sh, Texture2D src, int dw, int dh);
};

Matrix trs(Vector3 pos, Vector3 rotDeg, Vector3 scale);
Matrix joint(Matrix parent, Vector3 pivot, Vector3 rotDeg);
Vector3 rgb(int r, int g, int b);
