// VICE: Project Doom - a 3D side-scrolling action platformer.
#include "audio.h"
#include "embedded_assets.h"
#include "game.h"
#include "renderer.h"
#include "scene.h"
#include "lore.h"
#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#define GAME_VERSION "1.2.0"

namespace {

Font fontDisplay, fontBody;

// ---------------------------------------------------------------------------
// Tap capture. raylib reads key and button *states* once per frame, so a press
// and release that both land inside one frame would be lost. Key taps are read
// from raylib's press queue and mouse clicks are latched by a GLFW callback.
// ---------------------------------------------------------------------------
bool keyTapped[512] = {};
bool mouseLatch[3] = {}, mouseClicked[3] = {};
GLFWmousebuttonfun previousMouseCallback = nullptr;

void mouseButtonCallback(GLFWwindow* w, int button, int action, int mods) {
    if (action == GLFW_PRESS && button >= 0 && button < 3) mouseLatch[button] = true;
    if (previousMouseCallback) previousMouseCallback(w, button, action, mods);
}

void installInputHooks() {
    if (GLFWwindow* w = glfwGetCurrentContext()) previousMouseCallback = glfwSetMouseButtonCallback(w, mouseButtonCallback);
}

// Called once at the start of each frame, after raylib has polled events.
void collectTaps() {
    for (bool& k : keyTapped) k = false;
    for (int key = GetKeyPressed(); key > 0; key = GetKeyPressed())
        if (key < 512) keyTapped[key] = true;
    for (int b = 0; b < 3; b++) { mouseClicked[b] = mouseLatch[b]; mouseLatch[b] = false; }
}

bool keyTap(int key) { return IsKeyPressed(key) || (key > 0 && key < 512 && keyTapped[key]); }
bool keyHeld(int key) { return IsKeyDown(key) || keyTap(key); }
bool mouseTap(int b) { return IsMouseButtonPressed(b) || mouseClicked[b]; }
bool mouseHeld(int b) { return IsMouseButtonDown(b) || mouseClicked[b]; }
const float FOV = 36.0f, CAM_DIST = 21.5f;

struct App {
    Game game;
    Game demo;              // title-screen backdrop
    FxState fx, demoFx;
    Renderer renderer;
    Audio audio;
    bool audioOk = false;
    float time = 0, camX = 14, camY = 8, shownScore = 0;
    float stageIntro = 0, modeTime = 0, hintTime = 0;
    int menuIndex = 0, lastMode = -1, stageKills[STAGE_COUNT] = {}, stageTime[STAGE_COUNT] = {};
    int unlocked = 1, startLevel = 0, stageStartScore = 0;
    bool bossMusic = false;
    int selHero = Quinn, galleryTab = 0, galleryIndex = 0, galleryPose = 1;
    float showYaw = -65, dragX = -1;
    bool quit = false;
    Camera3D cam{};
};

// ---------------------------------------------------------------------------
// Text helpers
// ---------------------------------------------------------------------------
float ui() { return GetScreenHeight() / 720.0f; }

void text(const Font& f, const std::string& s, float x, float y, float size, Color c, float spacing = 1) {
    DrawTextEx(f, s.c_str(), {x, y}, size * ui(), spacing * ui(), c);
}
float textW(const Font& f, const std::string& s, float size, float spacing = 1) {
    return MeasureTextEx(f, s.c_str(), size * ui(), spacing * ui()).x;
}
void textC(const Font& f, const std::string& s, float cx, float y, float size, Color c, float spacing = 1) {
    text(f, s, cx - textW(f, s, size, spacing) / 2, y, size, c, spacing);
}
// Glowing title text: layered translucent copies behind the main text.
void glowC(const Font& f, const std::string& s, float cx, float y, float size, Color c, Color glow, float spacing = 2) {
    float w = textW(f, s, size, spacing);
    for (int i = 4; i >= 1; i--) {
        Color g = glow; g.a = (unsigned char)(glow.a / (i + 1));
        float o = i * 1.6f * ui();
        for (int k = 0; k < 4; k++)
            DrawTextEx(f, s.c_str(), {cx - w / 2 + (k % 2 ? o : -o), y + (k / 2 ? o : -o)}, size * ui(), spacing * ui(), g);
    }
    DrawTextEx(f, s.c_str(), {cx - w / 2, y}, size * ui(), spacing * ui(), c);
}
Color alpha(Color c, float a) { c.a = (unsigned char)(c.a * std::fmax(0, std::fmin(1, a))); return c; }

const Color C_CYAN = {70, 230, 255, 255}, C_GOLD = {255, 205, 90, 255}, C_INK = {6, 12, 24, 220}, C_WHITEISH = {232, 242, 250, 255};
const Color C_RED = {255, 80, 95, 255}, C_GREEN = {90, 245, 170, 255};

void panel(float x, float y, float w, float h, Color fill = C_INK, Color edge = {70, 230, 255, 90}) {
    float s = ui();
    Rectangle r = {x, y, w, h};
    DrawRectangleRounded(r, 0.18f, 6, fill);
    DrawRectangleRoundedLinesEx(r, 0.18f, 6, 1.5f * s, edge);
}

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------
float halfWidth() {
    float aspect = float(GetScreenWidth()) / float(GetScreenHeight());
    return CAM_DIST * tanf(FOV * 0.5f * DEG2RAD) * aspect;
}

void updateCamera(App& a, const Game& g, float dt, bool snap) {
    const Player& p = g.p;
    float worldW = g.screens * 24.0f, hw = halfWidth() - 0.5f;
    float targetX = WX(p.x + 14) + p.facing * 1.6f;
    targetX = std::fmin(std::fmax(targetX, hw), worldW - hw);
    float py = WY(p.y + 54);
    float targetY = 7.6f + std::fmin(std::fmax((py - 3.5f) * 0.3f, 0.0f), 1.8f);
    float k = snap ? 1.0f : 1.0f - std::exp(-dt * 5.5f);
    a.camX += (targetX - a.camX) * k;
    a.camY += (targetY - a.camY) * (snap ? 1.0f : 1.0f - std::exp(-dt * 3.0f));
    float sh = a.fx.shake * a.fx.shake * 0.35f;
    float sx = sh * sinf(a.time * 61.0f), sy = sh * cosf(a.time * 47.0f);
    a.cam.position = {a.camX + sx, a.camY + 3.4f + sy, CAM_DIST};
    a.cam.target = {a.camX + sx * 0.5f, a.camY + sy * 0.5f, 0};
    a.cam.up = {0, 1, 0};
    a.cam.fovy = FOV;
    a.cam.projection = CAMERA_PERSPECTIVE;
}

// Cursor -> point on the gameplay plane (z = 0) -> game coordinates.
bool cursorToGame(const Camera3D& cam, float& gx, float& gy) {
    Vector2 m = GetMousePosition();
    if (m.x < 0 || m.y < 0 || m.x >= GetScreenWidth() || m.y >= GetScreenHeight()) return false;
    Ray ray = GetScreenToWorldRay(m, cam);
    if (std::fabs(ray.direction.z) < 1e-5f) return false;
    float t = -ray.position.z / ray.direction.z;
    if (t <= 0) return false;
    Vector3 hit = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    gx = hit.x * TILE;
    gy = SCREEN_H - hit.y * TILE;
    return true;
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------
int weaponCycle = 0;
Input readInput(App& a) {
    Input in;
    in.left = keyHeld(KEY_A) || keyHeld(KEY_LEFT);
    in.right = keyHeld(KEY_D) || keyHeld(KEY_RIGHT);
    in.up = keyHeld(KEY_W) || keyHeld(KEY_UP);
    in.down = keyHeld(KEY_S) || keyHeld(KEY_DOWN);
    in.jump = keyHeld(KEY_SPACE);
    in.attack = keyHeld(KEY_F) || keyHeld(KEY_J) || mouseHeld(MOUSE_BUTTON_LEFT);
    in.grab = keyHeld(KEY_E) || mouseHeld(MOUSE_BUTTON_RIGHT);
    in.special = keyHeld(KEY_Q) || keyHeld(KEY_LEFT_SHIFT);
    if (keyHeld(KEY_ONE)) in.weapon = 1;
    if (keyHeld(KEY_TWO)) in.weapon = 2;
    if (keyHeld(KEY_THREE)) in.weapon = 3;
    float wheel = GetMouseWheelMove();
    if (wheel != 0) in.weapon = ((a.game.p.weapon - 1 + (wheel < 0 ? 1 : 2)) % 3) + 1;
    float gx, gy;
    if (cursorToGame(a.cam, gx, gy)) { in.aiming = true; in.aimX = gx; in.aimY = gy; }
    if (IsGamepadAvailable(0)) {
        float lx = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X), ly = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);
        in.left |= lx < -0.35f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT);
        in.right |= lx > 0.35f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
        in.up |= ly < -0.5f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_UP);
        in.down |= ly > 0.5f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN);
        in.jump |= IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        in.attack |= IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_LEFT) || GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_TRIGGER) > 0.3f;
        in.grab |= IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
        in.special |= IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_UP) || GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_TRIGGER) > 0.3f;
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_TRIGGER_1)) in.weapon = a.game.p.weapon % 3 + 1;
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1)) in.weapon = (a.game.p.weapon + 1) % 3 + 1;
        float rx = GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_X), ry = GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_Y);
        if (rx * rx + ry * ry > 0.12f) {
            in.aiming = true;
            in.aimX = a.game.p.x + 14 + rx * 240;
            in.aimY = a.game.p.y + 22 + ry * 240;
        }
    }
    a.fx.aiming = in.aiming; a.fx.aimX = in.aimX; a.fx.aimY = in.aimY;
    return in;
}

