// VICE: Project Doom - a 3D side-scrolling action platformer.
#include "audio.h"
#include "embedded_assets.h"
#include "game.h"
#include "renderer.h"
#include "scene.h"
#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

#define GAME_VERSION "1.0.0"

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
    int menuIndex = 0, lastMode = -1, stageKills[3] = {}, stageTime[3] = {};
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
    text(fontDisplay, "QUINN HART", 34 * s, 26 * s, 15, C_CYAN, 3);
    for (int i = 0; i < p.lives; i++) {
        float x = 330 * s - i * 22 * s, y = 33 * s;
        DrawPoly({x, y}, 6, 8 * s, 30, C_GOLD);
        DrawPoly({x, y}, 6, 5 * s, 30, {120, 70, 10, 255});
    }
    // HP: 10 segments per 100 HP, overflow in gold
    for (int i = 0; i < 10; i++) {
        float x = 34 * s + i * 30 * s, y = 52 * s;
        float fill = std::fmin(1.0f, std::fmax(0.0f, (p.hp - i * 10) / 10.0f));
        DrawRectangleRounded({x, y, 26 * s, 14 * s}, 0.3f, 4, {30, 44, 60, 255});
        Color col = p.hp > 100 ? C_GOLD : (p.hp < 30 ? C_RED : C_GREEN);
        if (fill > 0) DrawRectangleRounded({x, y, 26 * s * fill, 14 * s}, 0.3f, 4, col);
    }
    char buf[96];
    std::snprintf(buf, sizeof buf, "HP %d", p.hp);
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
    if (p.doubleJump) text(fontBody, "DOUBLE JUMP", 230 * s, 26 * s, 15, {120, 200, 255, 255});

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

    // Score
    a.shownScore += (g.score - a.shownScore) * std::fmin(1.0f, GetFrameTime() * 8);
    if (std::fabs(g.score - a.shownScore) < 1) a.shownScore = float(g.score);
    panel(W - 238 * s, 16 * s, 220 * s, 62 * s);
    text(fontBody, "SCORE", W - 222 * s, 22 * s, 16, {150, 175, 195, 255});
    std::snprintf(buf, sizeof buf, "%07d", int(a.shownScore + 0.5f));
    text(fontBody, buf, W - 222 * s, 36 * s, 36, C_GOLD, 3);

    // Weapons
    const char* names[] = {"LASER WHIP", "MAGNUM", "GRENADES"};
    for (int i = 0; i < 3; i++) {
        float x = 18 * s + i * 150 * s, y = GetScreenHeight() - 78 * s;
        bool sel = p.weapon == i + 1;
        panel(x, y, 140 * s, 60 * s, sel ? Color{16, 52, 78, 230} : C_INK, sel ? C_CYAN : Color{70, 230, 255, 50});
        std::snprintf(buf, sizeof buf, "%d", i + 1);
        text(fontDisplay, buf, x + 10 * s, y + 8 * s, 14, sel ? C_CYAN : Color{90, 120, 140, 255});
        text(fontBody, names[i], x + 30 * s, y + 6 * s, 17, sel ? C_WHITEISH : Color{140, 160, 180, 255});
        std::string amount = i == 0 ? "INF" : std::to_string(i == 1 ? p.ammo : p.grenades);
        Color ac = (i == 1 && p.ammo == 0) || (i == 2 && p.grenades == 0) ? C_RED : (sel ? C_GOLD : Color{170, 150, 110, 255});
        text(fontBody, amount, x + 30 * s, y + 24 * s, 30, ac, 2);
        if (i == 1 && p.boost > 0) text(fontBody, "x2", x + 100 * s, y + 32 * s, 18, C_RED);
    }
    // Controls hint for the first seconds of each stage
    if (a.hintTime > 0) {
        float al = std::fmin(1.0f, a.hintTime);
        const char* hint = "A/D move   SPACE jump   W/S climb   E grab vine   MOUSE aim + fire   1/2/3 weapons   ESC pause";
        float w = textW(fontBody, hint, 17) + 30 * s;
        panel(W - w - 18 * s, GetScreenHeight() - 54 * s, w, 36 * s, alpha(C_INK, al), alpha(Color{70, 230, 255, 60}, al));
        text(fontBody, hint, W - w - 3 * s, GetScreenHeight() - 46 * s, 17, alpha(C_WHITEISH, al));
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
        const char* briefs[] = {"The first outbreak. Cross the site before the Gel reaches the streets.",
                                "The Gel ships out at sunset. Fight through the docks.",
                                "The source lies beyond the waterfalls. End it."};
        textC(fontBody, briefs[g.level % 3], W / 2, y + 120 * s, 22, alpha(C_WHITEISH, al), 2);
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
        {"1 / 2 / 3  or  WHEEL", "Laser whip  /  Magnum  /  Grenades"},
        {"ESC  or  P", "Pause"},
        {"F11", "Toggle fullscreen"},
        {"M", "Mute audio"},
        {"GAMEPAD", "Stick move, A jump, X fire, B vine, bumpers swap, right stick aim"},
    };
    panel(W / 2 - 430 * s, y - 16 * s, 860 * s, 11 * 38 * s + 30 * s);
    for (int i = 0; i < 11; i++) {
        text(fontDisplay, rows[i][0], W / 2 - 400 * s, y + i * 38 * s, 16, C_CYAN, 2);
        text(fontBody, rows[i][1], W / 2 - 60 * s, y + i * 38 * s - 2 * s, 21, C_WHITEISH);
    }
    textC(fontBody, "Whip vines and leaf walls to clear a path. Crumbling girders drop away and return after a few seconds.", W / 2, y + 11 * 38 * s + 26 * s, 19, {150, 175, 195, 255});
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
        "Armed with a laser whip, a Magnum and a belt of grenades, Quinn has one night to cut the",
        "supply line: from the half-built towers, through Ricardo Port, to the heart of the jungle.",
    };
    float pw = 900 * s;
    panel(W / 2 - pw / 2, 150 * s, pw, 12 * 34 * s + 36 * s);
    float al = std::fmin(1.0f, a.modeTime * 1.5f);
    for (int i = 0; i < 12; i++)
        textC(fontBody, lines[i], W / 2, 168 * s + i * 34 * s, 22, alpha(i >= 10 ? C_CYAN : C_WHITEISH, al));
    textC(fontBody, "The city doesn't know it needs saving. Quinn is going anyway.", W / 2, 150 * s + 12 * 34 * s + 56 * s, 24, alpha(C_GOLD, al), 2);
    if (int(a.time * 2) % 2 == 0) textC(fontBody, "ENTER  to begin the mission     ESC  to go back", W / 2, H - 50 * s, 20, C_WHITEISH, 2);
}

