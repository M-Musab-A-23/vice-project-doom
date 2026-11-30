#include "renderer.h"
#include "rlgl.h"
#include "shaders.h"
#include <algorithm>
#include <cmath>

Vector3 rgb(int r, int g, int b) { return {r / 255.0f, g / 255.0f, b / 255.0f}; }

Matrix trs(Vector3 pos, Vector3 rotDeg, Vector3 scale) {
    Matrix s = MatrixScale(scale.x, scale.y, scale.z);
    Matrix r = MatrixRotateXYZ({rotDeg.x * DEG2RAD, rotDeg.y * DEG2RAD, rotDeg.z * DEG2RAD});
    return MatrixMultiply(MatrixMultiply(s, r), MatrixTranslate(pos.x, pos.y, pos.z));
}

Matrix joint(Matrix parent, Vector3 pivot, Vector3 rotDeg) {
    Matrix r = MatrixRotateXYZ({rotDeg.x * DEG2RAD, rotDeg.y * DEG2RAD, rotDeg.z * DEG2RAD});
    return MatrixMultiply(MatrixMultiply(r, MatrixTranslate(pivot.x, pivot.y, pivot.z)), parent);
}

static Color toColor(Vector3 c) {
    auto f = [](float v) { return (unsigned char)(std::min(std::max(v, 0.0f), 1.0f) * 255.0f + 0.5f); };
    return {f(c.x), f(c.y), f(c.z), 255};
}