bool confirmPressed() {
    return keyTap(KEY_ENTER) || keyTap(KEY_KP_ENTER) || keyTap(KEY_SPACE) || (IsGamepadAvailable(0) && (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT)));
}
bool backPressed() {
    return keyTap(KEY_ESCAPE) || keyTap(KEY_P) || (IsGamepadAvailable(0) && (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)));
}
int menuMove() {
    int d = 0;
    if (keyTap(KEY_UP) || keyTap(KEY_W)) d = -1;
    if (keyTap(KEY_DOWN) || keyTap(KEY_S)) d = 1;
    if (IsGamepadAvailable(0)) {
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP)) d = -1;
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN)) d = 1;
    }
    return d;
}

// Vertical menu with mouse hover/click support. Returns the chosen index or -1.
int menu(App& a, const char* const* items, int count, float cy) {
    float s = ui();
    int d = menuMove();
    if (d) { a.menuIndex = (a.menuIndex + d + count) % count; a.audio.play(S_SELECT, 0.6f); }
    int chosen = -1;
    Vector2 m = GetMousePosition();
    for (int i = 0; i < count; i++) {
        float y = cy + i * 52 * s;
        float w = 340 * s, x = GetScreenWidth() / 2.0f - w / 2;
        Rectangle r = {x, y, w, 42 * s};
        bool hover = CheckCollisionPointRec(m, r);
        static Vector2 lastMouse = {0, 0};
        if (hover && (m.x != lastMouse.x || m.y != lastMouse.y) && a.menuIndex != i) { a.menuIndex = i; a.audio.play(S_SELECT, 0.4f); }
        if (i == count - 1) lastMouse = m;
        bool sel = a.menuIndex == i;
        if (sel) {
            float pulse = 0.5f + 0.5f * sinf(a.time * 5);
            DrawRectangleRounded(r, 0.3f, 6, {20, 60, 90, (unsigned char)(150 + 60 * pulse)});
            DrawRectangleRoundedLinesEx(r, 0.3f, 6, 2 * s, C_CYAN);
        }
        textC(fontDisplay, items[i], GetScreenWidth() / 2.0f, y + 9 * s, 22, sel ? C_WHITEISH : Color{150, 175, 195, 255}, 3);
        if (hover && mouseTap(MOUSE_BUTTON_LEFT)) chosen = i;
    }
    if (confirmPressed()) chosen = a.menuIndex;
    if (chosen >= 0) a.audio.play(S_PICKUP, 0.5f, 1.2f);
    return chosen;
}

// ---------------------------------------------------------------------------
// HUD
// ---------------------------------------------------------------------------
void drawCrosshair(const App& a) {
    if (!a.fx.aiming || IsGamepadAvailable(0) && !IsCursorOnScreen()) return;
    Vector2 m = GetMousePosition();
    float s = ui();
    Color c = a.game.p.weapon == 1 ? C_CYAN : a.game.p.weapon == 2 ? C_GOLD : Color{255, 130, 70, 255};
    float spin = a.time * 90;
    DrawRing(m, 9 * s, 11 * s, spin, spin + 70, 12, c);
    DrawRing(m, 9 * s, 11 * s, spin + 120, spin + 190, 12, c);
    DrawRing(m, 9 * s, 11 * s, spin + 240, spin + 310, 12, c);
    DrawCircleV(m, 2 * s, c);
}