void startStage(App& a, int level) {
    loadLevel(a.game, level);
    a.game.mode = Playing;
    a.stageIntro = 3.8f;
    a.hintTime = level == 0 ? 9.0f : 0.0f;
    a.audio.setTrack(level);
    updateCamera(a, a.game, 0, true);
}

void newRun(App& a) {
    newGame(a.game, unsigned(std::time(nullptr)));
    a.shownScore = 0;
    startStage(a, 0);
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

    bool titleLike = g.mode == Title || g.mode == Help || g.mode == Story;
    if (g.mode != a.lastMode) {
        if (g.mode == StageClear) { a.audio.play(S_CLEAR, 0.9f); a.stageKills[g.level] = g.kills; a.stageTime[g.level] = int(g.elapsed); }
        if (g.mode == Victory) { a.audio.play(S_CLEAR, 1.0f, 0.9f); a.stageKills[2] = g.kills; a.stageTime[2] = int(g.elapsed); a.audio.setTrack(3); }
        if (g.mode == GameOver) { a.audio.play(S_GAMEOVER, 0.9f); a.audio.setTrack(-1); }
        if (g.mode == Title) a.audio.setTrack(3);
        a.menuIndex = 0; a.modeTime = 0; a.lastMode = g.mode;
    }

    // ---- simulation ----
    if (g.mode == Playing) {
        Input in = readInput(a);
        if (backPressed()) { g.mode = Paused; a.modeTime = 0; a.audio.play(S_SELECT); }
        else if (a.fx.hitStop > 0) a.fx.hitStop -= dt;
        else updateGame(g, in, dt);
        a.stageIntro = std::fmax(0, a.stageIntro - dt);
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
    renderWorld(a, view, vfx, true);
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
        panel(W / 2 - 200 * s, H * 0.56f - 20 * s, 400 * s, 248 * s, {4, 10, 22, 200});
        const char* items[] = {"START MISSION", "STORY", "CONTROLS", "QUIT"};
        int c = menu(a, items, 4, H * 0.56f);
        if (c == 0) newRun(a);
        if (c == 1) g.mode = Story;
        if (c == 2) g.mode = Help;
        if (c == 3) a.quit = true;
        text(fontBody, "v" GAME_VERSION, 16 * s, H - 34 * s, 18, {120, 140, 160, 255});
        std::string credit = "A game by Muhammad Musab Abdullah";
        text(fontBody, credit, W - textW(fontBody, credit, 18) - 16 * s, H - 34 * s, 18, {120, 140, 160, 255});
    } else if (g.mode == Story) {
        dim(0.8f);
        drawStory(a);
        if (backPressed() && a.modeTime > 0.1f) g.mode = Title;
        else if (confirmPressed() && a.modeTime > 0.1f) newRun(a);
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
        int lvl = win ? 2 : g.level;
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
        const char* items[] = {"RETRY FROM STAGE 1", "QUIT TO TITLE"};
        int c = menu(a, items, 2, H * 0.52f);
        if (c == 0) newRun(a);
        if (c == 1) { g.mode = Title; a.camX = 14; }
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
    a.game.mode = Title;
    for (int level = 0; level < 3; level++) {
        newGame(a.game, 99); startStage(a, level);
        const float starts[3] = {150, 1700, 1060};
        a.game.p.x = starts[level]; a.game.p.y = 480;
        for (int i = 0; i < a.game.enemyCount; i++) {
            Enemy& e = a.game.enemies[i];
            if (int(e.homeX / SCREEN_W) == currentScreen(a.game)) { e.spawned = e.active = true; }
        }
        a.game.p.weapon = 2;
        updateCamera(a, a.game, 0, true);
        for (int i = 0; i < 100; i++) {
            a.game.p.hurt = 0;
            Input in; in.right = i > 40 && i < 52; in.attack = i == 80 || i == 97; in.aiming = true;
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
        char name[32]; std::snprintf(name, sizeof name, "stage%d", level + 1);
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
