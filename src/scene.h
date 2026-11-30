#pragma once
#include "game.h"
#include "renderer.h"
#include <string>
#include <vector>

class Audio;

// Game coordinates (pixels, Y down) to world units (tiles, Y up).
inline float WX(float x) { return x / TILE; }
inline float WY(float y) { return (SCREEN_H - y) / TILE; }

struct Popup { Vector3 pos; std::string text; Color color; float life; };

// Renderer-side memory of the previous frame, used to turn state changes
// (kills, shots, crumbling tiles) into particles, sounds and popups.
struct FxState {
    int level = -1;
    int shotSerial = 0, hitSerial = 0, pickupSerial = 0, jumpSerial = 0, boltSerial = 0, explodeSerial = 0;
    int deaths = 0, score = 0, lives = 0, healthSerial = 0;
    bool enemyActive[MAX_ENEMIES] = {};
    bool enemySpawned[MAX_ENEMIES] = {};
    float enemyX[MAX_ENEMIES] = {}, enemyY[MAX_ENEMIES] = {};
    char tiles[ROWS][COLS] = {};
    bool vineCut[MAX_VINES] = {};
    int impactSerial = 0, specialSerial = 0, lavaSerial = 0, bossSerial = 0, bossPhase = 1;
    float shake = 0, muzzle = 0, hitStop = 0, hurtPulse = 0;
    float runPhase = 0, lastPx = 0;
    bool grounded = true;
    float fishWet[MAX_ENEMIES] = {};
    bool aiming = false;
    float aimX = 0, aimY = 0;   // cursor in game coordinates
    std::vector<Popup> popups;
};

StageLook stageLook(int level);
void sceneEvents(const Game& g, FxState& fx, Renderer& r, Audio* audio, float dt);
void drawScene(Renderer& r, const Game& g, FxState& fx, float time, float camX, bool showPlayer);
// Character gallery: draw one hero or enemy standing at the origin, turned by `yaw` degrees.
void drawHeroShowcase(Renderer& r, int hero, float time, float yaw, int pose);
void drawEnemyShowcase(Renderer& r, int kind, float time, float yaw);
Vector3 enemyCenter(const Enemy& e);
