#include "scene.h"
#include "audio.h"
#include <cmath>
#include <cstdio>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static float hf(int a, int b = 0) {
    unsigned h = unsigned(a) * 374761393u + unsigned(b) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xffffff) / float(0xffffff);
}
static float frand(float a, float b) { return a + (b - a) * float(GetRandomValue(0, 10000)) / 10000.0f; }
static Vector3 V(float x, float y, float z) { return {x, y, z}; }
static Vector3 mul(Vector3 c, float k) { return {c.x * k, c.y * k, c.z * k}; }

static const Vector3 Z3 = {0, 0, 0};

Vector3 enemyCenter(const Enemy& e) {
    Rect r = enemyRect(e);
    return {WX(r.x + r.w / 2), WY(r.y + r.h / 2), 0};
}

// ---------------------------------------------------------------------------
// Stage looks
// ---------------------------------------------------------------------------
StageLook stageLook(int level) {
    StageLook L{};
    if (level == 3) { // neon district: rain, magenta and cyan signage
        L.skyTop = rgb(10, 4, 26); L.skyHorizon = rgb(96, 24, 86);
        L.skySun = rgb(255, 120, 220); L.sunScreen = {0.2f, 0.8f}; L.sunSize = 0.03f;
        L.sunDir = {-0.3f, -0.8f, -0.5f}; L.sunColor = rgb(120, 90, 170);
        L.skyAmb = rgb(64, 44, 96); L.groundAmb = rgb(46, 22, 44);
        L.fogColor = rgb(62, 26, 72); L.fogDensity = 0.0135f;
        L.stars = 0.25f; L.clouds = 0.7f; L.exposure = 1.2f; L.bloom = 1.0f;
        L.grade = {1.03f, 0.95f, 1.08f};
        return L;
    }
    if (level == 4) { // frozen dam: overcast snow light
        L.skyTop = rgb(140, 160, 190); L.skyHorizon = rgb(226, 232, 242);
        L.skySun = rgb(255, 250, 240); L.sunScreen = {0.66f, 0.72f}; L.sunSize = 0.04f;
        L.sunDir = {0.4f, -0.62f, -0.6f}; L.sunColor = rgb(225, 232, 245);
        L.skyAmb = rgb(150, 166, 192); L.groundAmb = rgb(130, 134, 145);
        L.fogColor = rgb(196, 208, 224); L.fogDensity = 0.0095f;
        L.stars = 0.0f; L.clouds = 0.9f; L.exposure = 0.8f; L.bloom = 0.4f;
        L.grade = {0.97f, 1.0f, 1.06f};
        return L;
    }
    if (level == 5) { // volcanic mine: lava glow, smoke
        L.skyTop = rgb(8, 3, 3); L.skyHorizon = rgb(64, 16, 6);
        L.skySun = rgb(255, 120, 40); L.sunScreen = {0.5f, 0.1f}; L.sunSize = 0.0f;
        L.sunDir = {0.2f, -0.9f, -0.3f}; L.sunColor = rgb(110, 64, 44);
        L.skyAmb = rgb(46, 32, 30); L.groundAmb = rgb(72, 28, 12);
        L.fogColor = rgb(34, 14, 8); L.fogDensity = 0.012f;
        L.stars = 0.0f; L.clouds = 0.0f; L.exposure = 1.0f; L.bloom = 0.7f;
        L.grade = {1.05f, 0.97f, 0.92f};
        return L;
    }
    if (level == 6) { // syndicate lab: cold fluorescent, green gel
        L.skyTop = rgb(4, 8, 10); L.skyHorizon = rgb(10, 30, 28);
        L.skySun = rgb(120, 255, 180); L.sunScreen = {0.5f, 0.9f}; L.sunSize = 0.0f;
        L.sunDir = {0.3f, -0.9f, -0.4f}; L.sunColor = rgb(130, 160, 160);
        L.skyAmb = rgb(52, 72, 78); L.groundAmb = rgb(22, 34, 34);
        L.fogColor = rgb(10, 26, 26); L.fogDensity = 0.02f;
        L.stars = 0.0f; L.clouds = 0.0f; L.exposure = 1.15f; L.bloom = 0.95f;
        L.grade = {0.95f, 1.03f, 1.0f};
        return L;
    }
    if (level == 0) { // construction site at night, sodium work lights
        L.skyTop = rgb(6, 8, 22); L.skyHorizon = rgb(70, 38, 60);
        L.skySun = rgb(200, 210, 255); L.sunScreen = {0.78f, 0.78f}; L.sunSize = 0.035f;
        L.sunDir = {0.45f, -0.75f, -0.5f}; L.sunColor = rgb(95, 110, 160);
        L.skyAmb = rgb(36, 42, 72); L.groundAmb = rgb(30, 20, 18);
        L.fogColor = rgb(34, 26, 44); L.fogDensity = 0.0105f;
        L.stars = 1.0f; L.clouds = 0.35f; L.exposure = 1.25f; L.bloom = 0.85f;
        L.grade = {1.0f, 0.97f, 1.04f};
    } else if (level == 1) { // harbour at sunset
        L.skyTop = rgb(38, 52, 110); L.skyHorizon = rgb(255, 140, 70);
        L.skySun = rgb(255, 180, 90); L.sunScreen = {0.72f, 0.36f}; L.sunSize = 0.06f;
        L.sunDir = {-0.62f, -0.42f, -0.66f}; L.sunColor = rgb(255, 160, 95);
        L.skyAmb = rgb(80, 82, 128); L.groundAmb = rgb(70, 44, 34);
        L.fogColor = rgb(200, 128, 104); L.fogDensity = 0.0062f;
        L.stars = 0.0f; L.clouds = 0.8f; L.exposure = 1.05f; L.bloom = 0.65f;
        L.grade = {1.04f, 0.98f, 0.94f};
    } else { // jungle cliffs, warm morning haze
        L.skyTop = rgb(70, 140, 215); L.skyHorizon = rgb(220, 230, 205);
        L.skySun = rgb(255, 240, 200); L.sunScreen = {0.22f, 0.82f}; L.sunSize = 0.045f;
        L.sunDir = {0.5f, -0.78f, -0.38f}; L.sunColor = rgb(255, 236, 190);
        L.skyAmb = rgb(110, 140, 160); L.groundAmb = rgb(50, 62, 32);
        L.fogColor = rgb(160, 190, 185); L.fogDensity = 0.0125f;
        L.stars = 0.0f; L.clouds = 0.6f; L.exposure = 0.95f; L.bloom = 0.5f;
        L.grade = {0.98f, 1.03f, 0.97f};
    }
    return L;
}

// ---------------------------------------------------------------------------
// Particles
// ---------------------------------------------------------------------------
static void spark(Renderer& r, Vector3 p, Vector3 col, int n, float speed, float life = 0.45f, float size = 0.12f) {
    for (int i = 0; i < n; i++) {
        Particle q{};
        float a = frand(0, 2 * PI), b = frand(-1, 1);
        float s = frand(0.3f, 1.0f) * speed;
        q.pos = p; q.vel = {cosf(a) * s, sinf(a) * s + speed * 0.25f, b * s * 0.6f};
        q.color = col; q.life = q.maxLife = frand(life * 0.5f, life);
        q.size = size * frand(0.6f, 1.3f); q.endSize = 0.01f; q.gravity = 9; q.drag = 2.5f; q.blend = P_ADD;
        r.emit(q);
    }
}
static void smoke(Renderer& r, Vector3 p, Vector3 col, int n, float spread, float life = 1.4f, float size = 0.9f) {
    for (int i = 0; i < n; i++) {
        Particle q{};
        q.pos = Vector3Add(p, {frand(-spread, spread), frand(-spread, spread) * 0.5f, frand(-spread, spread) * 0.5f});
        q.vel = {frand(-0.6f, 0.6f), frand(0.4f, 1.6f), frand(-0.3f, 0.3f)};
        q.color = col; q.life = q.maxLife = frand(life * 0.6f, life);
        q.size = size * 0.5f; q.endSize = size * frand(1.2f, 2.0f); q.gravity = -0.3f; q.drag = 1.2f; q.blend = P_ALPHA;
        r.emit(q);
    }
}
static void debris(Renderer& r, Vector3 p, Vector3 col, int n, float speed, float size = 0.14f) {
    for (int i = 0; i < n; i++) {
        Particle q{};
        q.pos = Vector3Add(p, {frand(-0.3f, 0.3f), frand(-0.2f, 0.2f), frand(-0.3f, 0.3f)});
        q.vel = {frand(-1, 1) * speed, frand(0.4f, 1.2f) * speed, frand(-0.6f, 0.6f) * speed};
        q.color = mul(col, frand(0.7f, 1.1f)); q.life = q.maxLife = frand(0.8f, 1.5f);
        q.size = size * frand(0.6f, 1.4f); q.gravity = 14; q.drag = 0.4f; q.cube = true;
        q.spin = {frand(-400, 400), frand(-400, 400), frand(-400, 400)};
        r.emit(q);
    }
}

static Vector3 enemyColor(int kind) {
    switch (kind) {
        case Crawler: return rgb(230, 70, 40);
        case Jumper: return rgb(60, 150, 255);
        case Insect: return rgb(170, 255, 90);
        case Leopard: return rgb(255, 190, 70);
        case Shooter: return rgb(80, 255, 130);
        case Warrior: return rgb(255, 120, 60);
        case Brute: return rgb(120, 255, 80);
        case Drone: return rgb(255, 70, 60);
        case Spitter: return rgb(190, 255, 70);
        case Boss: return rgb(120, 255, 90);
        default: return rgb(90, 220, 255);
    }
}

static const char* pickupName(int kind) {
    switch (kind) {
        case Health: return "HEALTH +100";
        case Ammo: return "+5 ROUNDS  +1 GRENADE";
        case DamageBoost: return "MAGNUM OVERCHARGE";
        case SlowTime: return "TIME DILATION";
        default: return "DOUBLE JUMP";
    }
}
static Vector3 pickupColor(int kind) {
    switch (kind) {
        case Health: return rgb(60, 255, 150);
        case Ammo: return rgb(255, 200, 50);
        case DamageBoost: return rgb(255, 70, 60);
        case SlowTime: return rgb(180, 110, 255);
        default: return rgb(90, 200, 255);
    }
}

// Waterfalls in the jungle backdrop: one behind each water pit plus distant ones.
static bool waterfallAt(const Game& g, int i, float& x, float& top, float& z, float& width) {
    if (i < 0) return false;
    if (i < 3) {
        int s = i * 2;
        if (s >= g.screens) return false;
        x = s * 24 + 12.8f; top = 17; z = -6.5f; width = 4.6f;
        return true;
    }
    int k = i - 3;
    if (k > 8) return false;
    x = k * 17.0f + 5 + hf(k, 7) * 6; top = 14 + hf(k, 8) * 8; z = -19.5f; width = 2.2f + hf(k, 9) * 2.0f;
    return true;
}