void drawHUD(App& a) {
    const Game& g = a.game;
    const Player& p = g.p;
    float s = ui(), W = float(GetScreenWidth());
    // Player panel
    panel(18 * s, 16 * s, 330 * s, 92 * s);
    const HeroDef& hd = heroOf(p);
    text(fontDisplay, hd.name, 34 * s, 26 * s, 15, C_CYAN, 3);
    for (int i = 0; i < p.lives; i++) {
        float x = 330 * s - i * 22 * s, y = 33 * s;
        DrawPoly({x, y}, 6, 8 * s, 30, C_GOLD);
        DrawPoly({x, y}, 6, 5 * s, 30, {120, 70, 10, 255});
    }
    // HP: 10 segments per 100 HP, overflow in gold
    for (int i = 0; i < 10; i++) {
        float x = 34 * s + i * 30 * s, y = 52 * s;
        float seg = hd.maxHp / 10.0f;
        float fill = std::fmin(1.0f, std::fmax(0.0f, (p.hp - i * seg) / seg));
        DrawRectangleRounded({x, y, 26 * s, 14 * s}, 0.3f, 4, {30, 44, 60, 255});
        Color col = p.hp > hd.maxHp ? C_GOLD : (p.hp < hd.maxHp * 0.3f ? C_RED : C_GREEN);
        if (fill > 0) DrawRectangleRounded({x, y, 26 * s * fill, 14 * s}, 0.3f, 4, col);
    }
    char buf[96];
    std::snprintf(buf, sizeof buf, "HP %d", p.hp > 0 ? p.hp : 0);
    text(fontBody, buf, 34 * s, 70 * s, 20, C_WHITEISH);
    // Active effects
    float ex = 110 * s;
    auto effect = [&](const char* name, float t, float maxT, Color c) {
        if (t <= 0) return;
        text(fontBody, name, ex, 70 * s, 17, c);
        float w = textW(fontBody, name, 17);
        DrawRectangle(int(ex), int(90 * s), int(w * t / maxT), int(3 * s), c);
        ex += w + 14 * s;
    };
    effect("SHIELD", p.shield, 4, C_GREEN);
    effect("OVERCHARGE", p.boost, 8, C_RED);
    effect("SLOW-MO", p.slow, 7, {190, 130, 255, 255});
    if (p.doubleJump || hd.innateDoubleJump) { text(fontBody, "DOUBLE JUMP", ex, 70 * s, 17, {120, 200, 255, 255}); ex += textW(fontBody, "DOUBLE JUMP", 17) + 14 * s; }

    // Stage panel
    float cw = 380 * s, cx = W / 2 - cw / 2;
    panel(cx, 16 * s, cw, 62 * s);
    textC(fontDisplay, levelName(g.level), W / 2, 24 * s, 15, C_WHITEISH, 2);
    int screen = currentScreen(g);
    for (int i = 0; i < g.screens; i++) {
        float x = W / 2 - (g.screens - 1) * 14 * s + i * 28 * s, y = 58 * s;
        Color c = i < screen ? Color{70, 230, 255, 150} : (i == screen ? C_CYAN : Color{60, 80, 100, 255});
        if (i == screen) DrawCircleV({x, y}, 7 * s, alpha(C_CYAN, 0.25f + 0.2f * sinf(a.time * 6)));
        DrawCircleV({x, y}, 4.5f * s, c);
        if (i < g.screens - 1) DrawRectangle(int(x + 6 * s), int(y - 1 * s), int(16 * s), int(2 * s), {60, 80, 100, 255});
    }
    std::snprintf(buf, sizeof buf, "%02d:%02d", int(g.elapsed) / 60, int(g.elapsed) % 60);
    text(fontBody, buf, cx + cw - 64 * s, 46 * s, 18, {150, 175, 195, 255});

    // Boss health bar
    if (g.bossIndex >= 0 && g.enemies[g.bossIndex].active) {
        const Enemy& b = g.enemies[g.bossIndex];
        float bw = 560 * s, bx = W / 2 - bw / 2, by = 88 * s;
        panel(bx - 12 * s, by - 6 * s, bw + 24 * s, 50 * s, {20, 6, 10, 220}, {255, 70, 90, 120});
        textC(fontDisplay, "SILAS VANE  //  THE GEL OVERLORD", W / 2, by, 14, {255, 140, 150, 255}, 3);
        float k = float(b.hp) / ENEMIES[Boss].hp;
        DrawRectangleRounded({bx, by + 22 * s, bw, 12 * s}, 0.5f, 4, {50, 20, 26, 255});
        Color bc = g.bossPhase == 1 ? Color{120, 255, 90, 255} : (g.bossPhase == 2 ? C_GOLD : C_RED);
        DrawRectangleRounded({bx, by + 22 * s, bw * k, 12 * s}, 0.5f, 4, bc);
        for (int t = 1; t <= 2; t++) DrawRectangle(int(bx + bw * t / 3.0f), int(by + 20 * s), int(2 * s), int(16 * s), {0, 0, 0, 200});
    }
    // Score
    a.shownScore += (g.score - a.shownScore) * std::fmin(1.0f, GetFrameTime() * 8);
    if (std::fabs(g.score - a.shownScore) < 1) a.shownScore = float(g.score);
    panel(W - 238 * s, 16 * s, 220 * s, 62 * s);
    text(fontBody, "SCORE", W - 222 * s, 22 * s, 16, {150, 175, 195, 255});
    std::snprintf(buf, sizeof buf, "%07d", int(a.shownScore + 0.5f));
    text(fontBody, buf, W - 222 * s, 36 * s, 36, C_GOLD, 3);

    // Weapons
    const char* names[] = {hd.meleeName, hd.gunName, hd.bombName};
    for (int i = 0; i < 3; i++) {
        float x = 18 * s + i * 168 * s, y = GetScreenHeight() - 78 * s;
        bool sel = p.weapon == i + 1;
        panel(x, y, 158 * s, 60 * s, sel ? Color{16, 52, 78, 230} : C_INK, sel ? C_CYAN : Color{70, 230, 255, 50});
        std::snprintf(buf, sizeof buf, "%d", i + 1);
        text(fontDisplay, buf, x + 10 * s, y + 8 * s, 14, sel ? C_CYAN : Color{90, 120, 140, 255});
        float nameSize = std::strlen(names[i]) > 12 ? 15.0f : 17.0f;
        text(fontBody, names[i], x + 30 * s, y + 6 * s + (17 - nameSize) * s, nameSize, sel ? C_WHITEISH : Color{140, 160, 180, 255});
        std::string amount = i == 0 ? "INF" : std::to_string(i == 1 ? p.ammo : p.grenades);
        Color ac = (i == 1 && p.ammo == 0) || (i == 2 && p.grenades == 0) ? C_RED : (sel ? C_GOLD : Color{170, 150, 110, 255});
        text(fontBody, amount, x + 30 * s, y + 24 * s, 30, ac, 2);
        if (i == 1 && p.boost > 0) text(fontBody, "x2", x + 118 * s, y + 32 * s, 18, C_RED);
    }
    // Special ability card
    {
        float x = 18 * s + 3 * 168 * s, y = GetScreenHeight() - 78 * s;
        bool ready = p.specialTimer <= 0;
        float pulse = ready ? 0.5f + 0.5f * sinf(a.time * 5) : 0;
        panel(x, y, 190 * s, 60 * s, ready ? Color{40, 24, 60, 230} : C_INK, ready ? alpha(Color{200, 140, 255, 255}, 0.5f + 0.5f * pulse) : Color{200, 140, 255, 50});
        text(fontDisplay, "Q", x + 10 * s, y + 8 * s, 14, ready ? Color{210, 160, 255, 255} : Color{90, 80, 110, 255});
        text(fontBody, hd.specialName, x + 30 * s, y + 6 * s, 17, ready ? C_WHITEISH : Color{140, 130, 160, 255});
        float k = 1.0f - p.specialTimer / hd.specialCooldown;
        DrawRectangleRounded({x + 30 * s, y + 36 * s, 145 * s, 10 * s}, 0.5f, 4, {40, 34, 56, 255});
        DrawRectangleRounded({x + 30 * s, y + 36 * s, 145 * s * k, 10 * s}, 0.5f, 4, ready ? Color{200, 140, 255, 255} : Color{120, 90, 160, 255});
    }
    // Health bars over wounded enemies
    for (int i = 0; i < g.enemyCount; i++) {
        const Enemy& e = g.enemies[i];
        int maxHp = ENEMIES[e.kind].hp;
        if (!e.active || e.hp >= maxHp) continue;
        Rect rc = enemyRect(e);
        Vector3 top = {WX(rc.x + rc.w / 2), WY(rc.y) + 0.35f, 0};
        Vector2 sp = GetWorldToScreen(top, a.cam);
        if (sp.x < 0 || sp.x > W || sp.y < 0) continue;
        float bw = (maxHp >= 120 ? 80 : 46) * s, bh = 6 * s;
        DrawRectangleRounded({sp.x - bw / 2 - 2 * s, sp.y - 2 * s, bw + 4 * s, bh + 4 * s}, 0.4f, 4, {0, 0, 0, 170});
        float k = float(e.hp) / maxHp;
        Color c = e.frozen > 0 ? Color{150, 220, 255, 255} : (k > 0.5f ? C_GREEN : (k > 0.25f ? C_GOLD : C_RED));
        DrawRectangleRounded({sp.x - bw / 2, sp.y, bw * k, bh}, 0.4f, 4, c);
    }
    // Controls hint for the first seconds of each stage
    if (a.hintTime > 0) {
        float al = std::fmin(1.0f, a.hintTime);
        const char* hint = "A/D move   SPACE jump   W/S climb   E vine   MOUSE aim + fire   1/2/3 weapons   Q special   ESC pause";
        float w = textW(fontBody, hint, 17) + 30 * s;
        panel(W - w - 18 * s, GetScreenHeight() - 128 * s, w, 36 * s, alpha(C_INK, al), alpha(Color{70, 230, 255, 60}, al));
        text(fontBody, hint, W - w - 3 * s, GetScreenHeight() - 120 * s, 17, alpha(C_WHITEISH, al));
    }
    // Score popups in world space
    for (const auto& pu : a.fx.popups) {
        Vector2 sp = GetWorldToScreen(pu.pos, a.cam);
        float al = std::fmin(1.0f, pu.life * 2.5f);
        float size = pu.text[0] == '+' && pu.text.size() < 6 ? 26 : 19;
        textC(fontBody, pu.text, sp.x + 1.5f * s, sp.y + 1.5f * s, size + 4, alpha({0, 0, 0, 180}, al), 2);
        textC(fontBody, pu.text, sp.x, sp.y, size + 4, alpha(pu.color, al), 2);
    }
    // Stage intro banner
    if (a.stageIntro > 0 && a.game.mode == Playing) {
        float t = 3.8f - a.stageIntro;
        float in = std::fmin(1.0f, t * 3), out = std::fmin(1.0f, a.stageIntro * 2);
        float al = std::fmin(in, out);
        float y = GetScreenHeight() * 0.34f;
        DrawRectangle(0, int(y - 10 * s), int(W), int(160 * s), alpha({4, 10, 20, 190}, al));
        DrawRectangle(0, int(y - 10 * s), int(W * in), int(2 * s), alpha(C_CYAN, al));
        DrawRectangle(int(W * (1 - in)), int(y + 148 * s), int(W), int(2 * s), alpha(C_CYAN, al));
        std::snprintf(buf, sizeof buf, "STAGE %d", g.level + 1);
        textC(fontBody, buf, W / 2, y, 24, alpha(C_GOLD, al), 8);
        glowC(fontDisplay, levelName(g.level), W / 2 + (1 - in) * 80 * s, y + 30 * s, 44, alpha(C_WHITEISH, al), alpha({40, 200, 255, 120}, al), 4);
        const char* briefs[STAGE_COUNT] = {"The first outbreak. Cross the site before the Gel reaches the streets.",
                                "The Gel ships out at sunset. Fight through the docks.",
                                "The harvest grounds lie beyond the waterfalls. Burn them down.",
                                "The couriers run the rooftops at night. Follow the neon.",
                                "The syndicate stores the Gel in the reservoir ice. Watch your footing.",
                                "Deep in the mountain they refine it with magma. Don't touch the lava.",
                                "The Syndicate Lab. Silas Vane is waiting by the last tank."};
        textC(fontBody, briefs[g.level % STAGE_COUNT], W / 2, y + 120 * s, 22, alpha(C_WHITEISH, al), 2);
    }
}