// Floating-point colour target with an attached depth buffer, for HDR rendering.
static RenderTexture2D loadHDR(int w, int h, bool withDepth) {
    RenderTexture2D t{};
    t.id = rlLoadFramebuffer();
    if (!t.id) return t;
    rlEnableFramebuffer(t.id);
    t.texture.id = rlLoadTexture(nullptr, w, h, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16, 1);
    t.texture.width = w; t.texture.height = h; t.texture.mipmaps = 1;
    t.texture.format = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    rlFramebufferAttach(t.id, t.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    if (withDepth) {
        t.depth.id = rlLoadTextureDepth(w, h, true);
        t.depth.width = w; t.depth.height = h; t.depth.format = 19; t.depth.mipmaps = 1;
        rlFramebufferAttach(t.id, t.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    }
    rlFramebufferComplete(t.id);
    rlDisableFramebuffer();
    SetTextureFilter(t.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(t.texture, TEXTURE_WRAP_CLAMP);
    return t;
}

static RenderTexture2D loadShadowMap(int size) {
    RenderTexture2D t{};
    t.id = rlLoadFramebuffer();
    t.texture.width = size; t.texture.height = size;
    if (t.id) {
        rlEnableFramebuffer(t.id);
        t.depth.id = rlLoadTextureDepth(size, size, false);
        t.depth.width = size; t.depth.height = size; t.depth.format = 19; t.depth.mipmaps = 1;
        rlFramebufferAttach(t.id, t.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
        rlFramebufferComplete(t.id);
        rlDisableFramebuffer();
    }
    return t;
}

static void unloadTarget(RenderTexture2D& t) {
    if (!t.id) return;
    if (t.texture.id) rlUnloadTexture(t.texture.id);
    if (t.depth.id) rlUnloadTexture(t.depth.id);
    rlUnloadFramebuffer(t.id);
    t = RenderTexture2D{};
}

bool Renderer::init(int width, int height) {
    w = width; h = height;
    lit = LoadShaderFromMemory(LIT_VS, LIT_FS);
    depth = LoadShaderFromMemory(DEPTH_VS, DEPTH_FS);
    sky = LoadShaderFromMemory(SCREEN_VS, SKY_FS);
    bright = LoadShaderFromMemory(SCREEN_VS, BRIGHT_FS);
    blur = LoadShaderFromMemory(SCREEN_VS, BLUR_FS);
    post = LoadShaderFromMemory(SCREEN_VS, POST_FS);
    particle = LoadShaderFromMemory(PARTICLE_VS, PARTICLE_FS);
    if (!IsShaderValid(lit) || !IsShaderValid(post)) return false;
    lit.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocation(lit, "matModel");
    lit.locs[SHADER_LOC_MATRIX_NORMAL] = GetShaderLocation(lit, "matNormal");
    uMatId = GetShaderLocation(lit, "matId");
    uEmissive = GetShaderLocation(lit, "emissive");
    uPartSize = GetShaderLocation(lit, "partSize");
    uFlash = GetShaderLocation(lit, "flash");
    uViewPos = GetShaderLocation(lit, "viewPos");
    uSunDir = GetShaderLocation(lit, "sunDir");
    uSunColor = GetShaderLocation(lit, "sunColor");
    uSkyAmb = GetShaderLocation(lit, "skyAmb");
    uGroundAmb = GetShaderLocation(lit, "groundAmb");
    uFogColor = GetShaderLocation(lit, "fogColor");
    uFogDensity = GetShaderLocation(lit, "fogDensity");
    uTime = GetShaderLocation(lit, "time");
    uLightVP = GetShaderLocation(lit, "lightVP");
    uShadowMap = GetShaderLocation(lit, "shadowMap");
    uShadowRes = GetShaderLocation(lit, "shadowRes");
    uLightCount = GetShaderLocation(lit, "lightCount");
    uLightPos = GetShaderLocation(lit, "lightPos");
    uLightCol = GetShaderLocation(lit, "lightCol");

    meshes[MESH_CUBE] = GenMeshCube(1, 1, 1);
    meshes[MESH_SPHERE] = GenMeshSphere(0.5f, 14, 18);
    meshes[MESH_GEM] = GenMeshSphere(0.5f, 3, 6);
    meshes[MESH_CYLINDER] = GenMeshCylinder(0.5f, 1, 14);
    meshes[MESH_CONE] = GenMeshCone(0.5f, 1, 12);
    for (int i = 0; i < MESH_COUNT; i++) meshFix[i] = MatrixIdentity();
    meshFix[MESH_CYLINDER] = MatrixTranslate(0, -0.5f, 0);
    meshFix[MESH_CONE] = MatrixTranslate(0, -0.5f, 0);
    waterMesh = GenMeshPlane(320, 140, 160, 70);

    litMat = LoadMaterialDefault(); litMat.shader = lit;
    depthMat = LoadMaterialDefault(); depthMat.shader = depth;

    Image dot = GenImageGradientRadial(64, 64, 0.0f, WHITE, {255, 255, 255, 0});
    softDot = LoadTextureFromImage(dot);
    UnloadImage(dot);
    SetTextureFilter(softDot, TEXTURE_FILTER_BILINEAR);
    GenTextureMipmaps(&softDot);

    loadTargets();
    shadow = loadShadowMap(shadowRes);
    cmds.reserve(4096);
    particles.reserve(4096);
    return scene.id != 0 && shadow.id != 0;
}

void Renderer::loadTargets() {
    scene = loadHDR(w, h, true);
    bloomA = loadHDR(std::max(1, w / 2), std::max(1, h / 2), false);
    bloomB = loadHDR(std::max(1, w / 2), std::max(1, h / 2), false);
    bloomC = loadHDR(std::max(1, w / 6), std::max(1, h / 6), false);
    bloomD = loadHDR(std::max(1, w / 6), std::max(1, h / 6), false);
}

void Renderer::unloadTargets() {
    unloadTarget(scene); unloadTarget(bloomA); unloadTarget(bloomB); unloadTarget(bloomC); unloadTarget(bloomD);
}

void Renderer::resize(int width, int height) {
    if (width == w && height == h) return;
    if (width < 16 || height < 16) return;
    w = width; h = height;
    unloadTargets(); loadTargets();
}

void Renderer::shutdown() {
    unloadTargets(); unloadTarget(shadow);
    for (auto& m : meshes) UnloadMesh(m);
    UnloadMesh(waterMesh);
    UnloadTexture(softDot);
    UnloadShader(lit); UnloadShader(depth); UnloadShader(sky); UnloadShader(bright);
    UnloadShader(blur); UnloadShader(post); UnloadShader(particle);
}

void Renderer::begin() { cmds.clear(); lights.clear(); waters.clear(); }

void Renderer::draw(int mesh, Matrix m, Vector3 color, int mat, float emissive, float flash, bool castShadow) {
    cmds.push_back({mesh, MatrixMultiply(meshFix[mesh], m), color, mat, emissive, {0, 0, 0}, flash, castShadow});
}

void Renderer::box(Vector3 c, Vector3 s, Vector3 color, int mat, float emissive, float flash, bool castShadow) {
    cmds.push_back({MESH_CUBE, trs(c, {0, 0, 0}, s), color, mat, emissive, s, flash, castShadow});
}

void Renderer::boxM(Matrix parent, Vector3 c, Vector3 s, Vector3 rot, Vector3 color, int mat, float emissive, float flash) {
    cmds.push_back({MESH_CUBE, MatrixMultiply(trs(c, rot, s), parent), color, mat, emissive, s, flash, true});
}

void Renderer::shape(int mesh, Matrix parent, Vector3 c, Vector3 s, Vector3 rot, Vector3 color, int mat, float emissive, float flash) {
    Matrix m = MatrixMultiply(MatrixMultiply(meshFix[mesh], trs(c, rot, s)), parent);
    cmds.push_back({mesh, m, color, mat, emissive, {0, 0, 0}, flash, true});
}

void Renderer::light(Vector3 pos, float radius, Vector3 color, float intensity) {
    lights.push_back({pos, radius, color, intensity});
}

void Renderer::water(Vector3 center, Vector2, Vector3 color, int mat) { waters.push_back({center, color, mat}); }

void Renderer::emit(const Particle& p) {
    if (particles.size() < 4000) particles.push_back(p);
}

void Renderer::updateParticles(float dt) {
    for (auto& p : particles) {
        p.life -= dt;
        p.vel.y -= p.gravity * dt;
        float d = std::max(0.0f, 1.0f - p.drag * dt);
        p.vel = Vector3Scale(p.vel, d);
        p.pos = Vector3Add(p.pos, Vector3Scale(p.vel, dt));
        p.angle = Vector3Add(p.angle, Vector3Scale(p.spin, dt));
        if (p.cube && p.pos.y < 0.05f && p.vel.y < 0) { p.vel.y *= -0.35f; p.vel.x *= 0.6f; p.vel.z *= 0.6f; }
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0; }), particles.end());
}

void Renderer::drawList(bool shadowPass) {
    if (shadowPass) {
        for (const auto& c : cmds)
            if (c.castShadow && c.mat != M_WATERFALL && c.mat != M_EMISSIVE) DrawMesh(meshes[c.mesh], depthMat, c.transform);
        return;
    }
    int lastMat = -999;
    for (const auto& c : cmds) {
        if (c.mat != lastMat) { SetShaderValue(lit, uMatId, &c.mat, SHADER_UNIFORM_INT); lastMat = c.mat; }
        SetShaderValue(lit, uEmissive, &c.emissive, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, uPartSize, &c.size, SHADER_UNIFORM_VEC3);
        SetShaderValue(lit, uFlash, &c.flash, SHADER_UNIFORM_FLOAT);
        litMat.maps[MATERIAL_MAP_DIFFUSE].color = toColor(c.color);
        DrawMesh(meshes[c.mesh], litMat, c.transform);
    }
}

void Renderer::drawParticles(const Camera3D& cam) {
    // Lit debris cubes are drawn as part of the opaque pass; billboards here.
    rlDisableDepthMask();
    float one = 1.0f;
    for (int pass = 0; pass < 2; pass++) {
        BeginShaderMode(particle);
        if (pass == 0) BeginBlendMode(BLEND_ALPHA); else BeginBlendMode(BLEND_ADDITIVE);
        float intensity = pass == 0 ? 1.0f : 3.0f;
        SetShaderValue(particle, GetShaderLocation(particle, "intensity"), &intensity, SHADER_UNIFORM_FLOAT);
        for (const auto& p : particles) {
            if (p.cube || p.blend != (pass == 0 ? P_ALPHA : P_ADD)) continue;
            float t = 1.0f - p.life / p.maxLife;
            float size = p.size + (p.endSize - p.size) * t;
            float fade = pass == 0 ? (1.0f - t) * std::min(1.0f, t * 6.0f + 0.2f) : (1.0f - t * t);
            Color col = toColor(p.color);
            col.a = (unsigned char)(std::min(1.0f, std::max(0.0f, fade)) * 255);
            DrawBillboard(cam, softDot, p.pos, size, col);
        }
        rlDrawRenderBatchActive();
        EndBlendMode();
        EndShaderMode();
    }
    (void)one;
    rlEnableDepthMask();
}

void Renderer::fullscreen(RenderTexture2D& dst, Shader& sh, Texture2D src, int dw, int dh) {
    BeginTextureMode(dst);
    BeginShaderMode(sh);
    DrawTexturePro(src, {0, 0, float(src.width), float(-src.height)}, {0, 0, float(dw), float(dh)}, {0, 0}, 0, WHITE);
    EndShaderMode();
    EndTextureMode();
}

void Renderer::render(const Camera3D& cam, const StageLook& look, float time, float camX, float hurt, float slowmo) {
    // Debris particles join the opaque draw list as lit, shadow-casting cubes.
    for (const auto& p : particles)
        if (p.cube) {
            float t = 1.0f - p.life / p.maxLife;
            float s = p.size * (t > 0.8f ? (1.0f - t) * 5.0f : 1.0f);
            cmds.push_back({MESH_CUBE, trs(p.pos, p.angle, {s, s, s}), p.color, M_PAINT, 0, {s, s, s}, 0, true});
        }

    // ---- shadow pass ----
    Vector3 focus = cam.target;
    Vector3 sunDir = Vector3Normalize(look.sunDir);
    Camera3D lightCam{};
    lightCam.target = focus;
    lightCam.position = Vector3Subtract(focus, Vector3Scale(sunDir, 60));
    lightCam.up = {0, 1, 0};
    lightCam.fovy = 44;
    lightCam.projection = CAMERA_ORTHOGRAPHIC;
    Matrix lightVP;
    BeginTextureMode(shadow);
    ClearBackground(WHITE);
    BeginMode3D(lightCam);
    lightVP = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    rlSetCullFace(RL_CULL_FACE_FRONT);
    drawList(true);
    rlSetCullFace(RL_CULL_FACE_BACK);
    EndMode3D();
    EndTextureMode();

    // ---- scene pass (HDR) ----
    // Keep the 16 lights closest to the camera focus.
    std::sort(lights.begin(), lights.end(), [&](const PointLight& a, const PointLight& b) {
        return Vector3DistanceSqr(a.pos, focus) < Vector3DistanceSqr(b.pos, focus);
    });
    int count = std::min<int>(16, int(lights.size()));
    Vector4 lp[16], lc[16];
    for (int i = 0; i < count; i++) {
        lp[i] = {lights[i].pos.x, lights[i].pos.y, lights[i].pos.z, lights[i].radius};
        lc[i] = {lights[i].color.x, lights[i].color.y, lights[i].color.z, lights[i].intensity};
    }
    SetShaderValue(lit, uLightCount, &count, SHADER_UNIFORM_INT);
    if (count) {
        SetShaderValueV(lit, uLightPos, lp, SHADER_UNIFORM_VEC4, count);
        SetShaderValueV(lit, uLightCol, lc, SHADER_UNIFORM_VEC4, count);
    }
    SetShaderValue(lit, uViewPos, &cam.position, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, uSunDir, &sunDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, uSunColor, &look.sunColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, uSkyAmb, &look.skyAmb, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, uGroundAmb, &look.groundAmb, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, uFogColor, &look.fogColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(lit, uFogDensity, &look.fogDensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lit, uTime, &time, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lit, uShadowRes, &shadowRes, SHADER_UNIFORM_INT);
    SetShaderValueMatrix(lit, uLightVP, lightVP);

    BeginTextureMode(scene);
    ClearBackground(BLACK);
    {
        Vector2 res = {float(w), float(h)};
        SetShaderValue(sky, GetShaderLocation(sky, "resolution"), &res, SHADER_UNIFORM_VEC2);
        SetShaderValue(sky, GetShaderLocation(sky, "skyTop"), &look.skyTop, SHADER_UNIFORM_VEC3);
        SetShaderValue(sky, GetShaderLocation(sky, "skyHorizon"), &look.skyHorizon, SHADER_UNIFORM_VEC3);
        SetShaderValue(sky, GetShaderLocation(sky, "sunCol"), &look.skySun, SHADER_UNIFORM_VEC3);
        SetShaderValue(sky, GetShaderLocation(sky, "sunScreen"), &look.sunScreen, SHADER_UNIFORM_VEC2);
        SetShaderValue(sky, GetShaderLocation(sky, "sunSize"), &look.sunSize, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sky, GetShaderLocation(sky, "stars"), &look.stars, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sky, GetShaderLocation(sky, "clouds"), &look.clouds, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sky, GetShaderLocation(sky, "camX"), &camX, SHADER_UNIFORM_FLOAT);
        SetShaderValue(sky, GetShaderLocation(sky, "time"), &time, SHADER_UNIFORM_FLOAT);
        BeginShaderMode(sky);
        DrawRectangle(0, 0, w, h, WHITE);
        EndShaderMode();
    }
    BeginMode3D(cam);
    int slot = 10;
    rlActiveTextureSlot(slot);
    rlEnableTexture(shadow.depth.id);
    rlActiveTextureSlot(0);
    SetShaderValue(lit, uShadowMap, &slot, SHADER_UNIFORM_INT);
    drawList(false);
    for (const auto& wtr : waters) {
        int mid = wtr.mat; float zero = 0; Vector3 nosize = {0, 0, 0};
        SetShaderValue(lit, uMatId, &mid, SHADER_UNIFORM_INT);
        SetShaderValue(lit, uEmissive, &zero, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lit, uPartSize, &nosize, SHADER_UNIFORM_VEC3);
        SetShaderValue(lit, uFlash, &zero, SHADER_UNIFORM_FLOAT);
        litMat.maps[MATERIAL_MAP_DIFFUSE].color = toColor(wtr.color);
        float sx = std::round(wtr.c.x / 2.0f) * 2.0f;
        DrawMesh(waterMesh, litMat, MatrixTranslate(sx, wtr.c.y, wtr.c.z));
    }
    drawParticles(cam);
    EndMode3D();
    EndTextureMode();
    rlActiveTextureSlot(slot); rlDisableTexture(); rlActiveTextureSlot(0);

    // ---- bloom ----
    float threshold = 1.0f;
    SetShaderValue(bright, GetShaderLocation(bright, "threshold"), &threshold, SHADER_UNIFORM_FLOAT);
    fullscreen(bloomA, bright, scene.texture, bloomA.texture.width, bloomA.texture.height);
    int dirLoc = GetShaderLocation(blur, "dir");
    for (int i = 0; i < 2; i++) {
        Vector2 dh = {(1.0f + i) / bloomA.texture.width, 0}, dv = {0, (1.0f + i) / bloomA.texture.height};
        SetShaderValue(blur, dirLoc, &dh, SHADER_UNIFORM_VEC2);
        fullscreen(bloomB, blur, bloomA.texture, bloomB.texture.width, bloomB.texture.height);
        SetShaderValue(blur, dirLoc, &dv, SHADER_UNIFORM_VEC2);
        fullscreen(bloomA, blur, bloomB.texture, bloomA.texture.width, bloomA.texture.height);
    }
    {
        Vector2 dh = {1.5f / bloomC.texture.width, 0}, dv = {0, 1.5f / bloomC.texture.height};
        SetShaderValue(blur, dirLoc, &dh, SHADER_UNIFORM_VEC2);
        fullscreen(bloomC, blur, bloomA.texture, bloomC.texture.width, bloomC.texture.height);
        for (int i = 0; i < 2; i++) {
            SetShaderValue(blur, dirLoc, &dv, SHADER_UNIFORM_VEC2);
            fullscreen(bloomD, blur, bloomC.texture, bloomD.texture.width, bloomD.texture.height);
            SetShaderValue(blur, dirLoc, &dh, SHADER_UNIFORM_VEC2);
            fullscreen(bloomC, blur, bloomD.texture, bloomC.texture.width, bloomC.texture.height);
        }
    }

    // ---- composite to the backbuffer ----
    Vector2 texel = {1.0f / w, 1.0f / h};
    SetShaderValue(post, GetShaderLocation(post, "texel"), &texel, SHADER_UNIFORM_VEC2);
    SetShaderValue(post, GetShaderLocation(post, "exposure"), &look.exposure, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, GetShaderLocation(post, "bloomStrength"), &look.bloom, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, GetShaderLocation(post, "grade"), &look.grade, SHADER_UNIFORM_VEC3);
    SetShaderValue(post, GetShaderLocation(post, "hurt"), &hurt, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, GetShaderLocation(post, "slowmo"), &slowmo, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, GetShaderLocation(post, "time"), &time, SHADER_UNIFORM_FLOAT);
    BeginShaderMode(post);
    SetShaderValueTexture(post, GetShaderLocation(post, "bloomTex"), bloomA.texture);
    SetShaderValueTexture(post, GetShaderLocation(post, "bloomTex2"), bloomC.texture);
    DrawTexturePro(scene.texture, {0, 0, float(w), float(-h)}, {0, 0, float(GetScreenWidth()), float(GetScreenHeight())}, {0, 0}, 0, WHITE);
    EndShaderMode();
}