// ---------------------------------------------------------------------------
// Events -> effects and sounds
// ---------------------------------------------------------------------------
void sceneEvents(const Game& g, FxState& fx, Renderer& r, Audio* audio, float dt) {
    auto play = [&](int s, float v = 1, float p = 1) { if (audio) audio->play(s, v, p); };
    const Player& p = g.p;
    Vector3 pc = {WX(p.x + 14), WY(p.y + (p.crouch ? 15 : 27)), 0};
    Vector3 feet = {WX(p.x + 14), WY(p.y + (p.crouch ? 30 : 54)), 0};
    if (fx.level != g.level || g.shotSerial < fx.shotSerial || g.jumpSerial < fx.jumpSerial) {
        FxState fresh; fresh.level = g.level;
        fresh.shotSerial = g.shotSerial; fresh.hitSerial = g.hitSerial; fresh.pickupSerial = g.pickupSerial;
        fresh.impactSerial = g.bulletImpactSerial; fresh.specialSerial = g.specialSerial;
        fresh.lavaSerial = g.lavaSerial; fresh.bossSerial = g.bossAttackSerial; fresh.bossPhase = g.bossPhase > 0 ? g.bossPhase : 1;
        fresh.jumpSerial = g.jumpSerial; fresh.boltSerial = g.boltSerial; fresh.explodeSerial = g.explodeSerial;
        fresh.deaths = g.deaths; fresh.score = g.score; fresh.lives = p.lives; fresh.healthSerial = g.healthSerial;
        for (int i = 0; i < MAX_ENEMIES; i++) { fresh.enemyActive[i] = g.enemies[i].active; fresh.enemySpawned[i] = g.enemies[i].spawned; }
        for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) fresh.tiles[y][x] = g.tiles[y][x];
        fresh.lastPx = p.x;
        fx = fresh;
        r.clearParticles();
    }
    fx.shake = std::fmax(0, fx.shake - dt * 2.2f);
    fx.muzzle = std::fmax(0, fx.muzzle - dt * 9);
    fx.hurtPulse = std::fmax(0, fx.hurtPulse - dt * 1.6f);

    const HeroDef& hero = heroOf(p);
    // Player shots
    if (g.shotSerial != fx.shotSerial) {
        fx.shotSerial = g.shotSerial;
        Vector3 hand = Vector3Add(pc, {p.facing * 0.45f, 0.12f, 0.15f});
        if (p.weapon == 1) {
            Vector3 tip = Vector3Add(hand, {p.facing * hero.meleeReach / TILE * 0.6f, 0, 0});
            if (p.hero == Quinn) { play(S_WHIP, 0.8f, frand(0.95f, 1.08f)); spark(r, tip, rgb(80, 240, 255), 10, 4); }
            if (p.hero == Kira) { play(S_WHIP, 0.6f, frand(1.35f, 1.5f)); spark(r, tip, rgb(255, 80, 210), 8, 3, 0.3f); }
            if (p.hero == Marcus) { play(S_LAND, 0.9f, 0.7f); play(S_WHIP, 0.5f, 0.6f); spark(r, tip, rgb(255, 170, 60), 14, 4); fx.shake = std::fmax(fx.shake, 0.25f); }
        }
        if (p.weapon == 2) {
            float pitch = p.hero == Kira ? frand(1.35f, 1.5f) : (p.hero == Marcus ? 0.72f : 1.0f);
            play(S_SHOT, p.hero == Kira ? 0.45f : 0.9f, p.boost > 0 ? pitch * 0.8f : pitch);
            fx.muzzle = 1; fx.shake = std::fmax(fx.shake, p.hero == Marcus ? 0.35f : (p.hero == Kira ? 0.08f : 0.18f));
            Vector3 mz = Vector3Add(hand, {p.facing * 0.35f, 0, 0});
            for (const auto& b : g.bullets) if (b.active && b.life > hero.gunLife - 0.03f) { mz = {WX(b.x), WY(b.y), 0.15f}; break; }
            spark(r, mz, rgb(255, 220, 120), p.hero == Marcus ? 24 : 10, 5, 0.25f, 0.16f);
            smoke(r, mz, rgb(120, 120, 120), p.hero == Marcus ? 6 : 2, 0.1f, 0.8f, 0.5f);
        }
        if (p.weapon == 3) play(p.hero == Marcus ? S_SHOT : S_THROW, 0.8f, p.hero == Marcus ? 0.55f : 1.0f);
    }
    // Bullet trails and impacts
    Vector3 bulletCol = p.boost > 0 ? rgb(255, 90, 60) : (p.hero == Kira ? rgb(255, 90, 220) : (p.hero == Marcus ? rgb(255, 160, 70) : rgb(255, 210, 110)));
    for (const auto& b : g.bullets)
        if (b.active) {
            Particle q{}; q.pos = {WX(b.x), WY(b.y), 0.1f}; q.vel = Z3;
            q.color = bulletCol; q.life = q.maxLife = p.hero == Quinn ? 0.18f : 0.1f;
            q.size = p.hero == Quinn ? 0.22f : 0.14f; q.endSize = 0.02f; q.blend = P_ADD; r.emit(q);
        }
    if (g.bulletImpactSerial != fx.impactSerial) {
        fx.impactSerial = g.bulletImpactSerial;
        spark(r, {WX(g.impactX), WY(g.impactY), 0.1f}, bulletCol, 10, 4, 0.3f);
        play(S_HIT, 0.3f, 1.4f);
    }
    if (g.grenade.active) {
        Particle q{}; q.pos = {WX(g.grenade.x + 6), WY(g.grenade.y + 6), 0}; q.vel = {0, 0.4f, 0};
        if (p.hero == Marcus) {
            q.color = rgb(255, 150, 60); q.life = q.maxLife = 0.25f; q.size = 0.35f; q.endSize = 0.05f; q.blend = P_ADD;
            r.emit(q);
            q.color = rgb(130, 125, 120); q.life = q.maxLife = 0.9f; q.size = 0.2f; q.endSize = 0.7f; q.blend = P_ALPHA; q.drag = 1;
        } else if (p.hero == Kira) {
            q.color = rgb(140, 220, 255); q.life = q.maxLife = 0.4f; q.size = 0.16f; q.endSize = 0.02f; q.blend = P_ADD;
        } else {
            q.color = rgb(150, 150, 150); q.life = q.maxLife = 0.6f; q.size = 0.15f; q.endSize = 0.45f; q.blend = P_ALPHA; q.drag = 1;
        }
        r.emit(q);
    }
    // Grenade / rocket explosions
    if (g.explodeSerial != fx.explodeSerial) {
        fx.explodeSerial = g.explodeSerial;
        Vector3 c = {WX(g.explosionX), WY(g.explosionY), 0};
        if (p.hero == Kira) {
            spark(r, c, rgb(150, 230, 255), 70, 9, 0.8f, 0.25f);
            spark(r, c, rgb(255, 255, 255), 20, 5, 0.4f, 0.4f);
            smoke(r, c, rgb(200, 230, 245), 14, 0.9f, 1.6f, 1.8f);
            debris(r, c, rgb(170, 220, 240), 14, 5, 0.12f);
            fx.shake = 0.5f;
            play(S_CRUMBLE, 0.9f, 1.6f); play(S_EXPLODE, 0.5f, 1.5f);
        } else {
            float big = p.hero == Marcus ? 1.3f : 1.0f;
            spark(r, c, rgb(255, 170, 60), int(70 * big), 11 * big, 0.7f, 0.3f);
            spark(r, c, rgb(255, 240, 200), 25, 6, 0.3f, 0.5f);
            smoke(r, c, rgb(70, 62, 58), int(22 * big), 1.0f, 2.2f, 2.2f * big);
            debris(r, c, rgb(90, 80, 70), 18, 6);
            fx.shake = 1.0f;
            play(S_EXPLODE, 1.0f, p.hero == Marcus ? 0.85f : 1.0f);
        }
        fx.hitStop = 0.05f;
    }
    // Hero specials
    if (g.specialSerial != fx.specialSerial) {
        fx.specialSerial = g.specialSerial;
        if (p.hero == Quinn) {
            for (int k = 0; k < 40; k++) {
                Particle q{}; float a = k / 40.0f * 2 * PI;
                q.pos = pc; q.vel = {cosf(a) * 9, sinf(a) * 9, 0};
                q.color = rgb(190, 130, 255); q.life = q.maxLife = 0.6f; q.size = 0.3f; q.endSize = 0.05f; q.drag = 2; q.blend = P_ADD;
                r.emit(q);
            }
            play(S_PICKUP, 0.8f, 0.6f); play(S_BOLT, 0.5f, 0.5f);
        } else if (p.hero == Kira) {
            spark(r, pc, rgb(255, 80, 220), 24, 4, 0.4f);
            play(S_WHIP, 0.8f, 0.8f); play(S_JUMP, 0.5f, 1.6f);
        } else {
            Vector3 f = {WX(p.x + 14), WY(p.y + 54), 0};
            for (int k = 0; k < 48; k++) {
                Particle q{}; float a = k / 48.0f * 2 * PI;
                q.pos = Vector3Add(f, {0, 0.1f, 0}); q.vel = {cosf(a) * 8, 0.6f, sinf(a) * 3};
                q.color = rgb(255, 170, 70); q.life = q.maxLife = 0.5f; q.size = 0.35f; q.endSize = 0.05f; q.drag = 2.5f; q.blend = P_ADD;
                r.emit(q);
            }
            smoke(r, f, rgb(140, 125, 110), 16, 1.6f, 1.2f, 1.4f);
            debris(r, f, rgb(110, 100, 90), 16, 5, 0.16f);
            fx.shake = 1.2f; fx.hitStop = 0.06f;
            play(S_EXPLODE, 0.9f, 0.7f); play(S_CRUMBLE, 0.8f, 0.8f);
        }
    }
    if (p.dash > 0) {
        for (int k = 0; k < 3; k++) {
            Particle q{}; q.pos = Vector3Add(pc, {frand(-0.2f, 0.2f), frand(-0.6f, 0.6f), frand(-0.2f, 0.2f)});
            q.color = rgb(255, 80, 220); q.life = q.maxLife = 0.35f; q.size = 0.3f; q.endSize = 0.02f; q.blend = P_ADD;
            r.emit(q);
        }
    }
    // Enemy hits, spawns and kills
    if (g.hitSerial != fx.hitSerial) {
        fx.hitSerial = g.hitSerial;
        for (int i = 0; i < g.enemyCount; i++)
            if (g.enemies[i].active && g.enemies[i].flash > 0.1f) {
                spark(r, enemyCenter(g.enemies[i]), rgb(255, 255, 255), 10, 5, 0.3f);
                play(S_HIT, 0.6f, frand(0.9f, 1.1f));
            }
    }
    for (int i = 0; i < g.enemyCount; i++) {
        const Enemy& e = g.enemies[i];
        if (e.spawned && !fx.enemySpawned[i]) {
            Vector3 c = enemyCenter(e);
            for (int k = 0; k < 16; k++) {
                Particle q{}; float a = k / 16.0f * 2 * PI;
                q.pos = Vector3Add(c, {cosf(a) * 0.8f, -0.5f, sinf(a) * 0.4f}); q.vel = {0, 2.5f, 0};
                q.color = enemyColor(e.kind); q.life = q.maxLife = 0.6f; q.size = 0.18f; q.endSize = 0.02f; q.blend = P_ADD;
                r.emit(q);
            }
        }
        if (fx.enemyActive[i] && !e.active && e.spawned) {
            Vector3 c = {WX(fx.enemyX[i]), WY(fx.enemyY[i]), 0};
            Vector3 col = enemyColor(e.kind);
            spark(r, c, col, 40, 7, 0.6f, 0.2f);
            debris(r, c, mul(col, 0.6f), 10, 5, 0.16f);
            smoke(r, c, rgb(60, 55, 60), 6, 0.4f, 1.2f, 1.2f);
            char text[16]; std::snprintf(text, sizeof text, "+%d", ENEMIES[e.kind].points);
            fx.popups.push_back({Vector3Add(c, {0, 0.6f, 0}), text, {255, 225, 120, 255}, 1.1f});
            fx.shake = std::fmax(fx.shake, 0.3f);
            fx.hitStop = 0.035f;
            play(S_KILL, 0.9f, frand(0.9f, 1.1f));
        }
        fx.enemyActive[i] = e.active; fx.enemySpawned[i] = e.spawned;
        if (e.active) { Rect rr = enemyRect(e); fx.enemyX[i] = rr.x + rr.w / 2; fx.enemyY[i] = rr.y + rr.h / 2; }
        // Fish splash when breaking the water surface.
        if (e.active && e.kind == Fish) {
            bool wet = WY(e.y + 30) < 0.7f;
            if ((wet ? 1.0f : 0.0f) != fx.fishWet[i]) {
                Vector3 c = {WX(e.x + 16), 0.5f, 0};
                for (int k = 0; k < 18; k++) {
                    Particle q{}; q.pos = c; q.vel = {frand(-2, 2), frand(2, 6), frand(-1, 1)};
                    q.color = rgb(200, 235, 255); q.life = q.maxLife = frand(0.4f, 0.8f); q.size = 0.14f; q.endSize = 0.05f;
                    q.gravity = 14; q.blend = P_ALPHA; r.emit(q);
                }
                if (std::fabs(e.x - p.x) < SCREEN_W * 0.7f) play(S_SPLASH, 0.35f, frand(0.9f, 1.2f));
                fx.fishWet[i] = wet ? 1.0f : 0.0f;
            }
        }
    }
    // Enemy bolts
    if (g.boltSerial != fx.boltSerial) {
        fx.boltSerial = g.boltSerial;
        for (const auto& b : g.bolts)
            if (b.active && b.life > 4.9f) {
                spark(r, {WX(b.x), WY(b.y + 4), 0}, rgb(140, 255, 120), 8, 3, 0.25f);
                if (std::fabs(b.x - p.x) < SCREEN_W * 0.8f) play(S_BOLT, 0.5f);
            }
    }
    for (const auto& b : g.bolts)
        if (b.active) {
            Particle q{}; q.pos = {WX(b.x + 7), WY(b.y + 4), 0}; q.color = rgb(120, 255, 110);
            q.life = q.maxLife = 0.2f; q.size = 0.25f; q.endSize = 0.02f; q.blend = P_ADD; r.emit(q);
        }
    // Pickups
    if (g.pickupSerial != fx.pickupSerial) {
        fx.pickupSerial = g.pickupSerial;
        Vector3 col = pickupColor(g.lastPickupKind);
        spark(r, pc, col, 36, 5, 0.6f, 0.18f);
        fx.popups.push_back({Vector3Add(pc, {0, 1.0f, 0}), pickupName(g.lastPickupKind), {(unsigned char)(col.x * 255), (unsigned char)(col.y * 255), (unsigned char)(col.z * 255), 255}, 1.6f});
        play(S_PICKUP, 0.8f);
    }
    // Jumps and landings
    if (g.jumpSerial != fx.jumpSerial) {
        fx.jumpSerial = g.jumpSerial;
        play(S_JUMP, 0.55f, p.jumps >= 2 ? 1.3f : 1.0f);
        if (p.jumps >= 2) spark(r, feet, rgb(90, 200, 255), 18, 3, 0.4f);
        else smoke(r, feet, rgb(150, 140, 130), 5, 0.2f, 0.6f, 0.45f);
    }
    if (p.grounded && !fx.grounded) {
        smoke(r, feet, rgb(150, 140, 130), 6, 0.25f, 0.6f, 0.5f);
        play(S_LAND, 0.35f);
    }
    fx.grounded = p.grounded;
    if (p.grounded && std::fabs(p.vx) > 1) {
        float before = fx.runPhase;
        fx.runPhase += std::fabs(p.x - fx.lastPx) / TILE;
        if (int(before * 1.4f) != int(fx.runPhase * 1.4f)) smoke(r, feet, rgb(150, 140, 130), 1, 0.1f, 0.5f, 0.35f);
    } else fx.runPhase += std::fabs(p.x - fx.lastPx) / TILE;
    fx.lastPx = p.x;

    // Damage, deaths
    if (g.deaths != fx.deaths) {
        fx.deaths = g.deaths;
        spark(r, pc, rgb(90, 220, 255), 60, 8, 0.8f, 0.22f);
        fx.shake = 1.0f; fx.hurtPulse = 1;
        play(S_DEATH, 1.0f);
    }
    if (p.hurt > 0.97f && p.hurt <= 1.0f && fx.hurtPulse < 0.5f) {
        fx.hurtPulse = 1; fx.shake = std::fmax(fx.shake, 0.45f);
        spark(r, pc, rgb(255, 80, 80), 14, 4, 0.4f);
        play(S_HURT, 0.8f);
    }
    // Tiles changing state
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < g.screens * 24; x++) {
            char now = g.tiles[y][x], was = fx.tiles[y][x];
            if (now != was) {
                Vector3 c = {x + 0.5f, 15.5f - y, 0};
                if (was == 'B' && now == 'b') { debris(r, c, rgb(160, 80, 40), 12, 3, 0.2f); smoke(r, c, rgb(110, 100, 90), 5, 0.5f); play(S_CRUMBLE, 0.7f); }
                if (was == 'b' && now == 'B') spark(r, c, rgb(255, 160, 60), 12, 2, 0.5f);
                fx.tiles[y][x] = now;
            }
        }
    for (int i = 0; i < g.vineCount; i++) {
        bool cut = g.vines[i].regrow > 0;
        if (cut && !fx.vineCut[i]) {
            const Vine& v = g.vines[i];
            Vector3 tip = {WX(v.x + sinf(v.angle) * v.length), WY(v.y + cosf(v.angle) * v.length), 0};
            debris(r, tip, rgb(60, 140, 40), 14, 3, 0.12f);
        }
        fx.vineCut[i] = cut;
    }
    // Popups age
    for (auto& pu : fx.popups) { pu.life -= dt; pu.pos.y += dt * 1.1f; }
    for (size_t i = 0; i < fx.popups.size();)
        if (fx.popups[i].life <= 0) fx.popups.erase(fx.popups.begin() + long(i)); else i++;

    // Ambient emitters
    float cx = WX(p.x);
    if (g.lavaSerial != fx.lavaSerial) {
        fx.lavaSerial = g.lavaSerial;
        Vector3 f = {cx, 1.0f, 0};
        spark(r, f, rgb(255, 150, 40), 60, 8, 0.8f, 0.3f);
        smoke(r, f, rgb(60, 50, 46), 14, 0.8f, 1.6f, 1.6f);
        play(S_EXPLODE, 0.7f, 1.3f); play(S_DEATH, 0.8f);
    }
    if (g.bossAttackSerial != fx.bossSerial) {
        fx.bossSerial = g.bossAttackSerial;
        if (g.bossIndex >= 0 && g.enemies[g.bossIndex].active) {
            Vector3 bc = enemyCenter(g.enemies[g.bossIndex]);
            bool phaseChange = g.bossPhase != fx.bossPhase;
            fx.bossPhase = g.bossPhase;
            spark(r, Vector3Add(bc, {0, 0.6f, 0}), rgb(120, 255, 90), phaseChange ? 60 : 14, phaseChange ? 9 : 4, 0.6f, 0.25f);
            play(S_BOLT, 0.8f, 0.45f);
            if (phaseChange && g.bossPhase > 1) {
                play(S_DEATH, 1.0f, 0.5f); fx.shake = 1.0f;
                fx.popups.push_back({Vector3Add(bc, {0, 2.2f, 0}), g.bossPhase == 2 ? "THE OVERLORD IS ENRAGED" : "FINAL FORM", {255, 90, 90, 255}, 2.2f});
            } else fx.shake = std::fmax(fx.shake, 0.35f);
        }
    }
    if (g.bossDefeated > 0 && g.bossDefeated < 2.4f && GetRandomValue(0, 100) < 30 && g.bossIndex >= 0) {
        Vector3 bc = {WX(fx.enemyX[g.bossIndex]), WY(fx.enemyY[g.bossIndex]), 0};
        Vector3 at = Vector3Add(bc, {frand(-1.2f, 1.2f), frand(-1.5f, 1.5f), 0.3f});
        spark(r, at, rgb(120, 255, 90), 24, 6, 0.6f, 0.3f);
        smoke(r, at, rgb(50, 70, 50), 4, 0.5f, 1.4f, 1.4f);
        if (GetRandomValue(0, 100) < 30) play(S_EXPLODE, 0.6f, frand(0.8f, 1.2f));
        fx.shake = std::fmax(fx.shake, 0.5f);
    }
    if (g.level == 3) {
        for (int k = 0; k < 6; k++) {
            Particle q{}; q.pos = {cx + frand(-18, 18), frand(10, 16), frand(-4, 4)}; q.vel = {-1.5f, -18, 0};
            q.color = rgb(170, 190, 230); q.life = q.maxLife = 0.7f; q.size = 0.05f; q.endSize = 0.05f; q.blend = P_ALPHA; r.emit(q);
        }
        if (GetRandomValue(0, 100) < 40) {
            Particle q{}; q.pos = {cx + frand(-14, 14), 2.05f, frand(-2, 2)}; q.vel = {0, 1.2f, 0};
            q.color = rgb(200, 210, 240); q.life = q.maxLife = 0.25f; q.size = 0.12f; q.endSize = 0.3f; q.blend = P_ALPHA; r.emit(q);
        }
    } else if (g.level == 4) {
        for (int k = 0; k < 3; k++) {
            Particle q{}; q.pos = {cx + frand(-20, 20), frand(8, 16), frand(-6, 5)}; q.vel = {frand(-1.5f, -0.5f), frand(-2.2f, -1.2f), frand(-0.2f, 0.2f)};
            q.color = rgb(245, 248, 255); q.life = q.maxLife = frand(4, 7); q.size = 0.09f; q.endSize = 0.09f; q.blend = P_ALPHA; r.emit(q);
        }
    } else if (g.level == 5) {
        if (GetRandomValue(0, 100) < 60) {
            Particle q{}; q.pos = {cx + frand(-18, 18), 0.8f, frand(-4, 3)}; q.vel = {frand(-0.3f, 0.3f), frand(1, 2.5f), 0};
            q.color = rgb(255, 140, 50); q.life = q.maxLife = frand(1.5f, 3); q.size = 0.07f; q.endSize = 0.02f; q.blend = P_ADD; q.drag = 0.2f; r.emit(q);
        }
    } else if (g.level == 6) {
        if (GetRandomValue(0, 100) < 25) {
            float x = std::round((cx + frand(-18, 18) - 3) / 8) * 8 + 3;
            Particle q{}; q.pos = {x + frand(-0.6f, 0.6f), 3.2f, -3.6f}; q.vel = {0, frand(0.8f, 1.6f), 0};
            q.color = rgb(160, 255, 170); q.life = q.maxLife = 3.0f; q.size = 0.12f; q.endSize = 0.05f; q.blend = P_ADD; r.emit(q);
        }
    } else if (g.level == 0) {
        if (GetRandomValue(0, 100) < 30) {
            Particle q{}; q.pos = {cx + frand(-16, 16), frand(1, 14), frand(-6, 3)}; q.vel = {frand(-0.2f, 0.2f), frand(0.05f, 0.3f), 0};
            q.color = rgb(255, 190, 120); q.life = q.maxLife = frand(2, 4); q.size = 0.05f; q.endSize = 0.05f; q.blend = P_ADD; r.emit(q);
        }
        // Welding sparks on the building frame behind the play area
        if (GetRandomValue(0, 100) < 6) {
            int col = int((cx + frand(-14, 14)) / 6);
            Vector3 w = {col * 6.0f + 0.3f, 4.5f * (1 + GetRandomValue(0, 2)) + 0.2f, -7.0f};
            spark(r, w, rgb(255, 210, 140), 12, 3, 0.7f, 0.08f);
        }
    } else if (g.level == 1) {
        if (GetRandomValue(0, 100) < 25) {
            Particle q{}; q.pos = {cx + frand(-18, 18), frand(0, 1), frand(2.5f, 6)}; q.vel = {frand(-0.4f, 0.4f), frand(0.8f, 2), 0};
            q.color = rgb(230, 230, 240); q.life = q.maxLife = frand(0.4f, 0.8f); q.size = 0.12f; q.endSize = 0.25f; q.gravity = 3; q.blend = P_ALPHA; r.emit(q);
        }
    } else {
        if (GetRandomValue(0, 100) < 22) {
            Particle q{}; q.pos = {cx + frand(-16, 16), frand(1.5f, 10), frand(-4, 3)}; q.vel = {frand(-0.3f, 0.3f), frand(-0.1f, 0.2f), frand(-0.2f, 0.2f)};
            q.color = rgb(210, 255, 120); q.life = q.maxLife = frand(2, 4); q.size = 0.07f; q.endSize = 0.04f; q.blend = P_ADD; q.drag = 0.1f; r.emit(q);
        }
        for (int i = 0; i < 12; i++) {
            float x, top, z, width;
            if (!waterfallAt(g, i, x, top, z, width)) continue;
            if (std::fabs(x - cx) > 30) continue;
            for (int k = 0; k < 2; k++) {
                Particle q{}; q.pos = {x + frand(-width / 2, width / 2), 0.6f, z + 0.8f};
                q.vel = {frand(-0.8f, 0.8f), frand(0.4f, 1.6f), frand(0.2f, 1.2f)};
                q.color = rgb(235, 245, 250); q.life = q.maxLife = frand(1.2f, 2.4f);
                q.size = 0.6f; q.endSize = 2.2f; q.drag = 0.8f; q.blend = P_ALPHA; r.emit(q);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Level geometry
// ---------------------------------------------------------------------------
static const Vector3 containerColors[] = {
    {0.66f, 0.15f, 0.11f}, {0.12f, 0.27f, 0.58f}, {0.16f, 0.46f, 0.27f}, {0.82f, 0.43f, 0.12f},
    {0.12f, 0.50f, 0.55f}, {0.78f, 0.62f, 0.16f}, {0.42f, 0.18f, 0.45f}};

static void ladder(Renderer& r, int col, int r0, int r1, int level) {
    float x = col + 0.5f, y0 = 15.0f - r1, y1 = 16.0f - r0 + 0.6f;
    Vector3 c = level == 0 ? rgb(230, 180, 40) : (level == 5 ? rgb(120, 86, 56) : (level == 3 ? rgb(60, 60, 66) : rgb(150, 155, 160)));
    float hgt = y1 - y0;
    r.box({x - 0.36f, y0 + hgt / 2, 0.45f}, {0.08f, hgt, 0.08f}, c, M_METAL);
    r.box({x + 0.36f, y0 + hgt / 2, 0.45f}, {0.08f, hgt, 0.08f}, c, M_METAL);
    for (float y = y0 + 0.2f; y < y1 - 0.1f; y += 0.33f) r.box({x, y, 0.45f}, {0.72f, 0.05f, 0.05f}, c, M_METAL);
}

static void girder(Renderer& r, float x0, float x1, float yTop, Vector3 c, float shake, float glow) {
    float len = x1 - x0, cx = (x0 + x1) / 2;
    Vector3 j = {cx + shake, 0, 0};
    r.box({j.x, yTop - 0.09f, 0}, {len, 0.18f, 2.2f}, c, M_STEEL);
    r.box({j.x, yTop - 0.5f, 0}, {len, 0.64f, 0.22f}, mul(c, 0.85f), M_STEEL, glow);
    r.box({j.x, yTop - 0.91f, 0}, {len, 0.18f, 1.6f}, c, M_STEEL);
}


static Vector3 neonColor(int k) {
    const Vector3 c[] = {{1.0f, 0.2f, 0.75f}, {0.2f, 0.9f, 1.0f}, {1.0f, 0.8f, 0.2f}, {0.6f, 0.3f, 1.0f}};
    return c[(k % 4 + 4) % 4];
}

static void railing(Renderer& r, float x0, float x1, float yTop, float z, Vector3 c) {
    float len = x1 - x0;
    r.box({(x0 + x1) / 2, yTop + 0.95f, z}, {len, 0.06f, 0.06f}, c, M_METAL);
    for (float px = x0 + 0.1f; px <= x1; px += 1.0f) r.box({px, yTop + 0.48f, z}, {0.06f, 0.95f, 0.06f}, c, M_METAL);
}

// Static tile runs for stages 4-7 ('#', 'M', 'I', 'K').
static void drawRunNew(Renderer& r, const Game& g, char t, int s, int e, int row, float time) {
    float x0 = float(s), x1 = float(e + 1), yTop = 16.0f - row, len = x1 - x0, cx = (x0 + x1) / 2;
    bool ground = row >= 14;
    if (g.level == 3) { // Neon District
        Vector3 neon = neonColor(int(hf(s / 24, 3) * 4) + s / 24);
        if (t == '#') {
            if (ground && row == 14) {
                r.box({cx, yTop - 0.5f, -0.4f}, {len, 1.0f, 5.0f}, rgb(56, 54, 64), M_CONCRETE);
                r.box({cx, yTop + 0.06f, 2.06f}, {len, 0.12f, 0.12f}, rgb(70, 70, 78), M_METAL);
                r.box({cx, yTop - 0.2f, 2.12f}, {len, 0.05f, 0.03f}, neon, M_EMISSIVE, 3.0f, 0, false);
            } else if (ground) {
                // The building below the roof drops away to a street far beneath.
                r.box({cx, yTop - 7.0f, -0.4f}, {len, 13.0f, 5.0f}, rgb(40, 38, 50), M_WINDOWS);
            } else if (len <= 1.01f && row == 13) {
                r.box({cx, yTop - 0.45f, -0.3f}, {0.9f, 0.9f, 1.3f}, rgb(120, 124, 132), M_METAL);
                r.shape(MESH_CYLINDER, MatrixIdentity(), {cx, yTop - 0.45f, 0.36f}, {0.6f, 0.04f, 0.6f}, {90, 0, 0}, rgb(40, 40, 44), M_METAL);
            } else {
                // Water tower deck
                r.box({cx, yTop - 0.15f, 0}, {len, 0.3f, 2.2f}, rgb(90, 80, 72), M_WOOD);
                r.shape(MESH_CYLINDER, MatrixIdentity(), {cx + 0.3f, yTop + 1.4f, -1.5f}, {2.4f, 2.4f, 2.4f}, Z3, rgb(110, 84, 60), M_WOOD);
                r.shape(MESH_CONE, MatrixIdentity(), {cx + 0.3f, yTop + 3.0f, -1.5f}, {2.6f, 0.9f, 2.6f}, Z3, rgb(80, 64, 52), M_WOOD);
                for (float lx : {x0 + 0.3f, x1 - 0.3f}) r.box({lx, yTop - 2.0f, -0.9f}, {0.12f, 3.6f, 0.12f}, rgb(70, 70, 76), M_METAL);
            }
        } else if (t == 'M') {
            r.box({cx, yTop - 0.07f, 0}, {len, 0.12f, 2.0f}, rgb(110, 116, 124), M_GRATE);
            r.box({cx, yTop + 0.95f, -1.1f}, {len, 1.7f, 0.12f}, rgb(30, 30, 36), M_METAL);
            r.box({cx, yTop + 0.95f, -1.02f}, {len - 0.2f, 1.45f, 0.04f}, neon, M_EMISSIVE, 2.2f + 0.6f * sinf(time * 3 + s), 0, false);
            r.light({cx, yTop + 1.2f, 0.2f}, 7, neon, 1.4f);
        }
    } else if (g.level == 4) { // Frozen Dam
        if (t == 'I') {
            float depth = ground ? 4.0f : 2.2f, z = ground ? -0.4f : 0.0f;
            r.box({cx, yTop - 0.5f, z}, {len, 1.0f, depth}, rgb(170, 210, 235), M_ICE);
            if (!ground)
                for (int k = s; k <= e; k++)
                    r.shape(MESH_CONE, MatrixIdentity(), {k + 0.5f, yTop - 1.25f, 0.7f}, {0.18f, 0.5f + hf(k, row) * 0.4f, 0.18f}, {180, 0, 0}, rgb(190, 225, 245), M_ICE);
        } else if (t == '#') {
            float depth = ground ? 4.0f : 2.4f, z = ground ? -0.4f : 0.0f;
            r.box({cx, yTop - 0.5f, z}, {len, 1.0f, depth}, row == 15 ? rgb(110, 112, 118) : rgb(150, 152, 158), M_CONCRETE);
            if (row == 14 || !ground) r.box({cx, yTop + 0.04f, z}, {len + 0.02f, 0.08f, depth}, rgb(240, 244, 250), M_PAINT);
        } else if (t == 'M') {
            Vector3 steel = rgb(120, 128, 140);
            r.box({cx, yTop - 0.07f, 0}, {len, 0.12f, 2.1f}, steel, M_GRATE);
            railing(r, x0, x1, yTop, -1.0f, rgb(200, 60, 40));
            for (float ex : {x0 + 0.25f, x1 - 0.25f}) {
                float h = yTop - 0.15f - 2;
                r.box({ex, 2 + h / 2, -0.8f}, {0.14f, h, 0.14f}, steel, M_METAL);
            }
        }
    } else if (g.level == 5) { // Volcanic Mine
        if (t == '#') {
            Vector3 rock = rgb(72, 60, 54);
            if (ground) r.box({cx, yTop - 0.5f, -0.4f}, {len, 1.0f, 4.0f}, row == 14 ? rock : mul(rock, 0.75f), M_BASALT);
            else {
                r.box({cx, yTop - 0.5f, 0}, {len, 1.0f, 2.4f}, rock, M_BASALT);
                if (len > 1.5f)
                    for (float px = x0 + 0.4f; px < x1; px += 3.0f) {
                        float h = yTop - 1 - 2;
                        r.box({px, 2 + h / 2, -1.0f}, {0.24f, h, 0.24f}, rgb(100, 72, 46), M_WOOD);
                    }
                else r.box({cx, yTop - 0.5f, 0}, {1.0f, 1.0f, 2.0f}, rock, M_BASALT);
            }
        }
    } else if (g.level == 6) { // Syndicate Lab
        if (t == '#') {
            float depth = ground ? 4.2f : 2.4f, z = ground ? -0.5f : 0.0f;
            r.box({cx, yTop - 0.5f, z}, {len, 1.0f, depth}, row == 15 ? rgb(40, 44, 50) : rgb(64, 70, 78), M_STEEL);
            if (row == 14) r.box({cx, yTop - 0.06f, 1.62f}, {len, 0.04f, 0.04f}, rgb(60, 255, 200), M_EMISSIVE, 2.5f, 0, false);
        } else if (t == 'K') {
            int dir = conveyorDir(g, s);
            r.box({cx, yTop - 0.42f, -0.2f}, {len, 0.84f, 2.6f}, rgb(60, 60, 64), M_CONVEYOR, float(dir));
            for (float ex : {x0 + 0.1f, x1 - 0.1f})
                r.shape(MESH_CYLINDER, MatrixIdentity(), {ex, yTop - 0.42f, -0.2f}, {0.8f, 2.7f, 0.8f}, {90, 0, 0}, rgb(140, 140, 150), M_METAL);
            r.box({cx, yTop + 0.08f, 1.15f}, {len, 0.16f, 0.1f}, rgb(230, 180, 40), M_HAZARD);
            r.box({cx, yTop - 1.5f, -0.2f}, {len, 1.3f, 2.4f}, rgb(46, 48, 54), M_STEEL);
            // Arrow lights showing the belt direction
            for (float ax = x0 + 0.5f; ax < x1; ax += 1.0f)
                r.box({ax + dir * 0.1f * sinf(time * 6), yTop - 0.2f, 1.12f}, {0.25f, 0.06f, 0.02f}, rgb(255, 150, 40), M_EMISSIVE, 2.5f, 0, false);
        } else if (t == 'M') {
            r.box({cx, yTop - 0.07f, 0}, {len, 0.12f, 2.1f}, rgb(110, 118, 126), M_GRATE);
            railing(r, x0, x1, yTop, -1.0f, rgb(230, 180, 40));
        }
    }
}

static void drawLevel(Renderer& r, const Game& g, float time, float camX) {
    int c0 = std::max(0, int(camX - 20)), c1 = std::min(g.screens * 24 - 1, int(camX + 20));
    const int worldCols = g.screens * 24;
    // Static runs: walk each row and merge equal neighbouring tiles.
    for (int row = 0; row < ROWS; row++) {
        int c = c0;
        while (c <= c1) {
            char t = g.tiles[row][c];
            int e = c;
            if (t == '#' || t == 'C' || t == 'M' || t == 'I' || t == 'K') {
                while (e + 1 <= c1 + 6 && e + 1 < worldCols && g.tiles[row][e + 1] == t) e++;
                // extend left so runs cut by the view don't change shape
                int s = c;
                while (s - 1 >= 0 && g.tiles[row][s - 1] == t) s--;
                float x0 = float(s), x1 = float(e + 1), yTop = 16.0f - row, len = x1 - x0, cx = (x0 + x1) / 2;
                bool ground = row >= 14;
                if (g.level >= 3) {
                    drawRunNew(r, g, t, s, e, row, time);
                } else if (g.level == 0) {
                    if (ground) {
                        Vector3 col = row == 14 ? rgb(128, 124, 116) : rgb(92, 88, 84);
                        r.box({cx, yTop - 0.5f, -0.3f}, {len, 1.0f, 6.0f}, col, M_CONCRETE);
                        if (row == 14) r.box({cx, yTop - 0.06f, 2.72f}, {len, 0.12f, 0.08f}, rgb(255, 255, 255), M_HAZARD);
                    } else {
                        girder(r, x0, x1, yTop, rgb(196, 64, 32), 0, 0);
                        // support columns down to the slab when there is ground below
                        for (float xs : {x0 + 0.3f, x1 - 0.3f}) {
                            float h = yTop - 1 - 2;
                            if (h > 0.5f) r.box({xs, 2 + h / 2, -0.95f}, {0.28f, h, 0.28f}, rgb(150, 50, 30), M_STEEL);
                        }
                    }
                } else if (g.level == 1) {
                    if (ground) {
                        if (row == 14) {
                            r.box({cx, 0.25f, -0.2f}, {len, 3.5f, 4.6f}, rgb(118, 114, 108), M_CONCRETE);
                            r.box({cx, 1.97f, 2.1f}, {len, 0.08f, 0.08f}, rgb(255, 255, 255), M_HAZARD);
                        }
                    } else if (t == 'C') {
                        // One container per run, colour picked per run start.
                        Vector3 col = containerColors[int(hf(s, row) * 7) % 7];
                        r.box({cx, yTop - 0.5f, 0}, {len, 1.0f, 2.4f}, col, M_CONTAINER);
                        for (float ex : {x0 + 0.03f, x1 - 0.03f})
                            for (int k = 0; k < 3; k++)
                                r.box({ex, yTop - 0.5f, -0.7f + k * 0.7f}, {0.07f, 0.9f, 0.06f}, mul(col, 0.7f), M_METAL);
                        // Steel stilts behind the walkway hold raised containers up
                        float stilt = yTop - 1 - 2;
                        if (stilt > 0.3f)
                            for (float ex : {x0 + 0.2f, x1 - 0.2f}) {
                                r.box({ex, 2 + stilt / 2, -1.05f}, {0.16f, stilt, 0.16f}, rgb(70, 74, 80), M_METAL);
                                r.boxM(trs({cx, 2 + stilt / 2, -1.05f}, {0, 0, ex < cx ? 35.0f : -35.0f}, {1, 1, 1}), Z3, {len * 0.55f, 0.08f, 0.08f}, Z3, rgb(70, 74, 80), M_METAL);
                            }
                    }
                    if (t == 'M') {
                        Vector3 steel = rgb(120, 128, 136);
                        r.box({cx, yTop - 0.07f, 0}, {len, 0.12f, 2.1f}, steel, M_GRATE);
                        r.box({cx, yTop - 0.18f, 1.02f}, {len, 0.14f, 0.08f}, steel, M_METAL);
                        r.box({cx, yTop - 0.18f, -1.02f}, {len, 0.14f, 0.08f}, steel, M_METAL);
                        r.box({cx, yTop + 0.95f, -1.0f}, {len, 0.06f, 0.06f}, rgb(230, 190, 40), M_METAL);
                        for (float px = x0 + 0.1f; px <= x1; px += 1.0f) r.box({px, yTop + 0.48f, -1.0f}, {0.06f, 0.95f, 0.06f}, steel, M_METAL);
                        for (float ex : {x0 + 0.25f, x1 - 0.25f}) {
                            float h = yTop - 0.15f - 2;
                            r.box({ex, 2 + h / 2, -0.8f}, {0.14f, h, 0.14f}, steel, M_METAL);
                            r.box({ex, 2 + h / 2, 0.8f}, {0.14f, h, 0.14f}, steel, M_METAL);
                        }
                    }
                } else {
                    Vector3 rock = rgb(118, 104, 90);
                    if (ground) {
                        r.box({cx, yTop - 0.5f, -0.4f}, {len, 1.0f, 4.0f}, row == 14 ? rock : mul(rock, 0.8f), M_ROCK);
                        if (row == 14) r.box({cx, yTop + 0.03f, -0.4f}, {len, 0.08f, 4.0f}, rgb(70, 130, 40), M_LEAVES);
                    } else {
                        r.box({cx, yTop - 0.5f, 0}, {len, 1.0f, 2.6f}, rock, M_ROCK);
                        r.box({cx, yTop + 0.03f, 0}, {len + 0.04f, 0.08f, 2.62f}, rgb(70, 130, 40), M_LEAVES);
                        r.box({cx, yTop - 1.1f, 0}, {len * 0.7f, 0.35f, 1.8f}, mul(rock, 0.8f), M_ROCK);
                    }
                    // Grass tufts and ferns along the front edge
                    if (row == 14 || !ground)
                        for (int k = s; k <= e; k++) {
                            if (hf(k, row) < 0.45f) continue;
                            float fx = k + hf(k, row + 3);
                            float fz = ground ? 1.4f : 1.15f;
                            for (int f = 0; f < 4; f++) {
                                float a = f * 90 + hf(k, f) * 40;
                                r.boxM(trs({fx, yTop + 0.12f, fz}, {0, a, 0}, {1, 1, 1}), {0.25f, 0, 0}, {0.5f, 0.03f, 0.14f}, {0, 0, 28}, rgb(60, 140, 45), M_LEAVES);
                            }
                        }
                }
                c = e + 1;
                continue;
            }
            c++;
        }
    }
    // Dynamic tiles
    for (int row = 0; row < ROWS; row++)
        for (int c = c0; c <= c1; c++) {
            char t = g.tiles[row][c];
            float yTop = 16.0f - row;
            if (t == 'B') {
                float timer = g.crumble[row][c];
                float sh = timer > 0 ? sinf(time * 70 + c) * 0.05f * (timer / CRUMBLE_DELAY) : 0;
                float glow = timer > 0 ? (timer / CRUMBLE_DELAY) * 2.0f : 0.15f + 0.1f * sinf(time * 3 + c);
                if (g.level == 5) {
                    // Crumbling basalt bridge over the lava
                    r.box({c + 0.5f + sh, yTop - 0.3f, 0}, {0.96f, 0.6f, 2.0f}, rgb(60, 50, 46), M_BASALT);
                    r.box({c + 0.5f + sh, yTop - 0.75f, 0}, {0.6f, 0.4f, 1.4f}, rgb(50, 42, 40), M_BASALT);
                    r.box({c + 0.5f + sh, yTop - 0.3f, 1.01f}, {0.7f, 0.04f, 0.02f}, rgb(255, 110, 30), M_EMISSIVE, 1.5f + glow * 3, 0, false);
                } else
                girder(r, float(c) + 0.02f, float(c) + 0.98f, yTop, rgb(140, 92, 70), sh, glow);
                r.box({c + 0.5f + sh, yTop - 0.5f, 0.13f}, {0.6f, 0.05f, 0.02f}, rgb(255, 120, 40), M_EMISSIVE, 1.5f + glow * 2);
            } else if (t == 'b') {
                float timer = g.crumble[row][c];
                if (timer < 1.2f) { // hologram preview just before the girder returns
                    float a = 0.5f + 0.5f * sinf(time * 20);
                    r.box({c + 0.5f, yTop - 0.09f, 1.1f}, {0.96f, 0.04f, 0.04f}, rgb(255, 140, 60), M_EMISSIVE, 1.5f * a, 0, false);
                    r.box({c + 0.5f, yTop - 0.09f, -1.1f}, {0.96f, 0.04f, 0.04f}, rgb(255, 140, 60), M_EMISSIVE, 1.5f * a, 0, false);
                }
            } else if (t == 'V') {
                float timer = g.crumble[row][c];
                float s = timer < 0 ? std::fmax(0, (timer + 0.6f) / 0.6f) : 1;
                if (s > 0.01f) {
                    float sway = sinf(time * 1.5f + c) * 2;
                    r.boxM(trs({c + 0.5f, yTop - 0.5f, 0}, {0, 0, sway}, {s, s, s}), Z3, {1.06f, 1.0f, 2.2f}, Z3, rgb(52, 118, 38), M_LEAVES);
                    for (int f = 0; f < 3; f++)
                        r.shape(MESH_SPHERE, MatrixIdentity(), {c + 0.2f + f * 0.3f, yTop - 0.2f - hf(c, f) * 0.6f, 1.12f * s}, mul(V(0.16f, 0.16f, 0.16f), s), Z3,
                                f == 1 ? rgb(255, 220, 80) : rgb(255, 90, 150), M_EMISSIVE, 1.2f);
                }
            }
        }
    if (g.level == 5)
        for (int c = c0; c <= c1; c++)
            if (g.tiles[15][c] == 'H' && (c % 2 == 0)) r.light({c + 0.5f, 1.4f, 0.6f}, 4.5f, rgb(255, 110, 30), 1.6f);
    // Laser grids: an emitter under the catwalk, a receiver on the floor, beams between.
    for (int c = c0; c <= c1; c++)
        for (int row = 0; row < ROWS; row++)
            if (g.tiles[row][c] == 'Z' && (row == 0 || g.tiles[row - 1][c] != 'Z')) {
                int e = row;
                while (e + 1 < ROWS && g.tiles[e + 1][c] == 'Z') e++;
                float top = 16.0f - row, bottom = 15.0f - e, h = top - bottom, x = c + 0.5f;
                r.box({x, top - 0.12f, 0}, {0.6f, 0.24f, 2.0f}, rgb(50, 54, 60), M_METAL);
                r.box({x, bottom + 0.08f, 0}, {0.6f, 0.16f, 2.0f}, rgb(50, 54, 60), M_METAL);
                bool on = laserOn(g, c);
                float cycle = std::fmod(g.elapsed + c * 0.21f, 3.2f);
                bool warn = !on && cycle > 2.8f && int(time * 16) % 2 == 0;
                for (int k = -2; k <= 2; k++) {
                    float strength = on ? 7.0f : (warn ? 1.5f : 0.15f);
                    r.box({x, bottom + h / 2, k * 0.4f}, {0.05f, h - 0.3f, 0.05f}, rgb(255, 40, 40), M_EMISSIVE, strength, 0, false);
                }
                if (on) r.light({x, bottom + h / 2, 0.8f}, 5, rgb(255, 40, 40), 2.0f);
            }
    // Ladders: group vertical runs
    for (int c = c0; c <= c1; c++)
        for (int row = 0; row < ROWS; row++)
            if (g.tiles[row][c] == 'L' && (row == 0 || g.tiles[row - 1][c] != 'L')) {
                int e = row;
                while (e + 1 < ROWS && g.tiles[e + 1][c] == 'L') e++;
                ladder(r, c, row, e, g.level);
            }
    // Stage-specific play-area props and lights
    int s0 = int((camX - 22) / 6), s1 = int((camX + 22) / 6);
    for (int i = s0; i <= s1; i++) {
        float x = i * 6.0f + 3;
        if (x < 0 || x > worldCols) continue;
        if (g.level == 4 && i % 3 == 0) {
            // Dam lamp posts
            r.box({x, 2 + 2.0f, -1.9f}, {0.14f, 4.0f, 0.14f}, rgb(60, 64, 70), M_METAL);
            r.box({x + 0.3f, 6.0f, -1.9f}, {0.5f, 0.16f, 0.3f}, rgb(255, 230, 190), M_EMISSIVE, 4.0f, 0, false);
            r.light({x + 0.3f, 5.6f, -1.4f}, 8, rgb(255, 220, 170), 1.2f);
        } else if (g.level == 5 && i % 2 == 0) {
            // Hanging miner's lanterns
            r.box({x, 9.0f, -1.6f}, {0.03f, 2.0f, 0.03f}, rgb(40, 40, 40), M_METAL);
            r.box({x, 7.9f, -1.6f}, {0.28f, 0.36f, 0.28f}, rgb(255, 190, 90), M_EMISSIVE, 4.0f, 0, false);
            r.light({x, 7.6f, -1.0f}, 7, rgb(255, 170, 80), 1.2f);
        } else if (g.level == 6 && i % 2 == 0) {
            r.light({x, 14.0f, 0.5f}, 10, rgb(180, 255, 240), 0.9f);
        } else if (g.level == 3 && i % 2 == 1) {
            r.light({x, 5.0f, 1.5f}, 8, neonColor(i), 0.9f);
        }
        if (g.level == 1 && i % 2 == 0) {
            // Dock lamp posts
            r.box({x, 2 + 2.2f, -1.9f}, {0.14f, 4.4f, 0.14f}, rgb(60, 64, 70), M_METAL);
            r.box({x + 0.35f, 6.45f, -1.9f}, {0.8f, 0.1f, 0.1f}, rgb(60, 64, 70), M_METAL);
            r.box({x + 0.7f, 6.32f, -1.9f}, {0.36f, 0.14f, 0.26f}, rgb(255, 220, 160), M_EMISSIVE, 4.0f, 0, false);
            r.light({x + 0.7f, 6.0f, -1.5f}, 9.0f, rgb(255, 200, 140), 1.3f);
            // Bollards and fenders along the quay edge
            r.shape(MESH_CYLINDER, MatrixIdentity(), {x + 3, 2.3f, 1.75f}, {0.4f, 0.6f, 0.4f}, Z3, rgb(30, 30, 34), M_METAL);
            r.shape(MESH_CYLINDER, MatrixIdentity(), {x + 3, 2.62f, 1.75f}, {0.5f, 0.08f, 0.5f}, Z3, rgb(230, 180, 40), M_PAINT);
            r.shape(MESH_CYLINDER, MatrixIdentity(), {x + 1.5f, 0.9f, 2.2f}, {0.7f, 0.5f, 0.7f}, {90, 0, 0}, rgb(22, 22, 22), M_PAINT);
        } else if (g.level == 2 && i % 3 == 0) {
            // Glowing mushrooms on the ground
            int col = int(x);
            if (col < worldCols && g.tiles[14][col] == '#') {
                for (int k = 0; k < 3; k++) {
                    float mx = x + k * 0.35f - 0.3f, mh = 0.25f + hf(i, k) * 0.25f;
                    r.box({mx, 2 + mh / 2, -1.6f + k * 0.2f}, {0.06f, mh, 0.06f}, rgb(220, 220, 200), M_PAINT);
                    r.shape(MESH_SPHERE, MatrixIdentity(), {mx, 2 + mh, -1.6f + k * 0.2f}, {0.3f, 0.13f, 0.3f}, Z3, rgb(80, 240, 255), M_EMISSIVE, 2.5f);
                }
                r.light({x, 2.6f, -1.2f}, 4.0f, rgb(80, 230, 255), 1.0f);
            }
        }
    }
    if (g.level == 0) {
        // Red beacons at the lips of each pit
        for (int c = c0; c <= c1; c++) {
            bool edge = g.tiles[14][c] == '#' && ((c + 1 < worldCols && g.tiles[14][c + 1] == '.') || (c > 0 && g.tiles[14][c - 1] == '.'));
            if (!edge) continue;
            float x = (c + 1 < worldCols && g.tiles[14][c + 1] == '.') ? c + 0.8f : c + 0.2f;
            float blink = 0.5f + 0.5f * sinf(time * 5 + c);
            r.box({x, 2.45f, 1.8f}, {0.1f, 0.9f, 0.1f}, rgb(230, 180, 40), M_HAZARD);
            r.shape(MESH_SPHERE, MatrixIdentity(), {x, 2.95f, 1.8f}, {0.2f, 0.2f, 0.2f}, Z3, rgb(255, 40, 30), M_EMISSIVE, 1.0f + blink * 4);
            r.light({x, 3.1f, 1.8f}, 5.0f, rgb(255, 40, 30), 0.6f + blink * 1.5f);
        }
        // Traffic cones and barrels on the slab behind the action
        for (int c = c0; c <= c1; c++) {
            if (g.tiles[14][c] != '#' || hf(c, 41) < 0.82f) continue;
            float x = c + 0.5f;
            if (hf(c, 42) < 0.5f) {
                r.shape(MESH_CYLINDER, MatrixIdentity(), {x, 2.45f, -2.6f}, {0.62f, 0.9f, 0.62f}, Z3, rgb(220, 90, 30), M_PAINT);
                r.shape(MESH_CYLINDER, MatrixIdentity(), {x, 2.6f, -2.6f}, {0.64f, 0.08f, 0.64f}, Z3, rgb(240, 240, 240), M_PAINT);
            } else {
                r.shape(MESH_CONE, MatrixIdentity(), {x, 2.35f, -2.4f}, {0.4f, 0.7f, 0.4f}, Z3, rgb(255, 110, 20), M_PAINT);
                r.box({x, 2.03f, -2.4f}, {0.5f, 0.06f, 0.5f}, rgb(255, 110, 20), M_PAINT);
            }
        }
    }
    // Swinging jungle vines
    for (int i = 0; i < g.vineCount; i++) {
        const Vine& v = g.vines[i];
        float px = WX(v.x), py = WY(v.y);
        if (std::fabs(px - camX) > 22) continue;
        r.box({px, py + 0.1f, 0}, {0.5f, 0.25f, 0.5f}, rgb(90, 70, 50), M_WOOD);
        float len = v.regrow > 0 ? (v.regrow < 0.8f ? (1 - v.regrow / 0.8f) : 0.08f) * v.length / TILE : v.length / TILE;
        Matrix root = joint(MatrixIdentity(), {px, py, 0}, {0, 0, -v.angle * RAD2DEG});
        int segs = 14;
        for (int k = 0; k < segs; k++) {
            float t0 = len * k / segs;
            float wob = sinf(time * 2 + k * 0.6f + i) * 2;
            r.boxM(root, {0, -t0 - len / segs / 2, 0}, {0.11f, len / segs + 0.02f, 0.11f}, {0, 0, wob}, rgb(110, 76, 44), M_WOOD);
            if (k % 3 == 1) r.boxM(root, {0.12f, -t0, 0.05f}, {0.26f, 0.03f, 0.14f}, {0, 0, -30}, rgb(60, 140, 40), M_LEAVES);
        }
        if (v.regrow <= 0) r.shape(MESH_SPHERE, root, {0, -len, 0}, {0.3f, 0.22f, 0.3f}, Z3, rgb(150, 100, 60), M_WOOD);
    }
}

// ---------------------------------------------------------------------------
// Backdrops (parallax 3D scenery)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Backdrops for stages 4-7
// ---------------------------------------------------------------------------
static void drawBackdropNew(Renderer& r, const Game& g, float time, float camX) {
    if (g.level == 3) {
        // Street far below the rooftops
        r.box({camX, -14.5f, -40}, {320, 1.0f, 140}, rgb(20, 18, 26), M_CONCRETE, 0, 0, false);
        for (int i = int((camX - 60) / 10); i <= int((camX + 60) / 10); i++)
            r.shape(MESH_SPHERE, MatrixIdentity(), {i * 10.0f, -13.6f, 4.0f}, {0.4f, 0.4f, 0.4f}, Z3, rgb(255, 200, 120), M_EMISSIVE, 6);
        // Near tower canyon
        for (int i = int((camX - 50) / 9); i <= int((camX + 50) / 9); i++) {
            float x = i * 9.0f + hf(i, 1) * 3, z = -26 - hf(i, 2) * 14, h = 18 + hf(i, 3) * 26, w = 6 + hf(i, 4) * 3;
            r.box({x, h / 2 - 14, z}, {w, h, 7}, rgb(24, 20, 34), M_WINDOWS, 0, 0, false);
            Vector3 nc = neonColor(i);
            // Vertical neon sign and a rooftop beacon
            r.box({x + w / 2 + 0.3f, 2 + hf(i, 5) * 10, z + 2.5f}, {0.5f, 5 + hf(i, 6) * 4, 0.3f}, nc, M_EMISSIVE, 3.5f, 0, false);
            if (hf(i, 7) < 0.5f) r.box({x, h - 14 + 1.2f, z + 3.6f}, {w * 0.8f, 2.4f, 0.2f}, neonColor(i + 1), M_EMISSIVE, 1.8f + sinf(time * 2 + i) * 0.8f, 0, false);
            r.shape(MESH_SPHERE, MatrixIdentity(), {x, h - 14 + 0.5f, z}, {0.5f, 0.5f, 0.5f}, Z3, rgb(255, 40, 40), M_EMISSIVE, fmodf(time + i * 0.3f, 1.5f) < 0.2f ? 9 : 1);
        }
        // Far skyline
        for (int i = int((camX - 120) / 8); i <= int((camX + 120) / 8); i++) {
            float x = i * 8.0f + hf(i, 11) * 4, z = -70 - hf(i, 12) * 40, h = 30 + hf(i, 13) * 60;
            r.box({x, h / 2 - 14, z}, {6 + hf(i, 14) * 5, h, 8}, rgb(30, 26, 44), M_WINDOWS, 0, 0, false);
        }
        // Flying cars crossing the canyon
        for (int k = 0; k < 6; k++) {
            float lane = fmodf(time * (6 + k * 2) + k * 37, 140.0f) - 70;
            float dir = k % 2 ? 1.0f : -1.0f;
            Vector3 p = {camX + lane * dir, 8 + k * 2.2f, -10.0f - k * 4};
            r.box(p, {1.6f, 0.4f, 0.8f}, rgb(40, 40, 50), M_METAL, 0, 0, false);
            r.box(Vector3Add(p, {-0.85f * dir, 0, 0}), {0.08f, 0.2f, 0.6f}, rgb(255, 50, 60), M_EMISSIVE, 6, 0, false);
            r.box(Vector3Add(p, {0.85f * dir, 0, 0}), {0.08f, 0.2f, 0.6f}, rgb(220, 240, 255), M_EMISSIVE, 6, 0, false);
        }
    } else if (g.level == 4) {
        r.water({camX, 0.4f, -30}, {320, 140}, rgb(60, 100, 130));
        // The dam wall with frozen spillways
        r.box({camX, 12, -26}, {320, 30, 6}, rgb(150, 152, 158), M_CONCRETE, 0, 0, false);
        r.box({camX, 27.3f, -26}, {320, 0.6f, 6.2f}, rgb(240, 244, 250), M_PAINT, 0, 0, false);
        for (int i = int((camX - 60) / 14); i <= int((camX + 60) / 14); i++) {
            float x = i * 14.0f + 4;
            r.box({x, 13, -22.8f}, {3.0f, 26, 0.6f}, rgb(180, 215, 235), M_ICE, 0, 0, false);
            r.box({x - 2.2f, 13, -22.6f}, {0.8f, 28, 1.4f}, rgb(130, 132, 140), M_CONCRETE, 0, 0, false);
        }
        // Snowy pines between the play area and the dam
        for (int i = int((camX - 30) / 4); i <= int((camX + 30) / 4); i++) {
            float x = i * 4.0f + hf(i, 1) * 2, z = -6 - hf(i, 2) * 10, h = 4 + hf(i, 3) * 4;
            r.shape(MESH_CYLINDER, MatrixIdentity(), {x, h * 0.15f, z}, {0.35f, h * 0.3f, 0.35f}, Z3, rgb(80, 60, 44), M_WOOD);
            for (int k = 0; k < 3; k++) {
                float sz = (1.6f - k * 0.4f) * h * 0.3f;
                r.shape(MESH_CONE, MatrixIdentity(), {x, h * (0.3f + k * 0.22f), z}, {sz * 2, h * 0.32f, sz * 2}, Z3, rgb(30, 62, 44), M_LEAVES);
                r.shape(MESH_CONE, MatrixIdentity(), {x, h * (0.3f + k * 0.22f) + h * 0.1f, z}, {sz * 1.1f, h * 0.14f, sz * 1.1f}, Z3, rgb(236, 242, 250), M_PAINT);
            }
        }
        // Snowy mountains
        for (int i = int((camX - 200) / 36); i <= int((camX + 200) / 36); i++)
            r.boxM(trs({i * 36.0f + hf(i, 1) * 12, -6, -120 - hf(i, 2) * 40}, {0, hf(i, 6) * 25, 45}, {1, 1, 1}), Z3, {38 + hf(i, 3) * 30, 38 + hf(i, 3) * 30, 30}, Z3, rgb(110, 112, 124), M_SNOWROCK);
    } else if (g.level == 5) {
        r.water({camX, 0.55f, -30}, {320, 140}, rgb(255, 120, 30), M_LAVA);
        // Cave walls and ceiling
        for (int i = int((camX - 40) / 6); i <= int((camX + 40) / 6); i++) {
            float x = i * 6.0f + hf(i, 1) * 2;
            r.boxM(trs({x, 8, -9 - hf(i, 2) * 4}, {hf(i, 3) * 20 - 10, hf(i, 4) * 40, hf(i, 5) * 10 - 5}, {1, 1, 1}), Z3, {7, 22, 5}, Z3, rgb(56, 46, 42), M_BASALT);
            r.boxM(trs({x, 19 + hf(i, 6) * 2, -2}, {hf(i, 7) * 30, 0, hf(i, 8) * 20 - 10}, {1, 1, 1}), Z3, {7, 4, 14}, Z3, rgb(48, 40, 36), M_BASALT);
            r.shape(MESH_CONE, MatrixIdentity(), {x + 1.5f, 16.0f, -3 - hf(i, 9) * 4}, {0.8f, 3 + hf(i, 10) * 3, 0.8f}, {180, 0, 0}, rgb(60, 50, 46), M_BASALT);
            // Gel crystals in the walls
            if (hf(i, 11) < 0.5f) {
                for (int k = 0; k < 3; k++)
                    r.shape(MESH_GEM, MatrixIdentity(), {x - 1 + k * 0.6f, 4 + hf(i, k) * 6, -6.5f}, {0.5f, 1.2f, 0.5f}, {0, 0, -20.0f + k * 20}, rgb(120, 255, 90), M_EMISSIVE, 2.2f);
                r.light({x - 0.4f, 6, -5.5f}, 6, rgb(120, 255, 90), 1.0f);
            }
            // Lava falls
            if (hf(i, 12) < 0.18f) {
                r.box({x, 9, -7.0f}, {1.6f, 18, 0.5f}, rgb(255, 120, 30), M_EMISSIVE, 3.0f + sinf(time * 3 + i) * 0.5f, 0, false);
                r.light({x, 3, -5.5f}, 10, rgb(255, 120, 40), 2.0f);
            }
        }
        // Mine rails and an abandoned cart along the back wall
        r.box({camX, 2.05f, -2.0f}, {80, 0.06f, 0.08f}, rgb(120, 110, 100), M_METAL);
        r.box({camX, 2.05f, -2.6f}, {80, 0.06f, 0.08f}, rgb(120, 110, 100), M_METAL);
        for (int i = int((camX - 40) / 26); i <= int((camX + 40) / 26); i++) {
            float x = i * 26.0f + 6;
            if (x < 0 || x > g.screens * 24) continue;
            r.box({x, 2.6f, -2.3f}, {1.6f, 0.9f, 1.1f}, rgb(90, 70, 56), M_METAL);
            r.box({x, 3.1f, -2.3f}, {1.4f, 0.3f, 0.9f}, rgb(255, 200, 120), M_EMISSIVE, 0.4f);
        }
    } else {
        // Syndicate lab: wall panels, gel tanks, pipes and ceiling
        r.box({camX, 9, -6.5f}, {320, 22, 1}, rgb(36, 40, 46), M_STEEL, 0, 0, false);
        r.box({camX, 17.5f, -1}, {320, 1, 14}, rgb(30, 34, 40), M_STEEL, 0, 0, false);
        for (int i = int((camX - 30) / 4); i <= int((camX + 30) / 4); i++) {
            float x = i * 4.0f;
            r.box({x, 9, -5.9f}, {0.12f, 22, 0.2f}, rgb(60, 66, 74), M_METAL, 0, 0, false);
            r.box({x + 2, 15.5f, -5.95f}, {3.2f, 0.06f, 0.05f}, rgb(60, 255, 200), M_EMISSIVE, 2.0f, 0, false);
            r.box({x + 2, 17.0f, 0}, {2.6f, 0.1f, 1.0f}, rgb(220, 255, 250), M_EMISSIVE, 2.5f, 0, false);
        }
        for (int i = int((camX - 40) / 8); i <= int((camX + 40) / 8); i++) {
            float x = i * 8.0f + 3;
            // Glass tank of glowing gel with something floating inside
            r.shape(MESH_CYLINDER, MatrixIdentity(), {x, 2.4f, -3.6f}, {2.2f, 0.8f, 2.2f}, Z3, rgb(60, 64, 72), M_METAL);
            r.shape(MESH_CYLINDER, MatrixIdentity(), {x, 5.4f, -3.6f}, {1.9f, 5.2f, 1.9f}, Z3, rgb(60, 255, 120), M_EMISSIVE, 1.4f + 0.3f * sinf(time * 2 + i), 0);
            r.shape(MESH_CYLINDER, MatrixIdentity(), {x, 8.3f, -3.6f}, {2.2f, 0.6f, 2.2f}, Z3, rgb(60, 64, 72), M_METAL);
            r.shape(MESH_SPHERE, MatrixIdentity(), {x, 5.4f + sinf(time + i) * 0.3f, -3.6f}, {0.8f, 1.3f, 0.6f}, {0, time * 20, 0}, rgb(30, 50, 40), M_SKIN);
            r.light({x, 5.4f, -2.0f}, 7, rgb(60, 255, 120), 1.1f);
            r.box({x, 12.5f, -4.5f}, {8, 0.5f, 0.5f}, rgb(90, 96, 104), M_METAL, 0, 0, false);
            r.box({x, 13.4f, -4.8f}, {8, 0.35f, 0.35f}, rgb(160, 60, 40), M_METAL, 0, 0, false);
        }
        // Boss arena markings
        float arena = (g.screens - 1) * 24.0f + 12;
        if (std::fabs(arena - camX) < 30) {
            r.shape(MESH_CYLINDER, MatrixIdentity(), {arena, 2.01f, -0.5f}, {9, 0.02f, 3.6f}, Z3, rgb(120, 20, 30), M_PAINT);
            r.shape(MESH_CYLINDER, MatrixIdentity(), {arena, 2.02f, -0.5f}, {6, 0.02f, 2.4f}, Z3, rgb(255, 40, 60), M_EMISSIVE, 0.25f + 0.15f * sinf(time * 2));
            for (int k = 0; k < 4; k++)
                r.box({arena - 4.5f + k * 3, 9, -5.8f}, {0.2f, 4, 0.1f}, rgb(255, 40, 60), M_EMISSIVE, 0.4f, 0, false);
        }
    }
}
static void drawBackdrop(Renderer& r, const Game& g, float time, float camX) {
    if (g.level >= 3) { drawBackdropNew(r, g, time, camX); return; }
    float worldW = g.screens * 24.0f;
    if (g.level == 0) {
        r.box({camX, -0.6f, -60}, {320, 1.2f, 116}, rgb(40, 38, 40), M_CONCRETE, 0, 0, false);
        // Half-built tower frame right behind the action
        for (int i = int((camX - 24) / 6); i <= int((camX + 24) / 6); i++) {
            float x = i * 6.0f;
            Vector3 steel = rgb(72, 34, 28);
            r.box({x, 9, -9.0f}, {0.45f, 18, 0.45f}, steel, M_STEEL);
            r.box({x, 9, -13.0f}, {0.45f, 18, 0.45f}, steel, M_STEEL);
            for (int f = 1; f <= 3; f++) {
                float y = f * 4.5f;
                if (f == 2 && hf(i, 77) < 0.5f) continue;
                r.box({x + 3, y, -9.0f}, {6, 0.4f, 0.35f}, steel, M_STEEL);
                if (hf(i, f) < 0.6f) r.box({x + 3, y - 0.3f, -11.0f}, {6.1f, 0.25f, 4.4f}, rgb(80, 78, 76), M_CONCRETE);
                if (hf(i, f + 10) < 0.25f) {
                    r.box({x + 3, y - 0.8f, -9.1f}, {0.5f, 0.3f, 0.3f}, rgb(255, 200, 120), M_EMISSIVE, 6, 0, false);
                    r.light({x + 3, y - 1.2f, -8.0f}, 10, rgb(255, 170, 90), 1.4f);
                }
            }
            if (hf(i, 30) < 0.5f) r.boxM(trs({x + 3, 2.25f, -9.0f}, {0, 0, 37}, {1, 1, 1}), Z3, {7.4f, 0.25f, 0.25f}, Z3, steel, M_STEEL);
            // Chain-link fence at the back edge of the slab
            r.box({x + 3, 3.1f, -3.25f}, {6, 2.2f, 0.04f}, rgb(150, 150, 150), M_GRATE);
            r.box({x, 3.1f, -3.25f}, {0.1f, 2.3f, 0.1f}, rgb(120, 120, 120), M_METAL);
        }
        // Tower cranes
        for (int i = int((camX - 60) / 38); i <= int((camX + 60) / 38); i++) {
            float x = i * 38.0f + 10, z = -30, h = 30 + hf(i, 3) * 8;
            Vector3 y = rgb(220, 160, 30);
            for (int k = 0; k < 4; k++) r.box({x + (k % 2 ? 0.6f : -0.6f), h / 2, z + (k / 2 ? 0.6f : -0.6f)}, {0.18f, h, 0.18f}, y, M_STEEL, 0, 0, false);
            for (float yy = 1; yy < h; yy += 2.0f) r.boxM(trs({x, yy, z + 0.6f}, {0, 0, 45}, {1, 1, 1}), Z3, {1.7f, 0.1f, 0.1f}, Z3, y, M_STEEL);
            float dir = hf(i, 4) < 0.5f ? 1 : -1;
            r.box({x + dir * 10, h + 0.5f, z}, {26, 0.8f, 0.9f}, y, M_STEEL, 0, 0, false);
            r.box({x - dir * 4, h + 0.3f, z}, {3, 1.4f, 1.6f}, rgb(80, 80, 85), M_CONCRETE, 0, 0, false);
            r.box({x + dir * 1.2f, h - 1.0f, z + 0.9f}, {1.4f, 1.2f, 1.2f}, rgb(230, 230, 220), M_PAINT, 0, 0, false);
            float hookX = x + dir * (8 + 6 * sinf(time * 0.1f + i));
            float cable = 10 + 4 * hf(i, 5);
            r.box({hookX, h - cable / 2, z}, {0.05f, cable, 0.05f}, rgb(40, 40, 40), M_METAL, 0, 0, false);
            r.box({hookX, h - cable - 0.6f, z}, {2.4f, 1.0f, 1.2f}, rgb(160, 60, 30), M_STEEL, 0, 0, false);
            float blink = fmodf(time + i, 1.4f) < 0.25f ? 8 : 0.5f;
            r.shape(MESH_SPHERE, MatrixIdentity(), {x + dir * 23, h + 1.1f, z}, {0.4f, 0.4f, 0.4f}, Z3, rgb(255, 30, 20), M_EMISSIVE, blink);
            r.shape(MESH_SPHERE, MatrixIdentity(), {x, h + 2.2f, z}, {0.4f, 0.4f, 0.4f}, Z3, rgb(255, 30, 20), M_EMISSIVE, blink);
        }
        // City skyline
        for (int i = int((camX - 110) / 7); i <= int((camX + 110) / 7); i++) {
            float x = i * 7.0f + hf(i, 1) * 3, z = -80 - hf(i, 2) * 40, h = 14 + hf(i, 3) * hf(i, 4) * 50, wd = 4 + hf(i, 5) * 5;
            r.box({x, h / 2 - 1, z}, {wd, h, 6}, rgb(38, 44, 64), M_WINDOWS, 0, 0, false);
            if (hf(i, 6) < 0.3f) r.box({x, h + 1.5f, z}, {0.2f, 3, 0.2f}, rgb(60, 60, 60), M_METAL, 0, 0, false),
                                 r.shape(MESH_SPHERE, MatrixIdentity(), {x, h + 3.1f, z}, {0.5f, 0.5f, 0.5f}, Z3, rgb(255, 40, 30), M_EMISSIVE, fmodf(time + i * 0.37f, 2) < 0.3f ? 10 : 1);
        }
    } else if (g.level == 1) {
        r.water({camX, -0.35f, -50}, {320, 140}, rgb(30, 70, 100));
        // Far pier with container stacks and ship-to-shore cranes
        r.box({camX, 0.4f, -17}, {320, 2.4f, 8}, rgb(96, 92, 88), M_CONCRETE, 0, 0, false);
        for (int i = int((camX - 50) / 3.2f); i <= int((camX + 50) / 3.2f); i++) {
            float x = i * 3.2f;
            int stack = 1 + int(hf(i, 1) * 4);
            for (int k = 0; k < stack; k++)
                for (int row = 0; row < 2; row++)
                    r.box({x, 1.6f + 0.6f + k * 1.25f, -15.5f - row * 2.6f}, {3.0f, 1.2f, 2.4f}, containerColors[int(hf(i * 7 + k, row) * 7) % 7], M_CONTAINER, 0, 0, false);
        }
        for (int i = int((camX - 70) / 30); i <= int((camX + 70) / 30); i++) {
            float x = i * 30.0f + 8;
            Vector3 c = i % 2 ? rgb(200, 60, 40) : rgb(60, 120, 180);
            for (float lz : {-13.5f, -20.5f}) for (float lx : {-3.0f, 3.0f}) r.box({x + lx, 9, lz}, {0.8f, 16, 0.8f}, c, M_STEEL, 0, 0, false);
            r.box({x, 17.2f, -17}, {7.6f, 1.2f, 8.2f}, c, M_STEEL, 0, 0, false);
            r.box({x, 17.9f, -9}, {1.4f, 0.9f, 26}, c, M_STEEL, 0, 0, false);
            r.box({x, 16.4f, -9 + 6 * sinf(time * 0.15f + i)}, {1.8f, 1.4f, 1.8f}, rgb(230, 230, 220), M_PAINT, 0, 0, false);
            r.shape(MESH_SPHERE, MatrixIdentity(), {x, 18.6f, 3.8f}, {0.35f, 0.35f, 0.35f}, Z3, rgb(255, 50, 30), M_EMISSIVE, fmodf(time + i, 1.2f) < 0.2f ? 9 : 1);
        }
        // Ships at anchor
        for (int i = int((camX - 120) / 80); i <= int((camX + 120) / 80); i++) {
            float x = i * 80.0f + hf(i, 3) * 20, z = -45 - hf(i, 4) * 15;
            Vector3 hull = hf(i, 5) < 0.5f ? rgb(120, 30, 26) : rgb(28, 50, 80);
            r.box({x, 1.2f, z}, {44, 4.4f, 8}, hull, M_PAINT, 0, 0, false);
            r.box({x, 3.6f, z}, {44, 0.5f, 8.2f}, rgb(220, 220, 215), M_PAINT, 0, 0, false);
            r.box({x - 15, 7.5f, z}, {7, 7, 6.5f}, rgb(230, 228, 220), M_WINDOWS, 0, 0, false);
            r.box({x - 15, 12, z}, {2, 3, 2}, rgb(200, 60, 40), M_PAINT, 0, 0, false);
            for (int k = 0; k < 6; k++)
                for (int st = 0; st < 3; st++)
                    r.box({x - 6 + k * 3.4f, 4.6f + st * 1.25f, z}, {3.2f, 1.2f, 7.4f}, containerColors[int(hf(i * 11 + k, st) * 7) % 7], M_CONTAINER, 0, 0, false);
        }
        // Lighthouse and hills on the far shore
        float lx = worldW * 0.6f;
        r.shape(MESH_CYLINDER, MatrixIdentity(), {lx, 9, -95}, {4, 18, 4}, Z3, rgb(235, 235, 230), M_PAINT);
        r.shape(MESH_CYLINDER, MatrixIdentity(), {lx, 13, -95}, {4.1f, 2.5f, 4.1f}, Z3, rgb(200, 40, 40), M_PAINT);
        r.shape(MESH_SPHERE, MatrixIdentity(), {lx, 19, -95}, {3, 3, 3}, Z3, rgb(255, 240, 200), M_EMISSIVE, 6);
        for (int i = int((camX - 200) / 30); i <= int((camX + 200) / 30); i++)
            r.boxM(trs({i * 30.0f + hf(i, 1) * 10, -6, -170 - hf(i, 2) * 30}, {0, 0, 45}, {1, 1, 1}), Z3, {24 + hf(i, 3) * 24, 24 + hf(i, 3) * 24, 20}, Z3, rgb(52, 44, 66), M_ROCK);
    } else {
        r.water({camX, 0.45f, -40}, {320, 140}, rgb(40, 110, 100));
        // Cliffs
        for (int i = int((camX - 60) / 16); i <= int((camX + 60) / 16); i++) {
            float x = i * 16.0f + hf(i, 1) * 5, h = 14 + hf(i, 2) * 12, z = -24 - hf(i, 3) * 6;
            r.boxM(trs({x, h / 2 - 1, z}, {0, (hf(i, 4) - 0.5f) * 30, (hf(i, 5) - 0.5f) * 6}, {1, 1, 1}), Z3, {11 + hf(i, 6) * 6, h, 9}, Z3, rgb(120, 108, 96), M_ROCK);
            r.boxM(trs({x + 3, h * 0.35f, z + 4}, {0, 20, 0}, {1, 1, 1}), Z3, {6, h * 0.7f, 5}, Z3, rgb(105, 96, 86), M_ROCK);
            // Canopy on the cliff tops
            for (int k = 0; k < 3; k++)
                r.shape(MESH_SPHERE, MatrixIdentity(), {x - 3 + k * 3, h - 0.5f + hf(i, k) * 1.5f, z + 1}, {4.5f, 3.0f, 4.5f}, Z3, rgb(50, 110, 40), M_LEAVES);
        }
        // Waterfalls
        for (int i = 0; i < 12; i++) {
            float x, top, z, width;
            if (!waterfallAt(g, i, x, top, z, width)) continue;
            if (std::fabs(x - camX) > 50) continue;
            r.box({x, top / 2, z}, {width, top, 0.5f}, rgb(150, 200, 225), M_WATERFALL, 0, 0, false);
            r.box({x, top + 0.2f, z - 1.2f}, {width + 3, 1.2f, 3}, rgb(110, 100, 90), M_ROCK, 0, 0, false);
            r.box({x - width / 2 - 1.3f, top / 2, z - 0.6f}, {2.6f, top, 2.4f}, rgb(100, 92, 82), M_ROCK, 0, 0, false);
            r.box({x + width / 2 + 1.3f, top / 2, z - 0.6f}, {2.6f, top, 2.4f}, rgb(100, 92, 82), M_ROCK, 0, 0, false);
        }
        // Trees between the play area and the cliffs
        for (int i = int((camX - 30) / 7); i <= int((camX + 30) / 7); i++) {
            float x = i * 7.0f + hf(i, 1) * 3, z = -8 - hf(i, 2) * 6;
            bool nearFall = false;
            for (int k = 0; k < 3; k++) { float wx, wt, wz, ww; if (waterfallAt(g, k, wx, wt, wz, ww) && std::fabs(wx - x) < 5) nearFall = true; }
            if (nearFall) continue;
            float h = 8 + hf(i, 3) * 6;
            float lean = (hf(i, 4) - 0.5f) * 10;
            Matrix tr = joint(MatrixIdentity(), {x, 0, z}, {0, 0, lean});
            r.shape(MESH_CYLINDER, tr, {0, h / 2, 0}, {0.7f, h, 0.7f}, Z3, rgb(96, 70, 48), M_WOOD);
            for (int k = 0; k < 4; k++)
                r.shape(MESH_SPHERE, tr, {(hf(i, k + 5) - 0.5f) * 3, h + hf(i, k + 9) * 1.5f, (hf(i, k + 13) - 0.5f) * 2}, {3.8f, 2.6f, 3.4f}, Z3, rgb(46, 112, 36), M_LEAVES);
            r.boxM(tr, {0.6f, h * 0.55f, 0.3f}, {0.06f, h * 0.6f, 0.06f}, {0, 0, 6}, rgb(70, 110, 40), M_WOOD);
        }
        // Distant mountains
        for (int i = int((camX - 220) / 40); i <= int((camX + 220) / 40); i++)
            r.boxM(trs({i * 40.0f + hf(i, 1) * 15, -10, -150 - hf(i, 2) * 40}, {0, hf(i, 6) * 20, 45}, {1, 1, 1}), Z3, {40 + hf(i, 3) * 30, 40 + hf(i, 3) * 30, 30}, Z3, rgb(70, 100, 90), M_ROCK);
    }
}

// ---------------------------------------------------------------------------
// Characters
// ---------------------------------------------------------------------------
static float showcaseYaw = 0;   // extra yaw used by the character gallery
static bool showcase = false;

static Matrix facingRoot(float x, float y, int facing, float extraYaw = 0) {
    // Negative yaw turns the model's front (+X) toward the camera.
    float yaw = facing > 0 ? -28.0f : 208.0f;
    if (showcase) yaw = showcaseYaw;
    return trs({x, y, 0}, {0, yaw + extraYaw, 0}, {1, 1, 1});
}

struct HeroStyle {
    Vector3 suit, armor, trim, skin, boot, accent, helmet;
    Vector3 scale;   // body proportions
};

static HeroStyle heroStyle(int hero) {
    if (hero == Kira)
        return {rgb(38, 26, 58), rgb(96, 66, 132), rgb(255, 70, 210), rgb(198, 150, 118), rgb(28, 22, 36), rgb(255, 200, 80), rgb(56, 40, 82), {0.92f, 0.97f, 0.9f}};
    if (hero == Marcus)
        return {rgb(52, 58, 40), rgb(104, 112, 74), rgb(255, 150, 40), rgb(150, 100, 72), rgb(30, 28, 24), rgb(220, 60, 40), rgb(70, 76, 52), {1.18f, 1.07f, 1.26f}};
    return {rgb(34, 44, 64), rgb(70, 86, 112), rgb(50, 230, 255), rgb(220, 170, 140), rgb(24, 26, 32), rgb(240, 120, 40), rgb(40, 48, 66), {1, 1, 1}};
}

// Draws the selected hero with full animation. Pose override is used by the gallery
// (0 = gameplay, 1 = idle, 2 = melee strike, 3 = aiming the gun).
static void drawHero(Renderer& r, const Game& g, const FxState& fx, float time, int pose = 0) {
    const Player& p = g.p;
    const HeroDef& hd = heroOf(p);
    if (!pose && p.hurt > 0 && int(p.hurt * 14) % 2 == 1 && p.hurt < 1.9f) return; // blink while invulnerable
    float x = WX(p.x + 14), y = WY(p.y + (p.crouch ? 30 : 54));
    float flash = !pose && p.hurt > 0.85f ? (p.hurt - 0.85f) * 5 : 0;
    HeroStyle st = heroStyle(p.hero);
    Matrix root = facingRoot(x, y, p.facing);
    if (p.climbing && !pose) root = trs({x, y, 0.25f}, {0, 90, 0}, {1, 1, 1}); // back to the camera, facing the ladder
    root = MatrixMultiply(MatrixScale(st.scale.x, st.scale.y, st.scale.z), root);
    Vector3 suit = st.suit, armor = st.armor, trim = st.trim, skin = st.skin, boot = st.boot, accent = st.accent;
    float phase = fx.runPhase * 2.4f;
    bool moving = !pose && p.grounded && std::fabs(p.vx) > 1 && !p.climbing;
    float legA = 0, legB = 0, kneeA = 0, kneeB = 0, armA = 0, armB = 0, elbowA = 0, elbowB = 0, bob = 0, lean = 0, crouch = 0;
    if (pose) {
        float br = sinf(time * 2.2f);
        bob = br * 0.012f; armA = 6 + br * 2; armB = -6 - br * 2; elbowA = elbowB = 12;
        if (p.hero == Marcus) { legA = 8; legB = -8; }
    } else if (p.dash > 0) {
        legA = 50; legB = -40; kneeA = -70; kneeB = -20; armA = -60; armB = -50; lean = 30;
    } else if (p.climbing) {
        float c = sinf(p.y / TILE * 5.5f);
        legA = 20 * c; legB = -20 * c; kneeA = -30 - 20 * c; kneeB = -30 + 20 * c;
        armA = 150 + 20 * c; armB = 150 - 20 * c; elbowA = elbowB = 15;
    } else if (p.vine >= 0) {
        armA = armB = 170; legA = 15; legB = -10; kneeA = kneeB = -25;
    } else if (!p.grounded) {
        legA = 35; legB = -15; kneeA = -60; kneeB = -20; armA = -40; armB = 60; elbowA = elbowB = 40; lean = 6;
        if (p.hero == Kira && p.jumps >= 2) { legA = 80; legB = 60; kneeA = kneeB = -120; lean = 20; } // tucked flip pose
        if (p.vy > 200) { legA = 10; legB = -5; kneeA = kneeB = -15; armA = 110; armB = 90; }
    } else if (p.crouch) {
        crouch = 0.55f; legA = 70; legB = 40; kneeA = -110; kneeB = -100; lean = 18; armA = 25; armB = -10; elbowA = elbowB = 30;
        if (std::fabs(p.vx) > 1) { legA += sinf(phase) * 15; legB -= sinf(phase) * 15; }
    } else if (moving) {
        float s = sinf(phase), c = cosf(phase);
        float stride = p.hero == Marcus ? 32.0f : (p.hero == Kira ? 50.0f : 42.0f);
        legA = stride * s; legB = -stride * s;
        kneeA = -std::fmax(0, -c) * 75 - 8; kneeB = -std::fmax(0, c) * 75 - 8;
        armA = -38 * s; armB = 38 * s; elbowA = elbowB = 45;
        bob = std::fabs(c) * (p.hero == Marcus ? 0.04f : 0.06f); lean = p.hero == Kira ? 16 : 10;
    } else {
        float br = sinf(time * 2.2f);
        bob = br * 0.012f; armA = 6 + br * 2; armB = -6 - br * 2; elbowA = elbowB = 12;
    }
    // Weapon arm aims at the cursor while a gun or explosive is out.
    bool aiming = (pose == 3) || (!pose && (p.weapon == 2 || p.weapon == 3) && !p.climbing && p.vine < 0 && p.dash <= 0);
    float aimDeg = 90;
    if (aiming && fx.aiming && !pose) {
        float dx = fx.aimX - (p.x + 14), dy = fx.aimY - (p.y + 22);
        float lx = dx * p.facing, ly = -dy;
        if (lx * lx + ly * ly > 1) aimDeg = atan2f(lx, -ly) * RAD2DEG - lean;
    }
    float attackT = pose == 2 ? fmodf(time * 1.3f, 1.0f) : (p.attackTime > 0 && p.weapon == 1 ? 1.0f - p.attackTime / hd.meleeTime : -1.0f);
    float hipY = 0.7f - crouch * 0.35f + bob;
    Matrix hips = joint(root, {0, hipY, 0}, {0, 0, -lean * 0.3f});
    // Legs
    for (int side = -1; side <= 1; side += 2) {
        float th = side < 0 ? legA : legB, kn = side < 0 ? kneeA : kneeB;
        Matrix thigh = joint(hips, {0, -0.02f, side * 0.11f}, {0, 0, th});
        r.boxM(thigh, {0, -0.17f, 0}, {0.15f, 0.34f, 0.15f}, Z3, suit, M_FABRIC, 0, flash);
        r.boxM(thigh, {0.06f, -0.16f, 0}, {0.05f, 0.2f, 0.13f}, Z3, armor, M_METAL, 0, flash);
        Matrix shin = joint(thigh, {0, -0.33f, 0}, {0, 0, kn});
        r.boxM(shin, {0, -0.15f, 0}, {0.14f, 0.32f, 0.14f}, Z3, armor, M_METAL, 0, flash);
        r.boxM(shin, {0.075f, -0.1f, 0}, {0.02f, 0.16f, 0.06f}, Z3, trim, M_EMISSIVE, 2.5f, flash);
        r.boxM(shin, {0.04f, -0.33f, 0}, {0.24f, 0.09f, 0.16f}, Z3, boot, M_PAINT, 0, flash);
        if (p.hero == Marcus) r.boxM(shin, {0.06f, -0.05f, 0}, {0.08f, 0.12f, 0.17f}, Z3, armor, M_METAL, 0, flash); // knee guard
    }
    // Torso
    Matrix torso = joint(hips, {0, 0.02f, 0}, {0, 0, -lean});
    r.boxM(torso, {0, 0.08f, 0}, {0.24f, 0.18f, 0.3f}, Z3, suit, M_FABRIC, 0, flash);
    r.boxM(torso, {0.0f, 0.06f, 0}, {0.27f, 0.06f, 0.33f}, Z3, rgb(60, 50, 40), M_PAINT, 0, flash);
    r.boxM(torso, {0.135f, 0.06f, 0}, {0.02f, 0.05f, 0.08f}, Z3, rgb(255, 200, 60), M_METAL, 0, flash);
    Matrix chest = joint(torso, {0, 0.15f, 0}, Z3);
    r.boxM(chest, {0, 0.18f, 0}, {0.3f, 0.34f, 0.38f}, Z3, armor, M_METAL, 0, flash);
    r.boxM(chest, {0.155f, 0.2f, 0}, {0.02f, 0.18f, 0.22f}, Z3, suit, M_FABRIC, 0, flash);
    r.boxM(chest, {0.162f, 0.25f, 0}, {0.012f, 0.03f, 0.2f}, Z3, trim, M_EMISSIVE, 3.0f, flash);
    r.boxM(chest, {-0.2f, 0.16f, 0}, {0.14f, 0.32f, 0.3f}, Z3, st.helmet, M_METAL, 0, flash);
    r.boxM(chest, {-0.272f, 0.16f, 0.08f}, {0.01f, 0.22f, 0.05f}, Z3, accent, M_EMISSIVE, 2.0f + sinf(time * 4) * 0.8f, flash);
    r.boxM(chest, {-0.272f, 0.16f, -0.08f}, {0.01f, 0.22f, 0.05f}, Z3, accent, M_EMISSIVE, 2.0f + cosf(time * 4) * 0.8f, flash);
    if (p.hero == Marcus) {
        // Heavy shoulder plates and a chest rig
        for (int side = -1; side <= 1; side += 2)
            r.boxM(chest, {0, 0.34f, side * 0.25f}, {0.3f, 0.1f, 0.18f}, {side * -12.0f, 0, 0}, armor, M_METAL, 0, flash);
        r.boxM(chest, {0.17f, 0.1f, 0}, {0.03f, 0.12f, 0.3f}, Z3, rgb(60, 50, 36), M_FABRIC, 0, flash);
        if (p.weapon == 3 || pose) { // rocket launcher carried on the back
            r.shape(MESH_CYLINDER, chest, {-0.24f, 0.3f, -0.12f}, {0.16f, 0.62f, 0.16f}, {0, 0, 80}, rgb(70, 78, 60), M_METAL, 0, flash);
            r.shape(MESH_CYLINDER, chest, {-0.06f, 0.33f, -0.12f}, {0.12f, 0.04f, 0.12f}, {0, 0, 80}, accent, M_EMISSIVE, 1.5f, flash);
        }
    }
    // Head
    Matrix neck = joint(chest, {0.01f, 0.37f, 0}, {0, 0, lean * 0.5f});
    r.boxM(neck, {0, 0.03f, 0}, {0.1f, 0.08f, 0.1f}, Z3, skin, M_SKIN, 0, flash);
    r.boxM(neck, {0.01f, 0.17f, 0}, {0.22f, 0.22f, 0.22f}, Z3, skin, M_SKIN, 0, flash);
    if (p.hero == Kira) {
        // Visor band, hair and a swinging ponytail
        r.boxM(neck, {-0.01f, 0.25f, 0}, {0.25f, 0.12f, 0.25f}, Z3, rgb(40, 20, 50), M_FABRIC, 0, flash);
        r.boxM(neck, {0.115f, 0.19f, 0}, {0.03f, 0.05f, 0.25f}, Z3, trim, M_EMISSIVE, 4.0f, flash);
        float sway = sinf(time * 6 + p.x * 0.02f) * 15 - std::fmin(40.0f, std::fabs(p.vx) * 0.12f);
        Matrix tail = joint(neck, {-0.12f, 0.27f, 0}, {0, 0, 140 + sway});
        r.boxM(tail, {0, -0.14f, 0}, {0.07f, 0.28f, 0.07f}, Z3, rgb(60, 25, 70), M_FABRIC, 0, flash);
        r.boxM(tail, {0, -0.3f, 0}, {0.05f, 0.08f, 0.05f}, Z3, trim, M_EMISSIVE, 2.5f, flash);
    } else if (p.hero == Marcus) {
        r.boxM(neck, {-0.01f, 0.22f, 0}, {0.27f, 0.21f, 0.27f}, Z3, st.helmet, M_METAL, 0, flash);
        r.boxM(neck, {0.125f, 0.18f, 0}, {0.04f, 0.05f, 0.26f}, Z3, accent, M_EMISSIVE, 4.0f, flash);
        r.boxM(neck, {0.1f, 0.08f, 0}, {0.06f, 0.08f, 0.2f}, Z3, rgb(70, 50, 34), M_SKIN, 0, flash); // beard
        r.boxM(neck, {-0.01f, 0.34f, 0}, {0.04f, 0.05f, 0.18f}, Z3, accent, M_PAINT, 0, flash);
    } else {
        r.boxM(neck, {-0.01f, 0.21f, 0}, {0.26f, 0.2f, 0.26f}, Z3, st.helmet, M_METAL, 0, flash);
        r.boxM(neck, {0.12f, 0.19f, 0}, {0.04f, 0.06f, 0.24f}, Z3, trim, M_EMISSIVE, 4.0f, flash);
        r.boxM(neck, {-0.02f, 0.33f, 0}, {0.2f, 0.04f, 0.04f}, Z3, accent, M_PAINT, 0, flash);
    }
    // Arms; the weapon arm is the one nearer the camera.
    int weapon = pose == 2 ? 1 : (pose == 3 ? 2 : (pose ? 1 : p.weapon));
    for (int side = -1; side <= 1; side += 2) {
        bool gunArm = (side > 0);
        float sh = side < 0 ? armA : armB, el = side < 0 ? elbowA : elbowB;
        if (gunArm && aiming) { sh = aimDeg; el = 0; }
        if (attackT >= 0 && weapon == 1) {
            if (p.hero == Marcus && gunArm) { sh = 170 - 150 * std::fmin(1.0f, attackT * 1.6f); el = 10; }       // overhead smash
            else if (p.hero == Kira) { float k = gunArm ? attackT : fmodf(attackT + 0.5f, 1.0f); sh = 140 - 120 * k; el = 20; } // alternating slashes
            else if (gunArm) { sh = 95; el = 0; }
        }
        if (p.hero == Marcus && weapon == 1 && attackT < 0 && gunArm) { sh = 30; el = 60; } // hammer at rest on the shoulder
        Matrix upper = joint(chest, {0.0f, 0.31f, side * 0.24f}, {0, 0, sh});
        r.boxM(upper, {0, -0.04f, 0}, {0.17f, 0.12f, 0.17f}, Z3, armor, M_METAL, 0, flash);
        r.boxM(upper, {0, -0.14f, 0}, {0.12f, 0.27f, 0.12f}, Z3, suit, M_FABRIC, 0, flash);
        Matrix lower = joint(upper, {0, -0.27f, 0}, {0, 0, el});
        r.boxM(lower, {0, -0.12f, 0}, {0.12f, 0.24f, 0.12f}, Z3, armor, M_METAL, 0, flash);
        r.boxM(lower, {0, -0.27f, 0}, {0.1f, 0.08f, 0.1f}, Z3, rgb(30, 30, 36), M_PAINT, 0, flash);
        // Kira's plasma blades sit on both forearms whatever weapon is out.
        if (p.hero == Kira) {
            float glow = attackT >= 0 && weapon == 1 ? 6.0f : 2.0f;
            r.boxM(lower, {0.07f, -0.3f, 0}, {0.03f, 0.34f, 0.02f}, {0, 0, -8}, trim, M_EMISSIVE, glow, flash);
        }
        if (!gunArm) continue;
        if (weapon == 2) {
            if (p.hero == Kira) {
                r.boxM(lower, {0.07f, -0.3f, 0.03f}, {0.1f, 0.16f, 0.07f}, Z3, rgb(40, 34, 50), M_METAL, 0, flash);
                r.boxM(lower, {0.04f, -0.42f, 0.03f}, {0.05f, 0.14f, 0.05f}, Z3, rgb(130, 120, 150), M_METAL, 0, flash);
            } else if (p.hero == Marcus) {
                r.boxM(lower, {0.08f, -0.29f, 0}, {0.11f, 0.14f, 0.08f}, Z3, rgb(60, 45, 30), M_WOOD, 0, flash);
                r.boxM(lower, {0.05f, -0.5f, 0}, {0.09f, 0.42f, 0.09f}, Z3, rgb(80, 84, 90), M_METAL, 0, flash);
                r.boxM(lower, {0.05f, -0.5f, 0.05f}, {0.02f, 0.3f, 0.01f}, Z3, p.boost > 0 ? rgb(255, 60, 40) : trim, M_EMISSIVE, 2.5f, flash);
            } else {
                r.boxM(lower, {0.08f, -0.29f, 0}, {0.1f, 0.12f, 0.06f}, Z3, rgb(40, 40, 46), M_METAL, 0, flash);
                r.boxM(lower, {0.05f, -0.42f, 0}, {0.07f, 0.26f, 0.07f}, Z3, rgb(150, 155, 165), M_METAL, 0, flash);
                r.boxM(lower, {0.05f, -0.42f, 0.04f}, {0.02f, 0.2f, 0.01f}, Z3, p.boost > 0 ? rgb(255, 60, 40) : trim, M_EMISSIVE, 3, flash);
            }
            if (fx.muzzle > 0 && !pose) {
                Vector3 mz = Vector3Transform({0.05f, p.hero == Marcus ? -0.75f : -0.6f, 0}, lower);
                float ms = p.hero == Marcus ? 0.5f : (p.hero == Kira ? 0.22f : 0.35f);
                r.shape(MESH_SPHERE, MatrixIdentity(), mz, mul(V(ms, ms, ms), fx.muzzle), Z3, rgb(255, 220, 140), M_EMISSIVE, 8 * fx.muzzle);
                r.light(mz, 7, rgb(255, 200, 120), 4 * fx.muzzle);
            }
        } else if (weapon == 3 && (pose || (!g.grenade.active && p.grenades > 0))) {
            if (p.hero == Marcus) {
                r.boxM(lower, {0.04f, -0.32f, 0}, {0.08f, 0.1f, 0.08f}, Z3, rgb(50, 50, 50), M_METAL, 0, flash);
            } else {
                Vector3 c = p.hero == Kira ? rgb(140, 220, 255) : rgb(60, 80, 50);
                r.shape(MESH_SPHERE, lower, {0.03f, -0.33f, 0}, {0.14f, 0.16f, 0.14f}, Z3, c, p.hero == Kira ? M_EMISSIVE : M_METAL, p.hero == Kira ? 1.5f : 0, flash);
                r.shape(MESH_SPHERE, lower, {0.03f, -0.25f, 0}, {0.04f, 0.04f, 0.04f}, Z3, p.hero == Kira ? rgb(255, 255, 255) : rgb(255, 60, 40), M_EMISSIVE, 3);
            }
        } else if (weapon == 1) {
            if (p.hero == Marcus) {
                // Shock hammer
                r.boxM(lower, {0.0f, -0.48f, 0}, {0.06f, 0.6f, 0.06f}, Z3, rgb(90, 70, 50), M_WOOD, 0, flash);
                r.boxM(lower, {0.0f, -0.8f, 0}, {0.26f, 0.18f, 0.22f}, Z3, rgb(80, 84, 92), M_METAL, 0, flash);
                float glow = attackT >= 0 ? 6.0f : 1.5f;
                r.boxM(lower, {0.0f, -0.8f, 0.115f}, {0.2f, 0.04f, 0.01f}, Z3, trim, M_EMISSIVE, glow, flash);
                r.boxM(lower, {0.0f, -0.8f, -0.115f}, {0.2f, 0.04f, 0.01f}, Z3, trim, M_EMISSIVE, glow, flash);
                if (attackT >= 0 && !pose) r.light(Vector3Transform({0, -0.8f, 0}, lower), 5, rgb(255, 160, 60), 2.5f);
            } else if (p.hero == Quinn) {
                r.boxM(lower, {0.0f, -0.32f, 0}, {0.05f, 0.18f, 0.05f}, Z3, rgb(170, 175, 185), M_METAL, 0, flash);
                if (attackT >= 0) {
                    // Laser whip: a glowing arc that lashes out and retracts
                    float t = attackT;
                    float ext = sinf(std::fmin(1.0f, t * 1.4f) * PI) * 2.2f + 0.2f;
                    Vector3 start = Vector3Transform({0, -0.42f, 0}, lower);
                    Vector3 prev = start;
                    float dir = showcase ? 1.0f : float(p.facing);
                    for (int k = 1; k <= 14; k++) {
                        float u = k / 14.0f;
                        Vector3 pt = {start.x + dir * ext * u, start.y + sinf(u * PI) * 0.35f * (1 - t) - u * 0.15f, start.z + (showcase ? 0 : 0.2f)};
                        Vector3 mid = Vector3Scale(Vector3Add(prev, pt), 0.5f);
                        Vector3 d = Vector3Subtract(pt, prev);
                        float len = Vector3Length(d);
                        float ang = atan2f(d.y, d.x) * RAD2DEG;
                        r.draw(MESH_CUBE, MatrixMultiply(trs({0, 0, 0}, {0, 0, ang}, {len + 0.02f, 0.05f, 0.05f}), MatrixTranslate(mid.x, mid.y, mid.z)), rgb(90, 240, 255), M_EMISSIVE, 6, 0, false);
                        prev = pt;
                    }
                    r.light(prev, 6, rgb(80, 230, 255), 2.5f);
                }
            }
        }
    }
    // Plasma blade slash arc
    if (p.hero == Kira && attackT >= 0 && weapon == 1 && !pose) {
        float t = attackT;
        Vector3 c = {x + p.facing * 0.55f, y + 0.85f, 0.25f};
        for (int k = 0; k < 9; k++) {
            float a = (-70 + 140 * (k / 8.0f)) * DEG2RAD * (0.5f + t);
            Vector3 pt = {c.x + p.facing * cosf(a) * 0.75f, c.y + sinf(a) * 0.75f, c.z};
            r.shape(MESH_SPHERE, MatrixIdentity(), pt, {0.09f, 0.09f, 0.09f}, Z3, trim, M_EMISSIVE, 5 * (1 - t));
        }
        r.light(c, 4, trim, 2);
    }
    // Shield bubble from the health pickup
    if (p.shield > 0 && !pose) {
        float a = std::fmin(1.0f, p.shield) * (0.6f + 0.4f * sinf(time * 8));
        for (int k = 0; k < 10; k++) {
            float ang = time * 2 + k * 0.628f;
            r.shape(MESH_GEM, MatrixIdentity(), {x + cosf(ang) * 0.65f, y + 0.7f + sinf(ang * 1.5f) * 0.5f, sinf(ang) * 0.65f}, {0.09f, 0.09f, 0.09f}, Z3, rgb(80, 255, 170), M_EMISSIVE, 3 * a);
        }
        r.light({x, y + 0.8f, 0.5f}, 4, rgb(80, 255, 170), 1.2f * a);
    }
    if (!pose) r.light({x + p.facing * 0.3f, y + 1.3f, 1.0f}, 3.0f, trim, 0.5f);
}

static void drawEnemy(Renderer& r, const Game& g, const Enemy& e, float time) {
    (void)g;
    Rect rc = enemyRect(e);
    float x = WX(rc.x + rc.w / 2), y = WY(rc.y + rc.h);
    float fl = e.flash > 0 ? 1.0f : (e.frozen > 0 ? 0.35f : 0.0f);
    float t = e.timer;
    Matrix root = facingRoot(x, y, e.dir);
    switch (e.kind) {
    case Crawler: {
        Vector3 shell = rgb(150, 36, 30), dark = rgb(40, 30, 30);
        float bob = sinf(time * 14 + e.x) * 0.02f;
        r.shape(MESH_SPHERE, root, {0, 0.32f + bob, 0}, {0.85f, 0.42f, 0.66f}, Z3, shell, M_METAL, 0, fl);
        r.shape(MESH_SPHERE, root, {0.36f, 0.26f + bob, 0}, {0.3f, 0.24f, 0.32f}, Z3, dark, M_METAL, 0, fl);
        r.shape(MESH_SPHERE, root, {0.48f, 0.3f + bob, 0.08f}, {0.07f, 0.07f, 0.07f}, Z3, rgb(255, 160, 30), M_EMISSIVE, 5, fl);
        r.shape(MESH_SPHERE, root, {0.48f, 0.3f + bob, -0.08f}, {0.07f, 0.07f, 0.07f}, Z3, rgb(255, 160, 30), M_EMISSIVE, 5, fl);
        for (int k = 0; k < 5; k++) {
            float a = -60 + k * 30.0f;
            r.shape(MESH_CONE, root, {-0.25f + k * 0.13f, 0.52f + bob, sinf(k * 1.3f) * 0.12f}, {0.12f, 0.3f, 0.12f}, {a * 0.3f, 0, -a * 0.4f}, rgb(220, 220, 210), M_METAL, 0, fl);
        }
        for (int side = -1; side <= 1; side += 2)
            for (int k = 0; k < 3; k++) {
                float sw = sinf(time * 16 + k * 2.1f + (side > 0 ? 1.5f : 0)) * 20;
                Matrix leg = joint(root, {-0.2f + k * 0.2f, 0.25f, side * 0.25f}, {side * -50.0f, sw, 0});
                r.boxM(leg, {0, -0.14f, 0}, {0.05f, 0.3f, 0.05f}, Z3, dark, M_METAL, 0, fl);
            }
        r.light({x, y + 0.6f, 0.5f}, 2.5f, rgb(255, 140, 30), 0.6f);
        break;
    }
    case Jumper: {
        Vector3 body = rgb(40, 110, 230);
        float squash = e.grounded ? 1 - 0.15f * std::fmax(0, sinf(t * 6)) : 1.15f;
        float stretch = 1.0f / squash;
        r.shape(MESH_SPHERE, root, {0, 0.5f * squash + 0.1f, 0}, {0.8f * stretch, 0.8f * squash, 0.8f * stretch}, Z3, body, M_METAL, 0, fl);
        r.shape(MESH_SPHERE, root, {0.25f, 0.55f * squash + 0.1f, 0}, {0.36f, 0.36f, 0.4f}, Z3, rgb(230, 240, 255), M_PAINT, 0, fl);
        r.shape(MESH_SPHERE, root, {0.4f, 0.55f * squash + 0.1f, 0}, {0.14f, 0.14f, 0.14f}, Z3, rgb(255, 230, 60), M_EMISSIVE, 5, fl);
        r.boxM(root, {0, 0.05f, 0}, {0.5f, 0.1f, 0.5f}, Z3, rgb(30, 30, 40), M_METAL, 0, fl);
        for (int k = 0; k < 3; k++) r.boxM(root, {0, 0.12f + k * 0.06f * squash, 0}, {0.3f, 0.025f, 0.3f}, Z3, rgb(190, 190, 200), M_METAL, 0, fl);
        r.shape(MESH_CONE, root, {-0.1f, 0.92f * squash + 0.1f, 0}, {0.1f, 0.25f, 0.1f}, {0, 0, 20}, rgb(255, 230, 60), M_EMISSIVE, 2);
        break;
    }
    case Insect: {
        Vector3 shell = rgb(60, 90, 40);
        float wing = sinf(time * 60 + e.x) * 35;
        Matrix body = joint(root, {0, 0.5f, 0}, {0, 0, 8});
        r.shape(MESH_SPHERE, body, {-0.15f, 0, 0}, {0.6f, 0.34f, 0.34f}, Z3, shell, M_METAL, 0, fl);
        r.shape(MESH_SPHERE, body, {0.26f, 0.02f, 0}, {0.28f, 0.26f, 0.26f}, Z3, rgb(40, 50, 30), M_METAL, 0, fl);
        r.shape(MESH_SPHERE, body, {0.36f, 0.08f, 0.09f}, {0.1f, 0.1f, 0.1f}, Z3, rgb(255, 60, 40), M_EMISSIVE, 6, fl);
        r.shape(MESH_SPHERE, body, {0.36f, 0.08f, -0.09f}, {0.1f, 0.1f, 0.1f}, Z3, rgb(255, 60, 40), M_EMISSIVE, 6, fl);
        r.shape(MESH_CONE, body, {-0.5f, -0.05f, 0}, {0.12f, 0.3f, 0.12f}, {0, 0, 100}, rgb(200, 220, 80), M_EMISSIVE, 1.5f, fl);
        for (int side = -1; side <= 1; side += 2) {
            Matrix wj = joint(body, {-0.05f, 0.14f, side * 0.1f}, {side * wing, 0, 0});
            r.boxM(wj, {0, 0, side * 0.32f}, {0.32f, 0.01f, 0.6f}, Z3, rgb(170, 230, 255), M_EMISSIVE, 0.7f, fl);
        }
        r.light({x, y + 0.5f, 0.5f}, 2.5f, rgb(255, 60, 40), 0.5f);
        break;
    }
    case Leopard: {
        Vector3 fur = rgb(220, 160, 70);
        float gallop = e.grounded ? sinf(time * 13 + e.x) : 0.6f;
        Matrix body = joint(root, {0, 0.5f, 0}, {0, 0, gallop * 4});
        r.boxM(body, {0, 0, 0}, {0.95f, 0.36f, 0.36f}, Z3, fur, M_LEOPARD, 0, fl);
        r.boxM(body, {0.0f, -0.12f, 0}, {0.8f, 0.14f, 0.3f}, Z3, rgb(240, 220, 180), M_SKIN, 0, fl);
        Matrix head = joint(body, {0.52f, 0.12f, 0}, {0, 0, -gallop * 5});
        r.boxM(head, {0.08f, 0, 0}, {0.3f, 0.26f, 0.28f}, Z3, fur, M_LEOPARD, 0, fl);
        r.boxM(head, {0.24f, -0.05f, 0}, {0.12f, 0.12f, 0.16f}, Z3, rgb(230, 200, 150), M_SKIN, 0, fl);
        r.boxM(head, {0.0f, 0.17f, 0.08f}, {0.06f, 0.08f, 0.04f}, Z3, fur, M_SKIN, 0, fl);
        r.boxM(head, {0.0f, 0.17f, -0.08f}, {0.06f, 0.08f, 0.04f}, Z3, fur, M_SKIN, 0, fl);
        r.boxM(head, {0.2f, 0.05f, 0.08f}, {0.04f, 0.04f, 0.03f}, Z3, rgb(255, 230, 80), M_EMISSIVE, 4, fl);
        r.boxM(head, {0.2f, 0.05f, -0.08f}, {0.04f, 0.04f, 0.03f}, Z3, rgb(255, 230, 80), M_EMISSIVE, 4, fl);
        for (int k = 0; k < 4; k++) {
            float side = (k % 2) ? 1 : -1;
            float fx = k < 2 ? 0.34f : -0.34f;
            float sw = gallop * (k < 2 ? 40 : -40) * (k % 2 ? 1 : 0.7f);
            Matrix leg = joint(body, {fx, -0.12f, side * 0.13f}, {0, 0, sw});
            r.boxM(leg, {0, -0.17f, 0}, {0.1f, 0.34f, 0.1f}, Z3, fur, M_LEOPARD, 0, fl);
        }
        Matrix tail = joint(body, {-0.48f, 0.08f, 0}, {0, 0, 40 + sinf(time * 5 + e.x) * 20});
        for (int k = 0; k < 4; k++) r.boxM(tail, {-0.08f - k * 0.13f, k * 0.03f, 0}, {0.14f, 0.06f, 0.06f}, {0, 0, -k * 10.0f}, fur, M_LEOPARD, 0, fl);
        break;
    }
    case Shooter: {
        Vector3 green = rgb(50, 150, 70), dark = rgb(30, 50, 36);
        float charge = std::fmax(0, (e.timer - 1.4f) / 0.8f);
        r.boxM(root, {0, 0.14f, 0}, {0.32f, 0.28f, 0.6f}, Z3, dark, M_METAL, 0, fl);
        r.boxM(root, {0, 0.55f, 0}, {0.42f, 0.55f, 0.5f}, Z3, green, M_METAL, 0, fl);
        r.boxM(root, {0.05f, 0.92f, 0}, {0.3f, 0.26f, 0.32f}, Z3, dark, M_METAL, 0, fl);
        r.boxM(root, {0.2f, 0.94f, 0}, {0.04f, 0.07f, 0.26f}, Z3, rgb(140, 255, 120), M_EMISSIVE, 4, fl);
        Matrix arm = joint(root, {0.1f, 0.65f, 0.3f}, {0, 0, 90});
        r.shape(MESH_CYLINDER, arm, {0, -0.3f, 0}, {0.18f, 0.6f, 0.18f}, Z3, rgb(80, 90, 85), M_METAL, 0, fl);
        Vector3 muzzle = Vector3Transform({0, -0.62f, 0}, arm);
        r.shape(MESH_SPHERE, MatrixIdentity(), muzzle, mul(V(0.2f, 0.2f, 0.2f), 0.5f + charge), Z3, rgb(140, 255, 120), M_EMISSIVE, 2 + charge * 8, 0);
        r.light(muzzle, 3 + charge * 3, rgb(120, 255, 110), 0.5f + charge * 2);
        break;
    }
    case Warrior: {
        Vector3 skin = rgb(150, 92, 60), cloth = rgb(170, 60, 40), bone = rgb(235, 225, 200);
        bool walk = std::fabs(e.vx) > 1;
        float s = walk ? sinf(time * 9 + e.x) : 0;
        float attack = std::fabs(e.x - g.p.x) < 70 ? sinf(time * 10) : 0;
        Matrix hips = joint(root, {0, 0.5f, 0}, Z3);
        for (int side = -1; side <= 1; side += 2) {
            Matrix leg = joint(hips, {0, 0, side * 0.1f}, {0, 0, s * 35 * side});
            r.boxM(leg, {0, -0.24f, 0}, {0.12f, 0.48f, 0.12f}, Z3, skin, M_SKIN, 0, fl);
        }
        r.boxM(hips, {0, 0.02f, 0}, {0.26f, 0.16f, 0.32f}, Z3, cloth, M_FABRIC, 0, fl);
        r.boxM(hips, {0, 0.3f, 0}, {0.24f, 0.44f, 0.34f}, Z3, skin, M_SKIN, 0, fl);
        r.boxM(hips, {0.13f, 0.34f, 0}, {0.02f, 0.06f, 0.3f}, Z3, rgb(240, 200, 60), M_PAINT, 0, fl);
        Matrix head = joint(hips, {0, 0.6f, 0}, Z3);
        r.boxM(head, {0, 0.1f, 0}, {0.22f, 0.24f, 0.22f}, Z3, skin, M_SKIN, 0, fl);
        r.boxM(head, {0.11f, 0.1f, 0}, {0.04f, 0.3f, 0.26f}, Z3, bone, M_PAINT, 0, fl);
        r.boxM(head, {0.135f, 0.14f, 0.06f}, {0.01f, 0.04f, 0.05f}, Z3, rgb(255, 50, 30), M_EMISSIVE, 5, fl);
        r.boxM(head, {0.135f, 0.14f, -0.06f}, {0.01f, 0.04f, 0.05f}, Z3, rgb(255, 50, 30), M_EMISSIVE, 5, fl);
        for (int k = 0; k < 5; k++)
            r.boxM(head, {-0.05f, 0.32f, -0.14f + k * 0.07f}, {0.04f, 0.3f, 0.03f}, {(k - 2) * 12.0f, 0, -15}, k % 2 ? rgb(230, 60, 40) : rgb(250, 220, 80), M_PAINT, 0, fl);
        Matrix arm = joint(hips, {0.02f, 0.48f, 0.22f}, {0, 0, 50 + attack * 40});
        r.boxM(arm, {0, -0.2f, 0}, {0.1f, 0.42f, 0.1f}, Z3, skin, M_SKIN, 0, fl);
        Matrix spear = joint(arm, {0, -0.4f, 0.04f}, {0, 0, -140});
        r.boxM(spear, {0, 0.2f, 0}, {0.04f, 1.5f, 0.04f}, Z3, rgb(120, 80, 50), M_WOOD, 0, fl);
        r.shape(MESH_CONE, spear, {0, 1.05f, 0}, {0.09f, 0.22f, 0.09f}, Z3, rgb(70, 70, 75), M_METAL, 0, fl);
        Matrix arm2 = joint(hips, {0.02f, 0.48f, -0.22f}, {0, 0, -20 + s * 20});
        r.boxM(arm2, {0, -0.2f, 0}, {0.1f, 0.42f, 0.1f}, Z3, skin, M_SKIN, 0, fl);
        r.shape(MESH_CYLINDER, arm2, {0.06f, -0.3f, -0.08f}, {0.5f, 0.05f, 0.5f}, {90, 0, 0}, rgb(140, 90, 50), M_WOOD, 0, fl);
        break;
    }
    case Fish: {
        Vector3 scale = rgb(60, 150, 190);
        float s = sinf(e.timer * 1.8f), c = cosf(e.timer * 1.8f);
        float pitch = (s * c > 0 ? 55.0f : -55.0f) * std::fmin(1.0f, std::fabs(c) * 3);
        Matrix body = joint(root, {0, 0.45f, 0}, {0, 0, pitch});
        r.shape(MESH_SPHERE, body, {0, 0, 0}, {0.9f, 0.5f, 0.34f}, Z3, scale, M_METAL, 0, fl);
        r.shape(MESH_SPHERE, body, {0.08f, -0.08f, 0}, {0.7f, 0.32f, 0.3f}, Z3, rgb(230, 220, 200), M_PAINT, 0, fl);
        r.shape(MESH_SPHERE, body, {0.3f, 0.08f, 0.13f}, {0.12f, 0.12f, 0.06f}, Z3, rgb(255, 240, 60), M_EMISSIVE, 4, fl);
        r.shape(MESH_SPHERE, body, {0.3f, 0.08f, -0.13f}, {0.12f, 0.12f, 0.06f}, Z3, rgb(255, 240, 60), M_EMISSIVE, 4, fl);
        for (int k = 0; k < 4; k++) r.shape(MESH_CONE, body, {0.32f + k * 0.03f, -0.1f, -0.08f + k * 0.05f}, {0.04f, 0.08f, 0.04f}, {0, 0, 180}, rgb(250, 250, 250), M_PAINT, 0, fl);
        float tw = sinf(time * 18 + e.x) * 25;
        Matrix tail = joint(body, {-0.42f, 0, 0}, {0, tw, 0});
        r.boxM(tail, {-0.16f, 0, 0}, {0.3f, 0.45f, 0.04f}, {0, 0, 0}, rgb(90, 200, 230), M_EMISSIVE, 0.8f, fl);
        r.boxM(body, {0, 0.26f, 0}, {0.34f, 0.18f, 0.03f}, {0, 0, -20}, rgb(90, 200, 230), M_EMISSIVE, 0.8f, fl);
        break;
    }
    case Brute: {
        // Hulking dock worker swollen with gel, glowing veins, huge fists.
        Vector3 hide = rgb(66, 80, 58), gel = rgb(120, 255, 90), cloth = rgb(60, 50, 38);
        bool walk = std::fabs(e.vx) > 1;
        float sp = e.charge > 0 ? 16.0f : 6.0f;
        float s = walk ? sinf(time * sp + e.x * 0.05f) : 0;
        Matrix hips = joint(root, {0, 0.62f, 0}, {0, 0, e.charge > 0 ? -18.0f : -6.0f});
        for (int side = -1; side <= 1; side += 2) {
            Matrix leg = joint(hips, {0, 0, side * 0.2f}, {0, 0, s * 28 * side});
            r.boxM(leg, {0, -0.3f, 0}, {0.24f, 0.6f, 0.24f}, Z3, cloth, M_FABRIC, 0, fl);
            r.boxM(leg, {0.04f, -0.6f, 0}, {0.34f, 0.12f, 0.26f}, Z3, rgb(40, 36, 32), M_PAINT, 0, fl);
        }
        r.boxM(hips, {0, 0.45f, 0}, {0.62f, 0.7f, 0.72f}, {0, 0, -10}, hide, M_SKIN, 0, fl);
        r.boxM(hips, {0.22f, 0.5f, 0}, {0.22f, 0.5f, 0.6f}, Z3, hide, M_SKIN, 0, fl);
        for (int k = 0; k < 5; k++)
            r.boxM(hips, {0.33f - k * 0.03f, 0.3f + k * 0.12f, -0.2f + k * 0.1f}, {0.02f, 0.18f, 0.03f}, {0, 0, 20.0f * k}, gel, M_EMISSIVE, 3.0f + sinf(time * 5 + k) * 1.5f, fl);
        Matrix head = joint(hips, {0.28f, 0.86f, 0}, Z3);
        r.boxM(head, {0, 0, 0}, {0.26f, 0.24f, 0.26f}, Z3, hide, M_SKIN, 0, fl);
        r.boxM(head, {0.13f, 0.03f, 0.06f}, {0.02f, 0.05f, 0.05f}, Z3, gel, M_EMISSIVE, 6, fl);
        r.boxM(head, {0.13f, 0.03f, -0.06f}, {0.02f, 0.05f, 0.05f}, Z3, gel, M_EMISSIVE, 6, fl);
        r.boxM(head, {0.0f, 0.14f, 0}, {0.3f, 0.06f, 0.3f}, Z3, rgb(230, 180, 40), M_PAINT, 0, fl); // hard hat
        for (int side = -1; side <= 1; side += 2) {
            float swing = e.charge > 0 ? 70.0f : 20 + s * 25 * side;
            Matrix arm = joint(hips, {0.1f, 0.72f, side * 0.42f}, {0, 0, swing});
            r.boxM(arm, {0, -0.25f, 0}, {0.22f, 0.5f, 0.22f}, Z3, hide, M_SKIN, 0, fl);
            r.boxM(arm, {0, -0.58f, 0}, {0.32f, 0.26f, 0.32f}, Z3, rgb(58, 70, 50), M_SKIN, 0, fl);
            r.boxM(arm, {0.12f, -0.58f, 0}, {0.1f, 0.2f, 0.2f}, Z3, gel, M_EMISSIVE, 1.5f, fl);
        }
        r.light({x, y + 1.2f, 0.6f}, 3.5f, gel, 0.7f);
        break;
    }
    case Drone: {
        // Syndicate sentry drone: armoured disc, four rotors, red targeting eye.
        float bob = sinf(time * 4 + e.x) * 0.05f;
        Matrix body = joint(root, {0, 0.32f + bob, 0}, {0, 0, sinf(time * 2 + e.x) * 6});
        r.shape(MESH_CYLINDER, body, Z3, {0.75f, 0.18f, 0.75f}, Z3, rgb(60, 64, 72), M_METAL, 0, fl);
        r.shape(MESH_SPHERE, body, {0, 0.08f, 0}, {0.45f, 0.24f, 0.45f}, Z3, rgb(36, 38, 44), M_METAL, 0, fl);
        r.shape(MESH_SPHERE, body, {0.3f, -0.02f, 0}, {0.16f, 0.16f, 0.16f}, Z3, rgb(255, 50, 40), M_EMISSIVE, 2 + std::fmax(0.0f, e.timer - 2.0f) * 12, fl);
        for (int k = 0; k < 4; k++) {
            float a = k * 90.0f + 45;
            Matrix arm = joint(body, {0, 0.02f, 0}, {0, a, 0});
            r.boxM(arm, {0.48f, 0, 0}, {0.36f, 0.04f, 0.05f}, Z3, rgb(80, 84, 92), M_METAL, 0, fl);
            Matrix rotor = joint(arm, {0.66f, 0.07f, 0}, {0, time * 2400 + k * 40, 0});
            r.boxM(rotor, Z3, {0.36f, 0.01f, 0.05f}, Z3, rgb(200, 200, 210), M_EMISSIVE, 0.6f, fl);
        }
        r.light({x + 0.3f, y + 0.3f, 0.6f}, 3, rgb(255, 50, 40), 0.8f);
        break;
    }
    case Spitter: {
        // Carnivorous plant swollen with gel: stalk, leafy base and a snapping pod.
        float pulse = std::fmax(0.0f, e.timer - 2.2f) / 0.8f;
        float sway = sinf(time * 2 + e.x) * 8 - pulse * 25;
        for (int k = 0; k < 6; k++)
            r.boxM(root, {0.15f * cosf(k * 1.05f), 0.06f, 0.15f * sinf(k * 1.05f)}, {0.5f, 0.04f, 0.16f}, {0, k * 60.0f, 18}, rgb(50, 120, 40), M_LEAVES, 0, fl);
        Matrix stalk = joint(root, {0, 0.05f, 0}, {0, 0, sway});
        r.boxM(stalk, {0, 0.32f, 0}, {0.12f, 0.64f, 0.12f}, Z3, rgb(70, 110, 40), M_LEAVES, 0, fl);
        Matrix pod = joint(stalk, {0, 0.66f, 0}, {0, 0, -40 + pulse * 30});
        r.shape(MESH_SPHERE, pod, {0.12f, 0.06f, 0}, {0.48f, 0.34f, 0.4f}, Z3, rgb(120, 40, 70), M_SKIN, 0, fl);
        r.shape(MESH_SPHERE, pod, {0.3f, 0.06f, 0}, {0.18f, 0.18f, 0.24f}, Z3, rgb(190, 255, 70), M_EMISSIVE, 2 + pulse * 6, fl);
        for (int k = 0; k < 5; k++)
            r.shape(MESH_CONE, pod, {0.28f, 0.2f, -0.14f + k * 0.07f}, {0.03f, 0.08f, 0.03f}, {0, 0, -30}, rgb(240, 240, 220), M_PAINT, 0, fl);
        r.light({x, y + 0.8f, 0.5f}, 3, rgb(190, 255, 70), 0.5f + pulse);
        break;
    }
    case Boss: {
        // The Gel Overlord: the syndicate's boss, fused with raw Gel. Armour plates over a glowing gel body.
        int phase = bossPhaseOf(e);
        Vector3 gel = phase == 1 ? rgb(110, 255, 90) : (phase == 2 ? rgb(255, 220, 60) : rgb(255, 70, 60));
        Vector3 plate = rgb(46, 50, 58), dark = rgb(26, 28, 34);
        float pulse = 0.5f + 0.5f * sinf(time * (2.0f + phase * 2.0f));
        bool walk = std::fabs(e.vx) > 1 && e.grounded;
        float s = walk ? sinf(time * 5 + e.x * 0.02f) : 0;
        float crouch = !e.grounded ? -0.2f : 0.0f;
        Matrix hips = joint(root, {0, 1.25f + crouch, 0}, {0, 0, -4});
        for (int side = -1; side <= 1; side += 2) {
            Matrix thigh = joint(hips, {0, 0, side * 0.42f}, {0, 0, s * 22 * side + (e.grounded ? 0 : 30)});
            r.boxM(thigh, {0, -0.32f, 0}, {0.46f, 0.66f, 0.46f}, Z3, plate, M_METAL, 0, fl);
            Matrix shin = joint(thigh, {0, -0.62f, 0}, {0, 0, -std::fabs(s) * 25 - (e.grounded ? 0 : 40)});
            r.boxM(shin, {0, -0.3f, 0}, {0.4f, 0.62f, 0.42f}, Z3, dark, M_METAL, 0, fl);
            r.boxM(shin, {0.12f, -0.62f, 0}, {0.7f, 0.16f, 0.52f}, Z3, plate, M_METAL, 0, fl);
            r.boxM(shin, {0.21f, -0.28f, 0}, {0.02f, 0.3f, 0.12f}, Z3, gel, M_EMISSIVE, 3, fl);
        }
        // Gel torso bulging through armour
        r.shape(MESH_SPHERE, hips, {0, 0.85f, 0}, {1.6f, 1.7f, 1.5f}, Z3, mul(gel, 0.5f), M_EMISSIVE, 0.9f + 0.5f * pulse, fl);
        r.boxM(hips, {0.1f, 0.9f, 0}, {1.2f, 1.4f, 1.3f}, Z3, plate, M_METAL, 0, fl);
        r.boxM(hips, {0.71f, 0.95f, 0}, {0.04f, 0.9f, 0.9f}, Z3, dark, M_METAL, 0, fl);
        // Pulsing core
        r.shape(MESH_SPHERE, hips, {0.74f, 1.05f, 0}, {0.36f, 0.36f, 0.36f}, Z3, gel, M_EMISSIVE, 4 + pulse * 6, fl);
        for (int k = 0; k < 6; k++) {
            float a = k * 60.0f + time * 40;
            r.boxM(joint(hips, {0.74f, 1.05f, 0}, {a, 0, 0}), {0.02f, 0.34f, 0}, {0.03f, 0.3f, 0.06f}, Z3, gel, M_EMISSIVE, 2.5f, fl);
        }
        // Shoulder plates and spines
        for (int side = -1; side <= 1; side += 2) {
            r.boxM(hips, {0, 1.62f, side * 0.78f}, {0.9f, 0.3f, 0.55f}, {side * -14.0f, 0, 0}, plate, M_METAL, 0, fl);
            for (int k = 0; k < 3; k++)
                r.shape(MESH_CONE, hips, {-0.25f + k * 0.25f, 1.86f, side * 0.85f}, {0.14f, 0.5f, 0.14f}, {side * -20.0f, 0, 0}, gel, M_EMISSIVE, 1.5f, fl);
        }
        // Head: crowned helm with three eyes
        Matrix head = joint(hips, {0.15f, 1.85f, 0}, {0, 0, sinf(time * 1.5f) * 4});
        r.boxM(head, {0, 0.22f, 0}, {0.55f, 0.5f, 0.55f}, Z3, dark, M_METAL, 0, fl);
        r.boxM(head, {0.28f, 0.22f, 0}, {0.04f, 0.14f, 0.46f}, Z3, rgb(20, 20, 24), M_METAL, 0, fl);
        for (int k = -1; k <= 1; k++)
            r.shape(MESH_SPHERE, head, {0.3f, 0.24f + (k == 0 ? 0.06f : 0), k * 0.14f}, {0.09f, 0.09f, 0.09f}, Z3, gel, M_EMISSIVE, 7, fl);
        for (int k = 0; k < 5; k++)
            r.shape(MESH_CONE, head, {-0.05f, 0.56f, -0.2f + k * 0.1f}, {0.07f, 0.3f + (k == 2 ? 0.2f : 0), 0.07f}, Z3, rgb(200, 170, 60), M_METAL, 0, fl);
        // Cannon arm (camera side) and gel claw arm
        float aimSwing = phase == 1 ? 80 : (phase == 2 ? 60 + 20 * sinf(time * 3) : 120 + 30 * sinf(time * 5));
        Matrix armA = joint(hips, {0.1f, 1.5f, 0.95f}, {0, 0, aimSwing});
        r.boxM(armA, {0, -0.35f, 0}, {0.42f, 0.72f, 0.42f}, Z3, plate, M_METAL, 0, fl);
        r.shape(MESH_CYLINDER, armA, {0, -0.95f, 0}, {0.5f, 0.7f, 0.5f}, Z3, dark, M_METAL, 0, fl);
        r.shape(MESH_SPHERE, armA, {0, -1.32f, 0}, {0.3f, 0.12f, 0.3f}, Z3, gel, M_EMISSIVE, 3 + pulse * 5, fl);
        Matrix armB = joint(hips, {0.1f, 1.5f, -0.95f}, {0, 0, 30 - s * 20});
        r.shape(MESH_SPHERE, armB, {0, -0.4f, 0}, {0.55f, 0.9f, 0.55f}, Z3, mul(gel, 0.55f), M_EMISSIVE, 1.2f, fl);
        for (int k = 0; k < 3; k++)
            r.shape(MESH_CONE, armB, {0.08f, -0.95f, -0.15f + k * 0.15f}, {0.1f, 0.4f, 0.1f}, {0, 0, 160}, rgb(230, 230, 210), M_PAINT, 0, fl);
        r.light({x + 0.8f, y + 2.4f, 1.2f}, 8, gel, 1.5f + pulse);
        break;
    }
    }
    if (e.frozen > 0) {
        // Ice crust while frozen by a cryo grenade
        Rect rc2 = enemyRect(e);
        float w = WX(rc2.w) + 0.2f, h = WY(0) - WY(rc2.h) + 0.15f;
        for (int k = 0; k < 7; k++)
            r.shape(MESH_GEM, MatrixIdentity(), {x - w / 2 + hf(k, e.kind) * w, y + hf(k + 9, e.kind) * h, (hf(k + 3, e.kind) - 0.5f) * 0.5f},
                    {0.22f, 0.32f, 0.22f}, {hf(k, 4) * 90, hf(k, 5) * 90, 0}, rgb(170, 225, 255), M_EMISSIVE, 0.9f + 0.3f * std::fmin(1.0f, e.frozen));
        r.light({x, y + h / 2, 0.6f}, 3, rgb(150, 220, 255), 0.8f);
    }
}

static void drawPickup(Renderer& r, const Pickup& p, float time) {
    float x = WX(p.x + 14), y = WY(p.y + 14) + sinf(time * 3 + p.x) * 0.1f;
    Vector3 col = pickupColor(p.kind);
    if (p.life < 2.0f && int(p.life * 10) % 2 == 0) return; // flicker before expiring
    Matrix spin = trs({x, y, 0}, {0, time * 90, 0}, {1, 1, 1});
    switch (p.kind) {
        case Health:
            r.boxM(spin, Z3, {0.5f, 0.16f, 0.16f}, Z3, col, M_EMISSIVE, 3);
            r.boxM(spin, Z3, {0.16f, 0.5f, 0.16f}, Z3, col, M_EMISSIVE, 3);
            break;
        case Ammo:
            r.boxM(spin, Z3, {0.46f, 0.3f, 0.3f}, Z3, rgb(80, 90, 60), M_METAL);
            r.boxM(spin, {0, 0.16f, 0}, {0.48f, 0.03f, 0.32f}, Z3, col, M_EMISSIVE, 2.5f);
            break;
        case DamageBoost:
            r.shape(MESH_GEM, spin, Z3, {0.4f, 0.6f, 0.4f}, Z3, col, M_EMISSIVE, 3);
            break;
        case SlowTime:
            r.shape(MESH_CONE, spin, {0, 0.13f, 0}, {0.34f, 0.26f, 0.34f}, {180, 0, 0}, col, M_EMISSIVE, 3);
            r.shape(MESH_CONE, spin, {0, -0.13f, 0}, {0.34f, 0.26f, 0.34f}, Z3, col, M_EMISSIVE, 3);
            r.boxM(spin, {0, 0.28f, 0}, {0.4f, 0.04f, 0.4f}, Z3, rgb(200, 190, 170), M_METAL);
            r.boxM(spin, {0, -0.28f, 0}, {0.4f, 0.04f, 0.4f}, Z3, rgb(200, 190, 170), M_METAL);
            break;
        default:
            r.shape(MESH_CONE, spin, {0, 0.1f, 0}, {0.36f, 0.3f, 0.12f}, Z3, col, M_EMISSIVE, 3);
            r.shape(MESH_CONE, spin, {0, -0.14f, 0}, {0.36f, 0.3f, 0.12f}, Z3, col, M_EMISSIVE, 3);
            break;
    }
    r.light({x, y, 0.6f}, 3.5f, col, 1.2f);
    // pedestal glow ring
    r.shape(MESH_CYLINDER, MatrixIdentity(), {x, y - 0.42f, 0}, {0.5f + 0.05f * sinf(time * 4), 0.02f, 0.5f}, Z3, col, M_EMISSIVE, 1.2f);
}

void drawScene(Renderer& r, const Game& g, FxState& fx, float time, float camX, bool showPlayer) {
    drawBackdrop(r, g, time, camX);
    drawLevel(r, g, time, camX);
    for (int i = 0; i < g.enemyCount; i++) {
        const Enemy& e = g.enemies[i];
        if (!e.active || std::fabs(WX(e.x) - camX) > 20) continue;
        drawEnemy(r, g, e, time);
    }
    for (const auto& p : g.pickups) if (p.active && std::fabs(WX(p.x) - camX) < 20) drawPickup(r, p, time);
    {
        int hero = g.p.hero;
        Vector3 col = g.p.boost > 0 ? rgb(255, 80, 50) : (hero == Kira ? rgb(255, 90, 220) : (hero == Marcus ? rgb(255, 170, 80) : rgb(255, 220, 120)));
        int lit = 0;
        for (const auto& bl : g.bullets) {
            if (!bl.active) continue;
            Vector3 b = {WX(bl.x + 4), WY(bl.y + 2), 0.1f};
            float ang = atan2f(-bl.vy, bl.vx) * RAD2DEG;
            Vector3 sz = hero == Quinn ? V(0.42f, 0.07f, 0.07f) : (hero == Kira ? V(0.26f, 0.05f, 0.05f) : V(0.14f, 0.08f, 0.08f));
            r.draw(MESH_CUBE, trs(b, {0, 0, ang}, sz), col, M_EMISSIVE, 8, 0, false);
            if (lit++ < 3) r.light(b, 3.5f, col, 1.6f);
        }
    }
    if (g.grenade.active) {
        Vector3 b = {WX(g.grenade.x + 6), WY(g.grenade.y + 6), 0};
        if (g.p.hero == Marcus) {
            float ang = atan2f(-g.grenade.vy, g.grenade.vx) * RAD2DEG;
            Matrix m = trs(b, {0, 0, ang - 90}, {1, 1, 1});
            r.shape(MESH_CYLINDER, m, Z3, {0.16f, 0.55f, 0.16f}, Z3, rgb(80, 86, 70), M_METAL);
            r.shape(MESH_CONE, m, {0, 0.36f, 0}, {0.16f, 0.18f, 0.16f}, Z3, rgb(200, 60, 40), M_PAINT);
            r.shape(MESH_SPHERE, m, {0, -0.34f, 0}, {0.2f, 0.3f, 0.2f}, Z3, rgb(255, 170, 70), M_EMISSIVE, 6);
            r.light(b, 5, rgb(255, 150, 60), 2.5f);
        } else if (g.p.hero == Kira) {
            r.shape(MESH_GEM, MatrixIdentity(), b, {0.3f, 0.3f, 0.3f}, {0, time * 400, time * 300}, rgb(150, 225, 255), M_EMISSIVE, 2.5f);
            r.light(b, 3.5f, rgb(140, 220, 255), 1.4f);
        } else {
            r.shape(MESH_SPHERE, MatrixIdentity(), b, {0.3f, 0.34f, 0.3f}, {0, 0, time * 600}, rgb(60, 80, 50), M_METAL);
            float blink = fmodf(time, 0.2f) < 0.1f ? 6.0f : 1.0f;
            r.shape(MESH_SPHERE, MatrixIdentity(), Vector3Add(b, {0, 0.18f, 0.05f}), {0.08f, 0.08f, 0.08f}, Z3, rgb(255, 50, 30), M_EMISSIVE, blink);
            r.light(b, 3, rgb(255, 60, 30), blink * 0.3f);
        }
    }
    for (const auto& bolt : g.bolts)
        if (bolt.active) {
            Vector3 b = {WX(bolt.x + 7), WY(bolt.y + 4), 0};
            if (bolt.gravity > 0) { // spitter gel blob
                r.shape(MESH_SPHERE, MatrixIdentity(), b, {0.32f, 0.32f, 0.32f}, Z3, rgb(190, 255, 70), M_EMISSIVE, 3);
                r.light(b, 3, rgb(190, 255, 70), 1.2f);
            } else {
                Vector3 c = bolt.vy != 0 ? rgb(255, 70, 60) : rgb(140, 255, 110);
                float ang = atan2f(-bolt.vy, bolt.vx) * RAD2DEG;
                r.shape(MESH_SPHERE, MatrixIdentity(), b, {0.4f, 0.2f, 0.2f}, {0, 0, ang}, c, M_EMISSIVE, 6);
                r.light(b, 4, c, 1.6f);
            }
        }
    if (g.explosion > 0) {
        float k = g.explosion / 0.3f;
        Vector3 c = {WX(g.explosionX), WY(g.explosionY), 0};
        float size = g.explosionRadius / 150.0f * 7.5f;
        bool cryo = g.p.hero == Kira;
        bool slam = g.p.hero == Marcus && g.p.specialTimer > HEROES[Marcus].specialCooldown - 0.35f;
        Vector3 ec = cryo ? rgb(150, 225, 255) : rgb(255, 150, 60);
        if (slam) {
            // Ground shockwave ring
            for (int k2 = 0; k2 < 24; k2++) {
                float a = k2 / 24.0f * 2 * PI, rad = (1 - k) * WX(g.explosionRadius);
                r.shape(MESH_GEM, MatrixIdentity(), {c.x + cosf(a) * rad, c.y + 0.15f, sinf(a) * rad * 0.6f}, {0.25f, 0.25f, 0.25f}, Z3, ec, M_EMISSIVE, 6 * k);
            }
        } else {
            r.shape(MESH_SPHERE, MatrixIdentity(), c, mul(V(1, 1, 1), size * (1 - k) + 0.5f), Z3, ec, M_EMISSIVE, 6 * k);
        }
        r.light(c, 14, ec, 6 * k);
    }
    if (showPlayer && g.mode != GameOver) drawHero(r, g, fx, time);
}

// ---------------------------------------------------------------------------
// Character gallery models
// ---------------------------------------------------------------------------
void drawHeroShowcase(Renderer& r, int hero, float time, float yaw, int pose) {
    static Game g;
    static FxState fx;
    g.p = Player();
    g.p.hero = hero; g.p.x = -14; g.p.y = SCREEN_H - 54; g.p.grounded = true; g.p.facing = 1;
    g.p.weapon = pose == 3 ? 2 : 1;
    showcase = true; showcaseYaw = yaw;
    drawHero(r, g, fx, time, pose);
    showcase = false;
}

void drawEnemyShowcase(Renderer& r, int kind, float time, float yaw) {
    static Game g;
    Enemy e;
    e.kind = kind; e.active = true; e.grounded = true; e.dir = 1;
    Rect rc = enemyRect(e);
    e.x = -rc.w / 2; e.y = SCREEN_H - rc.h;
    e.timer = fmodf(time, 2.5f); e.vx = kind == Brute || kind == Warrior ? 40.0f : 0.0f;
    if (kind == Fish) { e.timer = 0.45f; }
    g.p.x = 2000; // keep warriors out of attack stance
    showcase = true; showcaseYaw = yaw;
    drawEnemy(r, g, e, time);
    showcase = false;
}