void dim(float amount) { DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {2, 6, 14, (unsigned char)(amount * 255)}); }

void drawControls(App&) {
    float s = ui(), W = float(GetScreenWidth());
    float y = 140 * s;
    glowC(fontDisplay, "CONTROLS", W / 2, 70 * s, 44, C_WHITEISH, {40, 200, 255, 120}, 6);
    const char* rows[][2] = {
        {"A / D  or  ARROWS", "Move"},
        {"SPACE", "Jump  (again in mid-air with Double Jump)"},
        {"W / S", "Climb ladders  /  crouch and crouch-walk"},
        {"E  or  RIGHT MOUSE", "Grab and release a hanging vine"},
        {"MOUSE", "Aim"},
        {"LEFT MOUSE  /  F  /  J", "Fire the selected weapon"},
        {"1 / 2 / 3  or  WHEEL", "Melee  /  Gun  /  Explosive (depends on the hero)"},
        {"Q  or  LEFT SHIFT", "Hero special ability (recharges over time)"},
        {"ESC  or  P", "Pause"},
        {"F11", "Toggle fullscreen"},
        {"M", "Mute audio"},
        {"GAMEPAD", "Stick move, A jump, X fire, B vine, Y special, bumpers swap, right stick aim"},
    };
    const int rowCount = int(sizeof rows / sizeof rows[0]);
    panel(W / 2 - 430 * s, y - 16 * s, 860 * s, rowCount * 38 * s + 30 * s);
    for (int i = 0; i < rowCount; i++) {
        text(fontDisplay, rows[i][0], W / 2 - 400 * s, y + i * 38 * s, 16, C_CYAN, 2);
        text(fontBody, rows[i][1], W / 2 - 60 * s, y + i * 38 * s - 2 * s, 21, C_WHITEISH);
    }
    textC(fontBody, "Melee attacks clear vines and leaf walls. Crumbling girders drop away and return after a few seconds.", W / 2, y + rowCount * 38 * s + 26 * s, 19, {150, 175, 195, 255});
    textC(fontBody, "ENTER / ESC  to go back", W / 2, GetScreenHeight() - 50 * s, 20, C_GOLD);
}

void drawStory(App& a) {
    float s = ui(), W = float(GetScreenWidth()), H = float(GetScreenHeight());
    glowC(fontDisplay, "THE STORY", W / 2, 54 * s, 44, C_WHITEISH, {40, 200, 255, 120}, 6);
    textC(fontBody, "VICE  //  2139", W / 2, 112 * s, 22, C_GOLD, 6);
    const char* lines[] = {
        "The city of Vice never sleeps. Its towers climb higher every year, its harbour moves the",
        "cargo of half the coast, and beyond its walls lie the cliffs and waterfalls of the jungle.",
        "",
        "Then the Gel arrived: a glowing ooze leaking from a sealed shipment at a downtown",
        "construction site. Anything it touched changed. Crawlers grew spikes. Insects swelled.",
        "Animals hunted in packs, and whole tribes in the jungle fell under its spell.",
        "",
        "Quinn Hart, a former special-operations agent, has traced the shipments through the",
        "docks to their source. The Gel isn't spreading on its own. Someone is moving it toward the city.",
        "",
        "Two others are hunting the same trail: Kira Vale, a rooftop runner searching for her brother,",
        "and Marcus Brody, the crane operator who watched the Gel loaded under his own cranes.",
    };
    float pw = 900 * s;
    panel(W / 2 - pw / 2, 150 * s, pw, 12 * 34 * s + 36 * s);
    float al = std::fmin(1.0f, a.modeTime * 1.5f);
    for (int i = 0; i < 12; i++)
        textC(fontBody, lines[i], W / 2, 168 * s + i * 34 * s, 22, alpha(i >= 10 ? C_CYAN : C_WHITEISH, al));
    textC(fontBody, "From the towers to the jungle, then into the syndicate's lair beneath the mountain.", W / 2, 150 * s + 12 * 34 * s + 56 * s, 24, alpha(C_GOLD, al), 2);
    if (int(a.time * 2) % 2 == 0) textC(fontBody, "ENTER  to choose your hero     ESC  to go back", W / 2, H - 50 * s, 20, C_WHITEISH, 2);
}

// Stages the player has reached are remembered between sessions.
std::string progressPath() { return std::string(GetApplicationDirectory()) + "vice_progress.txt"; }
void loadProgress(App& a) {
    if (!FileExists(progressPath().c_str())) return;
    char* txt = LoadFileText(progressPath().c_str());
    if (txt) { a.unlocked = std::max(1, std::min(STAGE_COUNT, std::atoi(txt))); UnloadFileText(txt); }
}
void saveProgress(App& a) {
    std::string v = std::to_string(a.unlocked);
    SaveFileText(progressPath().c_str(), const_cast<char*>(v.c_str()));
}

void startStage(App& a, int level) {
    if (level + 1 > a.unlocked) { a.unlocked = level + 1; saveProgress(a); }
    a.stageStartScore = a.game.score;
    a.bossMusic = false;
    loadLevel(a.game, level);
    a.game.mode = Playing;
    a.stageIntro = 3.8f;
    a.hintTime = level == 0 ? 9.0f : 0.0f;
    a.audio.setTrack(level);
    updateCamera(a, a.game, 0, true);
}

void newRun(App& a) {
    newGame(a.game, unsigned(std::time(nullptr)), a.selHero);
    a.shownScore = 0;
    startStage(a, std::min(a.startLevel, a.unlocked - 1));
}


// ---------------------------------------------------------------------------
// Character gallery and hero select
// ---------------------------------------------------------------------------
std::vector<std::string> wrapText(const Font& f, const std::string& str, float size, float maxW) {
    std::vector<std::string> lines;
    std::string line, word;
    auto flush = [&]() {
        if (word.empty()) return;
        std::string test = line.empty() ? word : line + " " + word;
        if (textW(f, test, size) > maxW && !line.empty()) { lines.push_back(line); line = word; }
        else line = test;
        word.clear();
    };
    for (char c : str) { if (c == ' ') flush(); else word += c; }
    flush();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

StageLook showroomLook(Vector3 tint) {
    StageLook L = stageLook(0);
    L.skyTop = {0.01f, 0.015f, 0.03f};
    L.skyHorizon = {tint.x * 0.18f + 0.02f, tint.y * 0.18f + 0.02f, tint.z * 0.18f + 0.04f};
    L.skySun = tint; L.sunScreen = {0.7f, 0.42f}; L.sunSize = 0.0f;
    L.sunDir = {0.35f, -0.8f, -0.55f}; L.sunColor = {0.85f, 0.82f, 0.78f};
    L.skyAmb = {0.22f, 0.24f, 0.32f}; L.groundAmb = {0.08f, 0.07f, 0.08f};
    L.fogColor = {0.03f, 0.035f, 0.06f}; L.fogDensity = 0.03f;
    L.stars = 0.6f; L.clouds = 0; L.exposure = 1.0f; L.bloom = 0.7f; L.grade = {1, 1, 1};
    return L;
}

Vector3 heroTint(int h) { return h == Kira ? rgb(255, 70, 210) : (h == Marcus ? rgb(255, 150, 40) : rgb(50, 230, 255)); }

void renderShowroom(App& a, bool hero, int index) {
    Renderer& r = a.renderer;
    Vector3 tint = hero ? heroTint(index) : Vector3{0.5f, 1.0f, 0.4f};
    r.begin();
    r.box({0, -0.62f, 0}, {80, 1.0f, 80}, rgb(26, 28, 36), M_CONCRETE);
    r.shape(MESH_CYLINDER, MatrixIdentity(), {0, -0.06f, 0}, {2.6f, 0.12f, 2.6f}, {0, 0, 0}, rgb(52, 56, 66), M_METAL);
    r.shape(MESH_CYLINDER, MatrixIdentity(), {0, -0.09f, 0}, {2.74f, 0.04f, 2.74f}, {0, 0, 0}, tint, M_EMISSIVE, 2.5f); // glowing rim
    for (int k = -3; k <= 3; k++) {
        r.box({k * 2.2f, 3.0f, -5.5f}, {1.9f, 6.0f, 0.3f}, rgb(30, 32, 42), M_STEEL);
        r.box({k * 2.2f, 3.0f, -5.33f}, {0.05f, 5.0f, 0.02f}, tint, M_EMISSIVE, 1.2f, 0, false);
    }
    float yaw = a.showYaw;
    if (hero) drawHeroShowcase(r, index, a.time, yaw, a.galleryPose);
    else drawEnemyShowcase(r, index, a.time, yaw);
    r.light({2.2f, 2.6f, 2.0f}, 8, tint, hero ? 0.9f : 0.5f);
    r.light({-2.4f, 1.6f, 1.4f}, 7, {0.8f, 0.85f, 1.0f}, 0.5f);
    float height = hero ? 1.45f : (index == Boss ? 3.6f : (index == Brute ? 1.75f : (index == Drone ? 0.8f : 1.1f)));
    Camera3D cam{};
    float aspect = float(GetScreenWidth()) / GetScreenHeight();
    float dist = 3.0f + height * 1.2f;
    float shift = -dist * tanf(18 * DEG2RAD) * aspect * 0.42f;   // put the model in the right-hand part of the screen
    cam.target = {shift, height * 0.55f, 0};
    cam.position = {shift, height * 0.55f + 0.55f, dist};
    cam.up = {0, 1, 0}; cam.fovy = 36; cam.projection = CAMERA_PERSPECTIVE;
    r.render(cam, showroomLook(tint), a.time, 0, 0, 0);
}

void statBar(float x, float y, const char* name, int value, Color c) {
    float s = ui();
    text(fontBody, name, x, y, 18, {150, 175, 195, 255});
    for (int i = 0; i < 5; i++)
        DrawRectangleRounded({x + 110 * s + i * 34 * s, y + 6 * s, 30 * s, 10 * s}, 0.4f, 4, i < value ? c : Color{40, 48, 62, 255});
}

// Shared by CHARACTERS (both tabs) and the hero select screen (heroes only).
void drawGallery(App& a, bool select, float dt) {
    Game& g = a.game;
    float s = ui(), W = float(GetScreenWidth()), H = float(GetScreenHeight());
    bool heroTab = select || a.galleryTab == 0;
    int count = heroTab ? HERO_COUNT : ENEMY_KINDS;
    int& index = select ? a.selHero : a.galleryIndex;
    if (index >= count) index = 0;
    // Browse
    int d = 0;
    if (keyTap(KEY_RIGHT) || keyTap(KEY_D)) d = 1;
    if (keyTap(KEY_LEFT) || keyTap(KEY_A)) d = -1;
    if (IsGamepadAvailable(0)) {
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_TRIGGER_1)) d = 1;
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT) || IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_TRIGGER_1)) d = -1;
    }
    // Clickable arrows either side of the model
    Rectangle left = {W * 0.47f, H * 0.5f - 30 * s, 50 * s, 60 * s}, right = {W - 70 * s, H * 0.5f - 30 * s, 50 * s, 60 * s};
    Vector2 m = GetMousePosition();
    if (mouseTap(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, left)) d = -1;
    if (mouseTap(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, right)) d = 1;
    if (d) { index = (index + d + count) % count; a.audio.play(S_SELECT, 0.6f); a.showYaw = -65; }
    if (!select && (keyTap(KEY_TAB) || keyTap(KEY_UP) || keyTap(KEY_DOWN) || keyTap(KEY_W) || keyTap(KEY_S))) {
        a.galleryTab = 1 - a.galleryTab; a.galleryIndex = 0; a.audio.play(S_SELECT, 0.6f); a.showYaw = -65;
    }
    if (keyTap(KEY_ONE)) a.galleryPose = 1;
    if (keyTap(KEY_TWO)) a.galleryPose = 2;
    if (keyTap(KEY_THREE)) a.galleryPose = 3;
    // Drag to turn the model, otherwise it turns slowly by itself
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && m.x > W * 0.5f && !CheckCollisionPointRec(m, left) && !CheckCollisionPointRec(m, right)) {
        if (a.dragX >= 0) a.showYaw += (m.x - a.dragX) * 0.5f;
        a.dragX = m.x;
    } else {
        a.dragX = -1;
        a.showYaw += dt * 14;
    }
    // Left panel
    float px = 40 * s, py = 40 * s, pw = W * 0.44f;
    DrawRectangleGradientH(0, 0, int(W * 0.55f), int(H), {2, 6, 14, 235}, {2, 6, 14, 0});
    if (select) {
        text(fontDisplay, "CHOOSE YOUR HERO", px, py, 30, C_WHITEISH, 4);
    } else {
        const char* tabs[] = {"HEROES", "ENEMIES"};
        for (int t = 0; t < 2; t++) {
            Rectangle tr = {px + t * 190 * s, py, 175 * s, 40 * s};
            bool on = a.galleryTab == t;
            DrawRectangleRounded(tr, 0.3f, 6, on ? Color{20, 60, 90, 220} : Color{10, 18, 30, 200});
            DrawRectangleRoundedLinesEx(tr, 0.3f, 6, 1.5f * s, on ? C_CYAN : Color{70, 230, 255, 60});
            textC(fontDisplay, tabs[t], tr.x + tr.width / 2, tr.y + 9 * s, 18, on ? C_WHITEISH : Color{130, 150, 170, 255}, 3);
            if (mouseTap(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, tr) && !on) { a.galleryTab = t; a.galleryIndex = 0; a.audio.play(S_SELECT, 0.6f); }
        }
        heroTab = a.galleryTab == 0;
        count = heroTab ? HERO_COUNT : ENEMY_KINDS;
        if (a.galleryIndex >= count) a.galleryIndex = 0;
    }
    int idx = select ? a.selHero : a.galleryIndex;
    float y = py + 64 * s;
    char buf[160];
    std::snprintf(buf, sizeof buf, "%d / %d", idx + 1, count);
    text(fontBody, buf, px, y, 18, {120, 140, 160, 255});
    y += 26 * s;
    Color accent = C_CYAN;
    if (heroTab) {
        const HeroDef& h = HEROES[idx];
        const HeroLore& l = HERO_LORE[idx];
        Vector3 t = heroTint(idx);
        accent = {(unsigned char)(t.x * 255), (unsigned char)(t.y * 255), (unsigned char)(t.z * 255), 255};
        glowC(fontDisplay, h.name, px + textW(fontDisplay, h.name, 40, 4) / 2, y, 40, C_WHITEISH, alpha(accent, 0.45f), 4);
        y += 52 * s;
        text(fontBody, h.title, px, y, 22, accent, 6);
        y += 40 * s;
        for (const auto& line : wrapText(fontBody, l.bio, 20, pw)) { text(fontBody, line, px, y, 20, C_WHITEISH); y += 25 * s; }
        y += 12 * s;
        statBar(px, y, "POWER", l.power, accent); y += 26 * s;
        statBar(px, y, "AGILITY", l.agility, accent); y += 26 * s;
        statBar(px, y, "TOUGHNESS", l.toughness, accent); y += 34 * s;
        std::snprintf(buf, sizeof buf, "%d HP   //   1 %s   //   2 %s   //   3 %s", h.maxHp, h.meleeName, h.gunName, h.bombName);
        for (const auto& line : wrapText(fontBody, buf, 19, pw)) { text(fontBody, line, px, y, 19, C_GOLD); y += 24 * s; }
        y += 6 * s;
        for (const auto& line : wrapText(fontBody, l.passive, 18, pw)) { text(fontBody, line, px, y, 18, {170, 190, 210, 255}); y += 23 * s; }
        y += 6 * s;
        for (const auto& line : wrapText(fontBody, l.specialText, 18, pw)) { text(fontBody, line, px, y, 18, {210, 165, 255, 255}); y += 23 * s; }
    } else {
        const EnemyDef& e = ENEMIES[idx];
        const EnemyLore& l = ENEMY_LORE[idx];
        accent = {150, 255, 110, 255};
        glowC(fontDisplay, e.name, px + textW(fontDisplay, e.name, 40, 4) / 2, y, 40, C_WHITEISH, alpha(accent, 0.4f), 4);
        y += 52 * s;
        std::snprintf(buf, sizeof buf, "FOUND IN: %s", l.habitat);
        text(fontBody, buf, px, y, 20, accent, 3);
        y += 38 * s;
        for (const auto& line : wrapText(fontBody, l.bio, 20, pw)) { text(fontBody, line, px, y, 20, C_WHITEISH); y += 25 * s; }
        y += 12 * s;
        statBar(px, y, "THREAT", l.threat, C_RED); y += 34 * s;
        std::snprintf(buf, sizeof buf, "%d HP   //   %d CONTACT DAMAGE   //   %d POINTS", e.hp, e.contactDamage, e.points);
        text(fontBody, buf, px, y, 19, C_GOLD); y += 30 * s;
        for (const auto& line : wrapText(fontBody, l.behaviour, 19, pw)) { text(fontBody, line, px, y, 19, {170, 190, 210, 255}); y += 24 * s; }
    }
    // Arrows
    for (int k = 0; k < 2; k++) {
        Rectangle rr = k ? right : left;
        bool hover = CheckCollisionPointRec(m, rr);
        DrawRectangleRounded(rr, 0.3f, 6, hover ? Color{20, 60, 90, 220} : Color{6, 14, 26, 160});
        textC(fontDisplay, k ? ">" : "<", rr.x + rr.width / 2, rr.y + 12 * s, 30, hover ? C_WHITEISH : accent);
    }
    // Footer
    const char* foot = select ? "A / D  choose     1 / 2 / 3  pose     DRAG  rotate     ENTER  deploy     ESC  back"
                              : "A / D  browse     TAB  heroes / enemies     1 / 2 / 3  pose     DRAG  rotate     ESC  back";
    textC(fontBody, foot, W / 2, H - 40 * s, 19, {150, 175, 195, 255}, 2);
    if (select) {
        // Stage picker (only stages already reached)
        if (keyTap(KEY_W) || keyTap(KEY_UP)) a.startLevel = (a.startLevel + 1) % a.unlocked;
        if (keyTap(KEY_S) || keyTap(KEY_DOWN)) a.startLevel = (a.startLevel - 1 + a.unlocked) % a.unlocked;
        a.startLevel = std::min(a.startLevel, a.unlocked - 1);
        Rectangle sp = {W * 0.73f - 230 * s, H - 172 * s, 460 * s, 48 * s};
        DrawRectangleRounded(sp, 0.3f, 6, {6, 14, 26, 200});
        DrawRectangleRoundedLinesEx(sp, 0.3f, 6, 1.5f * s, Color{70, 230, 255, 80});
        char sbuf[96];
        std::snprintf(sbuf, sizeof sbuf, "STAGE %d  //  %s", a.startLevel + 1, levelName(a.startLevel));
        textC(fontBody, sbuf, sp.x + sp.width / 2, sp.y + 12 * s, 20, C_WHITEISH, 2);
        Rectangle sl = {sp.x + 6 * s, sp.y + 6 * s, 36 * s, 36 * s}, sr = {sp.x + sp.width - 42 * s, sp.y + 6 * s, 36 * s, 36 * s};
        textC(fontDisplay, "<", sl.x + sl.width / 2, sl.y + 6 * s, 20, a.unlocked > 1 ? C_CYAN : Color{60, 80, 100, 255});
        textC(fontDisplay, ">", sr.x + sr.width / 2, sr.y + 6 * s, 20, a.unlocked > 1 ? C_CYAN : Color{60, 80, 100, 255});
        if (mouseTap(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, sl)) a.startLevel = (a.startLevel - 1 + a.unlocked) % a.unlocked;
        if (mouseTap(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, sr)) a.startLevel = (a.startLevel + 1) % a.unlocked;
        std::snprintf(sbuf, sizeof sbuf, "%d OF %d STAGES UNLOCKED   W / S  to change", a.unlocked, STAGE_COUNT);
        textC(fontBody, sbuf, sp.x + sp.width / 2, sp.y - 24 * s, 16, {130, 150, 170, 255}, 2);
        Rectangle go = {W * 0.73f - 140 * s, H - 110 * s, 280 * s, 52 * s};
        bool hover = CheckCollisionPointRec(m, go);
        float pulse = 0.5f + 0.5f * sinf(a.time * 5);
        DrawRectangleRounded(go, 0.3f, 6, hover ? alpha(accent, 0.5f) : Color{10, 30, 50, (unsigned char)(170 + 60 * pulse)});
        DrawRectangleRoundedLinesEx(go, 0.3f, 6, 2 * s, accent);
        textC(fontDisplay, "DEPLOY", go.x + go.width / 2, go.y + 13 * s, 24, C_WHITEISH, 5);
        if ((confirmPressed() || (mouseTap(MOUSE_BUTTON_LEFT) && hover)) && a.modeTime > 0.15f) { a.audio.play(S_PICKUP, 0.6f, 1.2f); newRun(a); return; }
    }
    if (backPressed() && a.modeTime > 0.1f) g.mode = Title;
}

void makeWindowIcon() {
    Image img = GenImageColor(64, 64, BLANK);
    ImageDrawCircle(&img, 32, 32, 30, {10, 20, 36, 255});
    ImageDrawCircle(&img, 32, 32, 26, {70, 230, 255, 255});
    ImageDrawCircle(&img, 32, 32, 22, {10, 20, 36, 255});
    ImageDrawRectangle(&img, 14, 28, 36, 8, {255, 205, 90, 255});
    ImageDrawRectangle(&img, 28, 14, 8, 36, {255, 205, 90, 255});
    SetWindowIcon(img);
    UnloadImage(img);
}

void loadFonts() {
    fontDisplay = LoadFontFromMemory(".ttf", FONT_DISPLAY_DATA, int(FONT_DISPLAY_SIZE), 96, nullptr, 0);
    fontBody = LoadFontFromMemory(".ttf", FONT_BODY_DATA, int(FONT_BODY_SIZE), 72, nullptr, 0);
    GenTextureMipmaps(&fontDisplay.texture);
    GenTextureMipmaps(&fontBody.texture);
    SetTextureFilter(fontDisplay.texture, TEXTURE_FILTER_TRILINEAR);
    SetTextureFilter(fontBody.texture, TEXTURE_FILTER_TRILINEAR);
}

// Renders one frame of the world (shared by play, menus and capture mode).
void renderWorld(App& a, Game& g, FxState& fx, bool showPlayer) {
    StageLook look = stageLook(g.level);
    a.renderer.begin();
    drawScene(a.renderer, g, fx, a.time, a.camX, showPlayer);
    float hurt = std::fmax(fx.hurtPulse, g.mode == Playing && g.p.hp < 30 ? 0.25f + 0.15f * sinf(a.time * 5) : 0.0f);
    float slow = g.p.slow > 0 ? std::fmin(1.0f, g.p.slow) : 0.0f;
    a.renderer.render(a.cam, look, a.time, a.camX, hurt, slow);
}

void frame(App& a, float dt) {
    Game& g = a.game;
    a.time += dt;
    a.modeTime += dt;
    if (IsWindowResized() || GetScreenWidth() != a.renderer.width() || GetScreenHeight() != a.renderer.height())
        a.renderer.resize(GetScreenWidth(), GetScreenHeight());
    collectTaps();
    bool altEnter = (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) && keyTap(KEY_ENTER);
    if (keyTap(KEY_F11) || altEnter) { ToggleBorderlessWindowed(); keyTapped[KEY_ENTER] = false; }
    if (keyTap(KEY_M)) a.audio.toggleMute();

    bool titleLike = g.mode == Title || g.mode == Help || g.mode == Story || g.mode == HeroSelect || g.mode == Characters;
    if (g.mode != a.lastMode) {
        if (g.mode == StageClear) { a.audio.play(S_CLEAR, 0.9f); a.stageKills[g.level] = g.kills; a.stageTime[g.level] = int(g.elapsed); }
        if (g.mode == Victory) { a.audio.play(S_CLEAR, 1.0f, 0.9f); a.stageKills[g.level] = g.kills; a.stageTime[g.level] = int(g.elapsed); a.audio.setTrack(7); }
        if (g.mode == GameOver) { a.audio.play(S_GAMEOVER, 0.9f); a.audio.setTrack(-1); }
        if (g.mode == Title) a.audio.setTrack(7);
        a.menuIndex = 0; a.modeTime = 0; a.lastMode = g.mode;
    }

    // ---- simulation ----
    if (g.mode == Playing) {
        Input in = readInput(a);
        if (backPressed()) { g.mode = Paused; a.modeTime = 0; a.audio.play(S_SELECT); }
        else if (a.fx.hitStop > 0) a.fx.hitStop -= dt;
        else updateGame(g, in, dt);
        a.stageIntro = std::fmax(0, a.stageIntro - dt);
        bool bossAwake = g.bossIndex >= 0 && g.enemies[g.bossIndex].active;
        if (bossAwake != a.bossMusic) { a.bossMusic = bossAwake; a.audio.setTrack(bossAwake ? 8 : g.level); }
        a.hintTime = std::fmax(0, a.hintTime - dt);
    }
    Game& view = titleLike ? a.demo : g;
    FxState& vfx = titleLike ? a.demoFx : a.fx;
    sceneEvents(view, vfx, a.renderer, g.mode == Playing ? &a.audio : nullptr, dt);
    a.renderer.updateParticles(dt * (view.p.slow > 0 && g.mode == Playing ? 0.5f : 1.0f) * (g.mode == Paused ? 0.0f : 1.0f));

    // ---- camera ----
    if (titleLike) {
        float worldW = a.demo.screens * 24.0f, hw = halfWidth();
        a.camX = hw + (worldW - 2 * hw) * (0.5f - 0.5f * cosf(a.time * 0.05f));
        a.camY = 8.6f;
        a.cam.position = {a.camX + sinf(a.time * 0.2f) * 2, a.camY + 4.0f, CAM_DIST + 2};
        a.cam.target = {a.camX, a.camY, 0};
        a.cam.up = {0, 1, 0}; a.cam.fovy = FOV; a.cam.projection = CAMERA_PERSPECTIVE;
        a.demo.elapsed = a.time;
        for (int i = 0; i < a.demo.vineCount; i++) a.demo.vines[i].angle = sinf(a.time * 1.7f + i) * .65f;
    } else if (g.mode != Paused) updateCamera(a, g, dt, false);

    // ---- draw ----
    BeginDrawing();
    ClearBackground(BLACK);
    bool gallery = g.mode == HeroSelect || g.mode == Characters;
    if (gallery) renderShowroom(a, g.mode == HeroSelect || a.galleryTab == 0, g.mode == HeroSelect ? a.selHero : a.galleryIndex);
    else renderWorld(a, view, vfx, true);
    float s = ui(), W = float(GetScreenWidth()), H = float(GetScreenHeight());
    if (g.mode == Playing) { drawHUD(a); drawCrosshair(a); }
    else if (g.mode == Title) {
        dim(0.35f);
        DrawRectangleGradientV(0, 0, int(W), int(H * 0.5f), {2, 6, 14, 200}, {2, 6, 14, 0});
        float intro = std::fmin(1.0f, a.modeTime * 1.5f);
        glowC(fontDisplay, "VICE", W / 2, H * 0.13f, 120, alpha(C_WHITEISH, intro), alpha({40, 200, 255, 140}, intro), 18);
        textC(fontDisplay, "PROJECT  DOOM", W / 2, H * 0.13f + 128 * s, 34, alpha(C_CYAN, intro), 14);
        textC(fontBody, "2139  //  QUINN HART VS THE GEL", W / 2, H * 0.13f + 176 * s, 22, alpha(C_GOLD, intro), 4);
        DrawRectangleGradientV(0, int(H * 0.5f), int(W), int(H * 0.5f), {2, 6, 14, 0}, {2, 6, 14, 170});
        panel(W / 2 - 200 * s, H * 0.52f - 20 * s, 400 * s, 300 * s, {4, 10, 22, 200});
        const char* items[] = {"START MISSION", "STORY", "CHARACTERS", "CONTROLS", "QUIT"};
        int c = menu(a, items, 5, H * 0.52f);
        if (c == 0) { g.mode = HeroSelect; a.showYaw = -65; a.galleryPose = 1; }
        if (c == 1) g.mode = Story;
        if (c == 2) { g.mode = Characters; a.showYaw = -65; a.galleryPose = 1; }
        if (c == 3) g.mode = Help;
        if (c == 4) a.quit = true;
        text(fontBody, "v" GAME_VERSION, 16 * s, H - 34 * s, 18, {120, 140, 160, 255});
        std::string credit = "A game by Muhammad Musab Abdullah";
        text(fontBody, credit, W - textW(fontBody, credit, 18) - 16 * s, H - 34 * s, 18, {120, 140, 160, 255});
    } else if (g.mode == HeroSelect) {
        drawGallery(a, true, dt);
    } else if (g.mode == Characters) {
        drawGallery(a, false, dt);
    } else if (g.mode == Story) {
        dim(0.8f);
        drawStory(a);
        if (backPressed() && a.modeTime > 0.1f) g.mode = Title;
        else if (confirmPressed() && a.modeTime > 0.1f) g.mode = HeroSelect;
    } else if (g.mode == Help) {
        dim(0.75f);
        drawControls(a);
        if (confirmPressed() || backPressed()) g.mode = Title;
    } else if (g.mode == Paused) {
        drawHUD(a);
        dim(0.6f);
        glowC(fontDisplay, "PAUSED", W / 2, H * 0.22f, 64, C_WHITEISH, {40, 200, 255, 120}, 10);
        const char* items[] = {"RESUME", "RESTART STAGE", "QUIT TO TITLE"};
        int c = menu(a, items, 3, H * 0.45f);
        if (c == 0 || (backPressed() && a.modeTime > 0.1f)) g.mode = Playing;
        if (c == 1) {
            int lives = g.p.lives;
            startStage(a, g.level);
            g.p.lives = lives;
        }
        if (c == 2) { g.mode = Title; a.camX = 14; }
    } else if (g.mode == StageClear || g.mode == Victory) {
        dim(0.55f);
        bool win = g.mode == Victory;
        glowC(fontDisplay, win ? "THE CITY SURVIVES" : "STAGE CLEAR", W / 2, H * 0.16f, win ? 56 : 64, C_GREEN, {40, 255, 170, 110}, 8);
        float pw = 520 * s, px = W / 2 - pw / 2, py = H * 0.34f;
        panel(px, py, pw, 220 * s);
        char buf[64];
        int lvl = g.level;
        auto row = [&](int i, const char* k, const std::string& v, Color c) {
            text(fontBody, k, px + 30 * s, py + 22 * s + i * 44 * s, 24, {150, 175, 195, 255});
            text(fontBody, v, px + pw - 30 * s - textW(fontBody, v, 30, 2), py + 18 * s + i * 44 * s, 30, c, 2);
        };
        std::snprintf(buf, sizeof buf, "%02d:%02d", a.stageTime[lvl] / 60, a.stageTime[lvl] % 60);
        row(0, "TIME", buf, C_WHITEISH);
        std::snprintf(buf, sizeof buf, "%d / %d", a.stageKills[lvl], g.enemyCount);
        row(1, "ENEMIES DEFEATED", buf, C_WHITEISH);
        row(2, "LIVES LEFT", std::to_string(g.p.lives), C_GOLD);
        std::snprintf(buf, sizeof buf, "%07d", g.score);
        row(3, win && g.deaths == 0 ? "SCORE  (FLAWLESS +5000)" : "SCORE", buf, C_GOLD);
        if (a.modeTime > 0.8f && int(a.time * 2) % 2 == 0)
            textC(fontBody, win ? "PRESS ENTER TO RETURN TO TITLE" : "PRESS ENTER FOR THE NEXT STAGE", W / 2, py + 250 * s, 24, C_WHITEISH, 3);
        if (a.modeTime > 0.8f && (confirmPressed() || mouseTap(MOUSE_BUTTON_LEFT))) {
            if (win) g.mode = Title; else startStage(a, g.level + 1);
        }
    } else if (g.mode == GameOver) {
        dim(0.65f);
        glowC(fontDisplay, "MISSION FAILED", W / 2, H * 0.24f, 64, C_RED, {255, 40, 60, 110}, 8);
        char buf[64]; std::snprintf(buf, sizeof buf, "FINAL SCORE  %07d", g.score);
        textC(fontBody, buf, W / 2, H * 0.24f + 86 * s, 32, C_GOLD, 3);
        const char* items[] = {"RETRY THIS STAGE", "RESTART FROM STAGE 1", "QUIT TO TITLE"};
        int c = menu(a, items, 3, H * 0.5f);
        if (c == 0) {
            int level = g.level;
            g.score = a.stageStartScore; a.shownScore = float(g.score);
            g.p.lives = 3; g.p.hp = heroOf(g.p).maxHp; g.p.reserve = 0;
            startStage(a, level);
        }
        if (c == 1) { a.startLevel = 0; newRun(a); }
        if (c == 2) { g.mode = Title; a.camX = 14; }
    }
    if (a.audio.isMuted()) text(fontBody, "MUTED", W - 80 * s, H - 30 * s, 18, {150, 175, 195, 255});
    EndDrawing();
}

// ---------------------------------------------------------------------------
// Developer modes
// ---------------------------------------------------------------------------
int smokeTest() {
    Game g; newGame(g, 1234);
    for (int l = 0; l < 3; l++) {
        loadLevel(g, l); g.mode = Playing;
        Input in; in.right = true;
        for (int i = 0; i < 4000 && g.mode == Playing; i++) {
            in.jump = (i / 20) % 3 == 0; in.attack = i % 7 == 0; in.weapon = 1 + (i / 300) % 3;
            g.p.hurt = 1; updateGame(g, in, 0.016f);
        }
    }
    std::printf("smoke passed (score %d)\n", g.score);
    return 0;
}

// Writes screenshots of each stage and menu to verify rendering.
void capture(App& a, const char* dir) {
    auto shot = [&](const char* name) {
        char path[512]; std::snprintf(path, sizeof path, "%s/%s.png", dir, name);
        Image img = LoadImageFromScreen();
        ExportImage(img, path);
        UnloadImage(img);
    };
    newGame(a.demo, 7);
    a.game.mode = Title; a.lastMode = -1;
    for (int i = 0; i < 40; i++) frame(a, 1 / 30.0f);
    shot("title");
    a.game.mode = Story;
    for (int i = 0; i < 40; i++) frame(a, 1 / 30.0f);
    shot("story");
    const char* heroShots[] = {"select_quinn", "select_kira", "select_marcus"};
    for (int h = 0; h < HERO_COUNT; h++) {
        a.game.mode = HeroSelect; a.selHero = h; a.galleryPose = h == 1 ? 2 : (h == 2 ? 3 : 1); a.showYaw = -65;
        for (int i = 0; i < 20; i++) frame(a, 1 / 30.0f);
        shot(heroShots[h]);
    }
    const int enemyShots[] = {Brute, Drone, Spitter, Warrior};
    const char* enemyNames[] = {"enemy_brute", "enemy_drone", "enemy_spitter", "enemy_warrior"};
    for (int k = 0; k < 4; k++) {
        a.game.mode = Characters; a.galleryTab = 1; a.galleryIndex = enemyShots[k]; a.showYaw = -65;
        for (int i = 0; i < 20; i++) frame(a, 1 / 30.0f);
        shot(enemyNames[k]);
    }
    a.game.mode = Title;
    for (int level = 0; level < STAGE_COUNT + 1; level++) {
        bool bossShot = level == STAGE_COUNT;
        int stage = bossShot ? STAGE_COUNT - 1 : level;
        int hero = level % 3 == 0 ? Kira : (level % 3 == 1 ? Marcus : Quinn);
        newGame(a.game, 99, hero); startStage(a, stage);
        const float starts[STAGE_COUNT + 1] = {150, 1700, 1060, 1100, 1000, 1200, 1300, 3100};
        a.game.p.x = starts[level]; a.game.p.y = 480;
        for (int i = 0; i < a.game.enemyCount; i++) {
            Enemy& e = a.game.enemies[i];
            if (int(e.homeX / SCREEN_W) == currentScreen(a.game)) { e.spawned = e.active = true; }
        }
        a.game.p.weapon = 2;
        updateCamera(a, a.game, 0, true);
        for (int i = 0; i < 100; i++) {
            a.game.p.hurt = i < 99 ? 3.0f : 0.0f; // invulnerable while staging the shot
            Input in; in.right = i > 40 && i < 52; in.attack = i == 80 || i == 97; in.aiming = true;
            in.special = i == 70 && hero != Quinn;
            in.aimX = a.game.p.x + 300; in.aimY = a.game.p.y - 40;
            a.fx.aiming = true; a.fx.aimX = in.aimX; a.fx.aimY = in.aimY;
            if (i == 92) a.game.p.weapon = 1;
            updateGame(a.game, in, 1 / 30.0f);
            a.time += 1 / 30.0f;
            sceneEvents(a.game, a.fx, a.renderer, nullptr, 1 / 30.0f);
            a.renderer.updateParticles(1 / 30.0f);
            updateCamera(a, a.game, 1 / 30.0f, false);
            if (i == 99) a.stageIntro = 0;
            BeginDrawing(); ClearBackground(BLACK);
            renderWorld(a, a.game, a.fx, true);
            drawHUD(a); drawCrosshair(a);
            EndDrawing();
        }
        char name[32];
        if (bossShot) std::snprintf(name, sizeof name, "boss");
        else std::snprintf(name, sizeof name, "stage%d", level + 1);
        shot(name);
    }
    a.game.mode = StageClear; a.lastMode = -1;
    for (int i = 0; i < 30; i++) frame(a, 1 / 30.0f);
    shot("stageclear");
}

} // namespace

int main(int argc, char** argv) {
    bool captureMode = false;
    const char* captureDir = ".";
    for (int i = 1; i < argc; i++) {
        if (!std::strcmp(argv[i], "--smoke")) return smokeTest();
        if (!std::strcmp(argv[i], "--capture") && i + 1 < argc) { captureMode = true; captureDir = argv[++i]; }
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    SetTraceLogLevel(captureMode ? LOG_WARNING : LOG_ERROR);
    InitWindow(1600, 900, "VICE: Project Doom");
    SetWindowMinSize(960, 540);
    SetExitKey(KEY_NULL);
    makeWindowIcon();
    installInputHooks();
    loadFonts();
    static App app;
    if (!app.renderer.init(GetScreenWidth(), GetScreenHeight())) {
        std::printf("This game needs a graphics card with OpenGL 3.3 support.\n");
        CloseWindow();
        return 2;
    }
    app.audioOk = app.audio.init();
    if (!captureMode) loadProgress(app);
    newGame(app.demo, 7);
    app.game.mode = Title;
    if (captureMode) {
        capture(app, captureDir);
    } else {
        HideCursor();
        while (!WindowShouldClose() && !app.quit) {
            bool hide = app.game.mode == Playing;
            if (hide && !IsCursorHidden()) HideCursor();
            if (!hide && IsCursorHidden()) ShowCursor();
            frame(app, std::fmin(GetFrameTime(), 0.05f));
        }
    }
    app.audio.shutdown();
    app.renderer.shutdown();
    UnloadFont(fontDisplay); UnloadFont(fontBody);
    CloseWindow();
    return 0;
}
