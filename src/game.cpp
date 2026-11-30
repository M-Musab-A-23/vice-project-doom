#include "game.h"
#include <algorithm>
#include <cmath>

float clampValue(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

bool overlaps(Rect a, Rect b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

Rect playerRect(const Player& p) { return {p.x, p.y, 28, p.crouch ? 30.0f : 54.0f}; }

// ---------------------------------------------------------------------------
// Heroes and enemies
// ---------------------------------------------------------------------------
const HeroDef HEROES[HERO_COUNT] = {
    // Quinn Hart: balanced all-rounder. One heavy Magnum round in flight at a time.
    {"QUINN HART", "THE GHOST OF VICE", 100, 235, 510, 0.0f, false,
     "LASER WHIP", 30, 0.19f, 0.29f, 84, 42,
     "MAGNUM", 25, 10, 1, 1, 660, 0.0f, 2.0f, 0.25f,
     "FRAG GRENADES", 60, 3, 150, 390, 180, 900, 1.15f, 0.0f, false,
     "CHRONO BURST", 15.0f},
    // Kira Vale: fast and agile. Rapid blades, twin SMGs, freezing grenades, built-in double jump.
    {"KIRA VALE", "THE RUNNER", 80, 285, 540, 0.0f, true,
     "PLASMA BLADES", 18, 0.12f, 0.16f, 62, 40,
     "TWIN SMGS", 9, 40, 1, 4, 760, 0.06f, 1.4f, 0.09f,
     "CRYO GRENADES", 25, 4, 130, 420, 160, 900, 1.0f, 3.0f, false,
     "PHASE DASH", 4.0f},
    // Marcus "Anvil" Brody: slow, armoured powerhouse with a hammer, shotgun and rockets.
    {"MARCUS BRODY", "THE ANVIL", 160, 190, 490, 0.3f, false,
     "SHOCK HAMMER", 50, 0.26f, 0.55f, 100, 54,
     "SCATTER SHOTGUN", 12, 10, 5, 5, 620, 0.16f, 0.36f, 0.6f,
     "ROCKET LAUNCHER", 90, 3, 170, 720, 0, 0, 2.5f, 0.0f, true,
     "SEISMIC SLAM", 10.0f},
};

const EnemyDef ENEMIES[ENEMY_KINDS] = {
    {"SPIKED CRAWLER", 40, 12, 50, 32, 24},
    {"BLUE JUMPER", 30, 12, 75, 32, 40},
    {"GEL HORNET", 20, 10, 75, 32, 40},
    {"GEL LEOPARD", 50, 14, 100, 46, 30},
    {"GEL TROOPER", 60, 12, 100, 32, 40},
    {"BOUND WARRIOR", 90, 20, 125, 32, 40},
    {"LEAPING PIRANHA", 40, 12, 100, 32, 40},
    {"GEL BRUTE", 160, 25, 200, 44, 60},
    {"SENTRY DRONE", 35, 8, 120, 34, 26},
    {"GEL SPITTER", 60, 10, 110, 34, 40},
    {"THE GEL OVERLORD", 1400, 30, 5000, 90, 130},
};

const HeroDef& heroOf(const Player& p) { return HEROES[p.hero < 0 || p.hero >= HERO_COUNT ? 0 : p.hero]; }

Rect enemyRect(const Enemy& e) {
    const EnemyDef& d = ENEMIES[e.kind < 0 || e.kind >= ENEMY_KINDS ? 0 : e.kind];
    return {e.x, e.y, d.w, d.h};
}

// Laser grids pulse: on for 1.8 s, off for 1.4 s, each column slightly out of step.
bool laserOn(const Game& g, int col) { return std::fmod(g.elapsed + col * 0.21f, 3.2f) < 1.8f; }
// Conveyor belts alternate direction from screen to screen.
int conveyorDir(const Game& g, int col) { (void)g; return (col / 24) % 2 == 0 ? 1 : -1; }
int bossPhaseOf(const Enemy& e) {
    int maxHp = ENEMIES[Boss].hp;
    return e.hp > maxHp * 2 / 3 ? 1 : (e.hp > maxHp / 3 ? 2 : 3);
}

int activeBullets(const Game& g) {
    int n = 0;
    for (const auto& b : g.bullets) n += b.active ? 1 : 0;
    return n;
}

unsigned randomNumber(Game& g) { g.seed = g.seed * 1664525u + 1013904223u; return g.seed >> 8; }

const char* levelName(int n) {
    const char* names[STAGE_COUNT] = {"THE CONSTRUCTION SITE", "RICARDO PORT", "CLIFFS / WATERFALLS / JUNGLE",
                                      "THE NEON DISTRICT", "THE FROZEN DAM", "THE VOLCANIC MINE", "THE SYNDICATE LAB"};
    return names[n < 0 ? 0 : (n >= STAGE_COUNT ? STAGE_COUNT - 1 : n)];
}

int currentScreen(const Game& g) { return int(clampValue(g.p.x / SCREEN_W, 0, float(g.screens - 1))); }

bool solidAt(const Game& g, int c, int r) {
    if (c < 0 || c >= g.screens * 24) return true;
    if (r < 0) return true;
    if (r >= ROWS) return false;
    char t = g.tiles[r][c];
    return t == '#' || t == 'C' || t == 'M' || t == 'B' || t == 'I' || t == 'K' || (t == 'V' && g.crumble[r][c] >= 0);
}

bool isWaterColumn(const Game& g, int c) {
    if ((g.level != 2 && g.level != 4) || c < 0 || c >= g.screens * 24) return false;
    return g.tiles[ROWS - 1][c] == '.';
}

static bool blocked(const Game& g, Rect b) {
    int x0 = int(std::floor(b.x / TILE)), x1 = int(std::floor((b.x + b.w - 0.01f) / TILE));
    int y0 = int(std::floor(b.y / TILE)), y1 = int(std::floor((b.y + b.h - 0.01f) / TILE));
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            if (solidAt(g, x, y)) return true;
    return false;
}

// Resolve each axis separately. Small substeps stop fast movement passing through tiles.
static void moveBody(const Game& g, float& x, float& y, float& vx, float& vy, float w, float h, float dt, bool& ground) {
    ground = false;
    int steps = 1 + int((std::fabs(vx) + std::fabs(vy)) * dt / 10);
    for (int i = 0; i < steps; i++) {
        float dx = vx * dt / steps, dy = vy * dt / steps;
        x += dx;
        if (blocked(g, {x, y, w, h})) {
            if (dx > 0) x = std::floor((x + w - 0.01f) / TILE) * TILE - w;
            if (dx < 0) x = (std::floor(x / TILE) + 1) * TILE;
            vx = 0;
        }
        y += dy;
        if (blocked(g, {x, y, w, h})) {
            if (dy > 0) { y = std::floor((y + h - 0.01f) / TILE) * TILE - h; ground = true; }
            if (dy < 0) y = (std::floor(y / TILE) + 1) * TILE;
            vy = 0;
        }
    }
}

static void platform(Game& g, int x0, int x1, int row, char tile) {
    for (int x = x0; x <= x1; x++)
        if (x >= 0 && x < COLS) g.tiles[row][x] = tile;
}

static void addPickup(Game& g, float x, float y, int kind, float life) {
    for (int i = 0; i < MAX_PICKUPS; i++)
        if (!g.pickups[i].active) { g.pickups[i] = {x, y, life, kind, true}; return; }
}

static void buildMap(Game& g) {
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) { g.tiles[y][x] = '.'; g.crumble[y][x] = 0; }
    // Authored screen modules: each has a low route and an optional upper route.
    // World boundaries have ground at the same height to make returning safe.
    for (int s = 0; s < g.screens; s++) {
        int b = s * 24;
        platform(g, b, b + 23, 14, g.level == 1 ? 'C' : '#');
        platform(g, b, b + 23, 15, '#');
        if (g.level == 0) {
            platform(g, b + 5, b + 10, 11, '#'); platform(g, b + 13, b + 18, 8, '#');
            platform(g, b + 10, b + 13, 11, 'B');
            for (int y = 11; y < 14; y++) g.tiles[y][b + 6] = 'L';
            for (int y = 8; y < 14; y++) g.tiles[y][b + 17] = 'L';
            if (s > 0) { for (int y = 14; y < 16; y++) for (int x = b + 11; x <= b + 13; x++) g.tiles[y][x] = '.'; }
        } else if (g.level == 1) {
            platform(g, b + 5, b + 8, 12, 'C'); platform(g, b + 11, b + 15, 10, 'C');
            platform(g, b + 17, b + 20, 12, 'M');
            for (int y = 12; y < 14; y++) g.tiles[y][b + 7] = 'L';
            for (int y = 10; y < 14; y++) g.tiles[y][b + 14] = 'L';
        } else if (g.level == 3) {
            // Neon District rooftops: gaps between buildings, billboards, water towers.
            bool odd = s % 2 == 1;
            int gap = b + (odd ? 9 : 13);
            if (s > 0) for (int y = 14; y < 16; y++) for (int x = gap; x <= gap + 2; x++) g.tiles[y][x] = '.';
            int tower = b + (odd ? 15 : 4);
            platform(g, tower, tower + 3, 10, '#');
            for (int y = 10; y < 14; y++) g.tiles[y][tower] = 'L';
            platform(g, b + (odd ? 2 : 17), b + (odd ? 5 : 20), 8, 'M');  // neon sign ledge
            g.tiles[13][b + 21] = '#';                                   // rooftop AC unit
            if (!odd) g.tiles[13][b + 2] = '#';
        } else if (g.level == 4) {
            // Frozen Dam: ice sheets, freezing water and the dam walkway.
            platform(g, b, b + 23, 14, 'I');
            platform(g, b, b + 3, 14, '#'); platform(g, b + 20, b + 23, 14, '#');
            if (s % 2 == 1) for (int y = 14; y < 16; y++) for (int x = b + 9; x <= b + 11; x++) g.tiles[y][x] = '.';
            platform(g, b + 4, b + 7, 11, 'I');
            platform(g, b + 13, b + 19, 10, 'M');
            for (int y = 10; y < 14; y++) g.tiles[y][b + 13] = 'L';
        } else if (g.level == 5) {
            // Volcanic Mine: lava pits crossed by crumbling rock, an upper tunnel and rock pillars.
            if (s > 0) {
                for (int x = b + 9; x <= b + 13; x++) { g.tiles[14][x] = 'B'; g.tiles[15][x] = 'H'; }
            }
            platform(g, b + 7, b + 15, 10, '#');
            for (int y = 10; y < 14; y++) g.tiles[y][b + 6] = 'L';
            g.tiles[12][b + 18] = '#'; g.tiles[13][b + 18] = '#';
        } else if (g.level == 6) {
            // Syndicate Lab: conveyors and laser grids; the last screen is the boss arena.
            if (s < g.screens - 1) {
                platform(g, b + 3, b + 8, 14, 'K');
                platform(g, b + 12, b + 20, 9, 'M');
                for (int y = 9; y < 14; y++) g.tiles[y][b + 12] = 'L';
                for (int y = 10; y < 14; y++) g.tiles[y][b + 16] = 'Z';
            } else {
                platform(g, b + 3, b + 6, 12, 'M'); platform(g, b + 17, b + 20, 12, 'M');
            }
        } else {
            platform(g, b + 5, b + 8, 12, '#'); platform(g, b + 12, b + 15, 10, 'V');
            platform(g, b + 18, b + 20, 12, '#');
            if (s == 0 || s == 2 || s == 4) {
                for (int y = 14; y < 16; y++) for (int x = b + 9; x <= b + 16; x++) g.tiles[y][x] = '.';
                platform(g, b + 10, b + 12, 13, '#'); platform(g, b + 14, b + 16, 12, '#');
            }
            if (g.vineCount < MAX_VINES) g.vines[g.vineCount++] = {float((b + 13) * TILE), 170, 250, 0, 0};
        }
        if (s == 0) addPickup(g, float(b * TILE + 320), 425, DoubleJump, 10000);
        if (s % 2 == 1) addPickup(g, float(b * TILE + 740), 435, SlowTime, 10000);
        addPickup(g, float(b * TILE + 580), 335, Ammo, 10000);
    }
}

// True when an enemy standing at x has floor under both edges of its body.
static bool groundUnder(const Game& g, float x, float w) {
    int c0 = int(x / TILE), c1 = int((x + w - 1) / TILE);
    return solidAt(g, c0, 14) && solidAt(g, c1, 14);
}

void loadLevel(Game& g, int level) {
    int lives = g.p.lives, hp = g.p.hp, reserve = g.p.reserve, hero = g.p.hero;
    const int screensPerStage[STAGE_COUNT] = {4, 5, 6, 5, 5, 5, 4};
    level = level < 0 ? 0 : (level >= STAGE_COUNT ? STAGE_COUNT - 1 : level);
    g.level = level; g.screens = screensPerStage[level];
    g.bossIndex = -1; g.bossPhase = 0; g.bossDefeated = 0;
    g.p = Player(); g.p.lives = lives; g.p.hp = hp; g.p.reserve = reserve; g.p.hero = hero;
    const HeroDef& h = heroOf(g.p);
    g.p.ammo = h.gunAmmo; g.p.grenades = h.bombCount;
    g.elapsed = 0; g.healthClock = 0; g.spawnClock = 0; g.kills = 0; g.vineCount = 0; g.explosion = 0;
    g.lastJump = g.lastAttack = g.lastGrab = g.lastSpecial = false;
    for (auto& b : g.bullets) b = Projectile();
    g.grenade = Projectile();
    for (auto& b : g.bolts) b = Projectile();
    for (auto& p : g.pickups) p = Pickup();
    for (auto& e : g.enemies) e = Enemy();
    buildMap(g);
    // Enemy roster per stage: crawler, jumper, insect, leopard, shooter, warrior, fish, brute, drone, spitter
    // Roster per stage: crawler, jumper, hornet, leopard, trooper, warrior, piranha, brute, drone, spitter, boss
    const int counts[STAGE_COUNT][ENEMY_KINDS] = {
        {4, 5, 6, 0, 0, 0, 0, 2, 2, 0, 0},
        {0, 0, 0, 10, 4, 8, 0, 2, 4, 0, 0},
        {0, 5, 7, 10, 0, 8, 10, 2, 2, 5, 0},
        {0, 5, 4, 4, 5, 0, 0, 2, 6, 0, 0},
        {6, 5, 0, 4, 4, 0, 0, 3, 5, 0, 0},
        {8, 0, 6, 0, 0, 0, 0, 4, 3, 4, 0},
        {4, 0, 0, 0, 6, 0, 0, 3, 6, 0, 1}};
    int order[MAX_ENEMIES], count = 0;
    for (int k = 0; k < Boss; k++) for (int n = 0; n < counts[level][k] && count < MAX_ENEMIES; n++) order[count++] = k;
    // Fisher-Yates shuffles spawn order while preserving the per-stage totals.
    for (int i = count - 1; i > 0; i--) { int j = randomNumber(g) % (i + 1); int t = order[i]; order[i] = order[j]; order[j] = t; }
    int regular = count;
    for (int n = 0; n < counts[level][Boss]; n++) order[count++] = Boss;   // the boss always comes last
    g.enemyCount = count;
    int usable = counts[level][Boss] ? g.screens - 1 : g.screens;          // keep the boss arena clear
    const int waterScreens[] = {0, 2, 4};
    int fishPlaced = 0;
    for (int i = 0; i < count; i++) {
        Enemy& e = g.enemies[i]; e.kind = order[i];
        int screen = e.kind == Boss ? g.screens - 1 : i * usable / std::max(1, regular);
        e.x = float(screen * SCREEN_W + 260 + (i * 137) % 600);
        if (e.kind == Fish) {
            // Fish live only in the water pits, leaping between the stepping stones.
            int s = waterScreens[fishPlaced % 3];
            int col = s * 24 + ((fishPlaced / 3) % 2 ? 13 : 9);
            e.x = float(col * TILE + 4);
            e.y = 570;
            fishPlaced++;
        } else if (e.kind == Insect) {
            e.y = 350 + float(i % 3) * 45;
        } else if (e.kind == Drone) {
            e.y = 240 + float(i % 3) * 50;
        } else if (e.kind == Boss) {
            e.x = float(screen * SCREEN_W + 15 * TILE);
            e.y = 560 - enemyRect(e).h;
            g.bossIndex = i;
        } else {
            Rect r = enemyRect(e);
            // Slide a walker right (wrapping within its screen) until it stands on floor.
            float base = float(screen * SCREEN_W);
            for (int tries = 0; tries < 24 && !groundUnder(g, e.x, r.w); tries++) {
                e.x += TILE;
                if (e.x > base + SCREEN_W - 80) e.x = base + 200;
            }
            e.y = 560 - r.h;
            // Raise a spawn out of solid platforms.
            while (blocked(g, enemyRect(e)) && e.y > 80) e.y -= TILE;
        }
        e.homeX = e.x; e.homeY = e.y; e.hp = ENEMIES[e.kind].hp;
        e.timer = float(i % 4) * 0.35f; e.dir = -1;
    }
}

void newGame(Game& g, unsigned seed, int hero) {
    g = Game(); g.seed = seed ? seed : 1;
    g.p.hero = hero < 0 || hero >= HERO_COUNT ? Quinn : hero;
    g.p.hp = heroOf(g.p).maxHp;
    loadLevel(g, 0); g.mode = Playing;
}

static void loseLife(Game& g) {
    g.p.lives--; g.deaths++;
    if (g.p.lives <= 0) { g.mode = GameOver; return; }
    int screen = currentScreen(g);
    g.p.x = float(screen * SCREEN_W + 60); g.p.y = 480; g.p.vx = g.p.vy = 0;
    g.p.hp = heroOf(g.p).maxHp + g.p.reserve; g.p.reserve = 0; g.p.hurt = 2;
    g.p.vine = -1; g.p.crouch = false; g.p.climbing = false; g.p.dash = 0;
    for (auto& b : g.bullets) b.active = false;
    g.grenade.active = false;
}

void damagePlayer(Game& g, int damage) {
    if (g.p.hurt > 0 || g.p.dash > 0 || g.mode != Playing) return;
    float armor = heroOf(g.p).armor;
    if (armor > 0) damage = std::max(1, int(damage * (1.0f - armor) + 0.5f));
    if (g.p.shield > 0) damage = (damage + 3) / 4;
    g.p.hp -= damage; g.p.hurt = 1.0f; g.hitSerial++;
    if (!g.p.climbing && g.p.vine < 0) g.p.vy = -180;
    if (g.p.hp <= 0) loseLife(g);
}

void collectPickup(Game& g, int kind) {
    Player& p = g.p; g.pickupSerial++; g.lastPickupKind = kind;
    const HeroDef& h = heroOf(p);
    if (kind == Health) { p.hp += 100; p.reserve = int(clampValue(float(p.hp - h.maxHp), 0, 200)); p.shield = 4; }
    if (kind == Ammo) { p.ammo += std::max(2, h.gunAmmo / 2); p.grenades += 1; }
    if (kind == DamageBoost) p.boost = 8;
    if (kind == SlowTime) p.slow = 7;
    if (kind == DoubleJump) p.doubleJump = true;
}

void hitEnemy(Game& g, int i, int damage) {
    Enemy& e = g.enemies[i]; if (!e.active) return;
    e.hp -= damage; e.flash = .12f; g.hitSerial++;
    if (e.hp > 0) return;
    e.active = false; g.kills++;
    g.score += ENEMIES[e.kind].points;
    if (e.kind == Boss) {
        Rect r = enemyRect(e);
        g.bossDefeated = 0.01f;
        g.explosion = .3f; g.explosionX = r.x + r.w / 2; g.explosionY = r.y + r.h / 2; g.explosionRadius = 260; g.explodeSerial++;
        for (auto& b : g.bolts) b.active = false;
        return;
    }
    if (e.kind == Crawler || e.kind == Brute) addPickup(g, e.x, e.y + enemyRect(e).h - 28, int(randomNumber(g) % 2) ? Ammo : DamageBoost, 14);
}

void completeLevel(Game& g) {
    if (g.mode != Playing) return;
    g.score += 1000 + 500 * g.level;
    if (g.level == 0) g.score += g.elapsed < 30 ? 1200 : (g.elapsed < 45 ? 1000 : (g.elapsed < 60 ? 500 : 0));
    if (g.level == STAGE_COUNT - 1) { if (g.deaths == 0) g.score += 5000; g.mode = Victory; }
    else g.mode = StageClear;
}

static void spawnBolt(Game& g, float x, float y, float vx, float vy, float gravity, int damage) {
    for (auto& b : g.bolts)
        if (!b.active) {
            b = Projectile();
            b.x = x; b.y = y; b.vx = vx; b.vy = vy; b.gravity = gravity; b.damage = damage; b.life = 5; b.active = true;
            g.boltSerial++;
            return;
        }
}

// Adds a new enemy at runtime (used by the boss to call in drones).
static void spawnEnemy(Game& g, int kind, float x, float y) {
    if (g.enemyCount >= MAX_ENEMIES) return;
    Enemy& e = g.enemies[g.enemyCount++];
    e = Enemy(); e.kind = kind; e.hp = ENEMIES[kind].hp; e.x = x; e.y = y; e.homeX = x; e.homeY = y;
    e.active = e.spawned = true;
}

// Enemy projectile. Aimed shots head for the player; lobbed ones arc under gravity.
static void fireBolt(Game& g, Enemy& e, bool aimed, bool lobbed) {
    Rect r = enemyRect(e);
    float sx = e.x + r.w / 2 - 6, sy = e.y + r.h / 2 - 4;
    for (auto& b : g.bolts)
        if (!b.active) {
            b = Projectile();
            b.x = sx; b.y = sy; b.life = 5; b.damage = 12; b.active = true;
            float tx = g.p.x + 14 - sx, ty = g.p.y + 27 - sy;
            if (lobbed) {
                // Pick a lob that lands near the player after ~1.1 s.
                float t = 1.1f;
                b.gravity = 700;
                b.vx = clampValue(tx / t, -300, 300);
                b.vy = clampValue((ty - 0.5f * b.gravity * t * t) / t, -650, 200);
                b.damage = 14;
            } else if (aimed) {
                float len = std::sqrt(tx * tx + ty * ty);
                if (len < 1) len = 1;
                b.vx = tx / len * 260; b.vy = ty / len * 260;
                b.damage = 10;
            } else {
                b.vx = float(e.dir * 220); b.vy = 0;
            }
            g.boltSerial++;
            return;
        }
}

static void explode(Game& g, float x, float y, int damage, float radius, float freeze) {
    g.grenade.active = false;
    g.explosion = .3f; g.explosionX = x; g.explosionY = y; g.explosionRadius = radius;
    g.hitSerial++; g.explodeSerial++;
    for (int i = 0; i < g.enemyCount; i++)
        if (g.enemies[i].active) {
            Rect r = enemyRect(g.enemies[i]); float dx = r.x + r.w / 2 - x, dy = r.y + r.h / 2 - y;
            if (dx * dx + dy * dy < radius * radius) {
                if (freeze > 0) g.enemies[i].frozen = g.enemies[i].kind == Boss ? std::min(freeze, 0.8f) : freeze;
                hitEnemy(g, i, damage);
            }
        }
}

static void attack(Game& g, const Input& in) {
    Player& p = g.p;
    const HeroDef& h = heroOf(p);
    if (p.cooldown > 0) return;
    float dx = in.aiming ? in.aimX - (p.x + 14) : float(p.facing);
    float dy = in.aiming ? in.aimY - (p.y + 22) : 0;
    float length = std::sqrt(dx * dx + dy * dy);
    if (length < 1) { dx = float(p.facing); dy = 0; length = 1; }
    dx /= length; dy /= length;
    if (p.weapon == 1) { p.attackTime = h.meleeTime; p.cooldown = h.meleeCooldown; g.shotSerial++; g.swingSerial++; }
    if (p.weapon == 2 && p.ammo > 0 && activeBullets(g) + h.gunPellets <= h.gunMaxBullets) {
        p.ammo--; p.cooldown = h.gunCooldown; p.attackTime = .12f; g.shotSerial++;
        float base = std::atan2(dy, dx);
        int damage = p.boost > 0 ? h.gunDamage * 2 : h.gunDamage;
        int fired = 0;
        for (auto& b : g.bullets) {
            if (fired >= h.gunPellets) break;
            if (b.active) continue;
            float spread = h.gunPellets > 1 ? (float(fired) / (h.gunPellets - 1) - 0.5f) * 2 * h.gunSpread
                                            : (float(randomNumber(g) % 1000) / 1000.0f - 0.5f) * 2 * h.gunSpread;
            float a = base + spread;
            float ax = std::cos(a), ay = std::sin(a);
            // Twin SMGs alternate barrels.
            float side = p.hero == Kira ? ((g.shotSerial % 2) ? 5.0f : -5.0f) : 0.0f;
            b = Projectile();
            b.x = p.x + 14 + ax * 24; b.y = p.y + 22 + ay * 24 + side;
            b.vx = ax * h.gunSpeed; b.vy = ay * h.gunSpeed;
            b.life = h.gunLife; b.damage = damage; b.active = true;
            fired++;
        }
    }
    if (p.weapon == 3 && p.grenades > 0 && !g.grenade.active) {
        p.grenades--; p.cooldown = .6f; p.attackTime = .15f; g.shotSerial++;
        g.grenade = Projectile();
        g.grenade.x = p.x + 14; g.grenade.y = p.y + 12;
        g.grenade.vx = dx * h.bombSpeed; g.grenade.vy = dy * h.bombSpeed - h.bombLift;
        g.grenade.life = h.bombFuse; g.grenade.damage = h.bombDamage; g.grenade.active = true;
        g.grenade.gravity = h.bombGravity;
    }
}

// Q ability: each hero has their own.
static void special(Game& g) {
    Player& p = g.p;
    const HeroDef& h = heroOf(p);
    if (p.specialTimer > 0) return;
    if (p.hero == Quinn) {
        p.slow = std::max(p.slow, 3.5f);
    } else if (p.hero == Kira) {
        p.dash = 0.22f; p.vine = -1; p.climbing = false;
        g.swingSerial++; // dash damage counts as its own strike
    } else {
        if (!p.grounded) return;
        g.explosion = .3f; g.explosionX = p.x + 14; g.explosionY = p.y + 54; g.explosionRadius = 170;
        for (int i = 0; i < g.enemyCount; i++) {
            Enemy& e = g.enemies[i];
            if (!e.active) continue;
            Rect r = enemyRect(e);
            float ex = r.x + r.w / 2 - (p.x + 14), ey = r.y + r.h - (p.y + 54);
            if (std::fabs(ex) < 170 && std::fabs(ey) < 90) {
                if (e.kind != Insect && e.kind != Drone && e.kind != Fish && e.kind != Boss) e.vy = -320;
                hitEnemy(g, i, 40);
            }
        }
    }
    p.specialTimer = h.specialCooldown;
    g.specialSerial++;
}

static void updatePlayer(Game& g, const Input& in, float dt) {
    Player& p = g.p;
    const HeroDef& hero = heroOf(p);
    bool jumpPressed = in.jump && !g.lastJump, grab = in.grab && !g.lastGrab;
    if (jumpPressed) p.jumpBuffer = JUMP_BUFFER;
    else p.jumpBuffer = clampValue(p.jumpBuffer - dt, 0, 1);
    if (in.weapon >= 1 && in.weapon <= 3) p.weapon = in.weapon;
    if (in.special && !g.lastSpecial) special(g);
    int col = int((p.x + 14) / TILE);
    int firstLadderRow = ROWS;
    bool ladder = false;
    float nearest = 100000;
    int candidate = -1;
    // The ladder is narrower than the hero. W/Up (or S/Down from the top) catches a
    // nearby ladder rather than demanding pixel-perfect alignment.
    for (int c = col - 2; c <= col + 2; c++)
        if (c >= 0 && c < COLS)
            for (int r = 0; r < ROWS; r++)
                if (g.tiles[r][c] == 'L') {
                    float distance = std::fabs(float(c * TILE + TILE / 2) - (p.x + 14));
                    if (distance > 66 || distance >= nearest) continue;
                    if (overlaps({p.x, p.y, 28, p.crouch ? 30.0f : 54.0f},
                                 {float(c * TILE - 52), float(r * TILE - 4), float(TILE + 104), float(TILE + 4)})) {
                        nearest = distance; candidate = c;
                    }
                }
    if (candidate >= 0) {
        col = candidate; ladder = true;
        for (int r = 0; r < ROWS; r++) if (g.tiles[r][col] == 'L') { firstLadderRow = r; break; }
    }
    if (p.dash > 0) ladder = false;
    // Standing on the deck above a ladder, Down starts a descent instead of a crouch.
    bool atLadderTop = ladder && p.grounded && p.y + 54 <= firstLadderRow * TILE + 1;
    bool wantCrouch = in.down && p.grounded && !ladder && p.dash <= 0;
    if (wantCrouch && !p.crouch) { p.y += 24; p.crouch = true; }
    if (!wantCrouch && p.crouch && !blocked(g, {p.x, p.y - 24, 28, 54})) { p.y -= 24; p.crouch = false; }
    float targetVx = (in.right - in.left) * (p.crouch ? hero.speed * 0.53f : hero.speed);
    int footCol = int((p.x + 14) / TILE), footRow = int((p.y + (p.crouch ? 30 : 54) + 2) / TILE);
    char under = (p.grounded && footRow >= 0 && footRow < ROWS && footCol >= 0 && footCol < COLS) ? g.tiles[footRow][footCol] : '.';
    if (under == 'I') {
        // Ice: slow to start, slow to stop.
        float acc = 520 * dt;
        p.vx += clampValue(targetVx - p.vx, -acc, acc);
    } else {
        p.vx = targetVx;
    }
    if (under == 'K') p.vx += conveyorDir(g, footCol) * 110.0f;
    if (targetVx != 0) p.facing = targetVx > 0 ? 1 : -1;
    if (ladder && (in.up || in.down) && !(atLadderTop && in.up)) {
        p.climbing = true; p.vy = (in.down - in.up) * 160.0f; p.jumps = 0;
        p.vx = 0;
        p.x = col * TILE + (TILE - 28) / 2.0f;
        if (atLadderTop && in.down) p.y += 3; // drop through the ladder opening
    } else if (!ladder) p.climbing = false;
    else if (p.climbing) p.vy = 0;

    if (p.vine >= 0) {
        Vine& v = g.vines[p.vine];
        p.x = v.x + std::sin(v.angle) * v.length - 14;
        p.y = v.y + std::cos(v.angle) * v.length - 20;
        p.vy = 0;
        if (jumpPressed || grab || v.regrow > 0) {
            p.vine = -1; p.vy = -430; p.vx = p.facing * 300; p.jumps = 1; p.jumpBuffer = 0; g.jumpSerial++;
        }
    } else {
        if (grab)
            for (int i = 0; i < g.vineCount; i++) {
                Vine& v = g.vines[i];
                float x = v.x + std::sin(v.angle) * v.length, y = v.y + std::cos(v.angle) * v.length;
                if (v.regrow <= 0 && std::fabs(p.x + 14 - x) < 70 && std::fabs(p.y + 25 - y) < 90) { p.vine = i; break; }
            }
        if (p.grounded) p.coyote = COYOTE_TIME;
        else p.coyote = clampValue(p.coyote - dt, 0, 1);
        // Walking off a ledge spends the ground jump once coyote time is over.
        if (!p.grounded && !p.climbing && p.coyote <= 0 && p.jumps == 0) p.jumps = 1;
        bool extraJump = p.doubleJump || hero.innateDoubleJump;
        bool canJump = p.grounded || p.climbing || p.coyote > 0 || (extraJump && p.jumps < 2);
        if (p.vine < 0 && p.jumpBuffer > 0 && canJump && p.dash <= 0) {
            p.vy = -hero.jumpVelocity; p.jumps++; p.grounded = false; p.climbing = false; p.coyote = 0; p.jumpBuffer = 0;
            g.jumpSerial++;
            if (p.jumps == 2) p.energy += .5f * hero.jumpVelocity * hero.jumpVelocity;
        }
        if (p.dash > 0) {
            // Phase dash: a fast horizontal burst that passes through enemies.
            p.dash = std::max(0.0f, p.dash - dt);
            p.vx = p.facing * 900.0f; p.vy = 0;
            Rect body = playerRect(p);
            for (int i = 0; i < g.enemyCount; i++) {
                Enemy& e = g.enemies[i];
                if (e.active && e.lastSwing != g.swingSerial && overlaps(body, enemyRect(e))) { e.lastSwing = g.swingSerial; hitEnemy(g, i, 25); }
            }
        } else if (!p.climbing) p.vy = clampValue(p.vy + 1250 * dt, -650, 700);
        moveBody(g, p.x, p.y, p.vx, p.vy, 28, p.crouch ? 30 : 54, dt, p.grounded);
        if (p.climbing && in.up && p.y + 54 <= firstLadderRow * TILE) {
            // Step from the ladder opening onto the adjacent upper platform.
            p.x = (col + 1) * TILE + 3.0f;
            p.y = firstLadderRow * TILE - 54.0f;
            p.climbing = false; p.grounded = true; p.vy = 0;
        }
        if (p.climbing && p.grounded && in.down) p.climbing = false; // reached the bottom
        if (p.grounded) p.jumps = 0;
    }
    p.x = clampValue(p.x, 0, float(g.screens * SCREEN_W - 28));
    if (p.y > SCREEN_H + 80) loseLife(g);
    if (in.aiming && p.dash <= 0 && std::fabs(in.aimX - (p.x + 14)) > 12) p.facing = in.aimX > p.x + 14 ? 1 : -1;
    if (in.attack && p.dash <= 0) attack(g, in);
    if (p.attackTime > 0 && p.weapon == 1) {
        float reach = hero.meleeReach, height = p.crouch ? hero.meleeHeight * 0.6f : hero.meleeHeight;
        Rect melee = {p.facing > 0 ? p.x + 22 : p.x + 6 - reach, p.y + 8, reach, height};
        int damage = hero.meleeDamage;
        // Each swing damages a given enemy at most once.
        for (int i = 0; i < g.enemyCount; i++) {
            Enemy& e = g.enemies[i];
            if (e.active && e.lastSwing != g.swingSerial && overlaps(melee, enemyRect(e))) {
                e.lastSwing = g.swingSerial;
                if (p.hero == Marcus && e.kind != Drone && e.kind != Insect && e.kind != Fish && e.kind != Boss) { e.vy = -220; e.vx = p.facing * 120.0f; }
                hitEnemy(g, i, damage);
            }
        }
        for (int i = 0; i < g.vineCount; i++) {
            Vine& v = g.vines[i];
            float tipX = v.x + std::sin(v.angle) * v.length, tipY = v.y + std::cos(v.angle) * v.length;
            if (v.regrow <= 0 && overlaps(melee, {tipX - 12, tipY - 12, 24, 24})) v.regrow = 4;
        }
        for (int y = 0; y < ROWS; y++)
            for (int x = 0; x < g.screens * 24; x++)
                if (g.tiles[y][x] == 'V' && g.crumble[y][x] >= 0 && overlaps(melee, {float(x * TILE), float(y * TILE), 40, 40}))
                    g.crumble[y][x] = -4;
    }
    g.lastJump = in.jump; g.lastAttack = in.attack; g.lastGrab = in.grab; g.lastSpecial = in.special;
}

static void updateEnemies(Game& g, float dt) {
    int screen = currentScreen(g);
    g.spawnClock += dt;
    // Reveal one queued enemy every 0.4s when its screen is reached; never respawn a kill.
    if (g.spawnClock >= .4f)
        for (int i = 0; i < g.enemyCount; i++) {
            Enemy& e = g.enemies[i];
            if (!e.spawned && int(e.homeX / SCREEN_W) <= screen) { e.spawned = e.active = true; g.spawnClock = 0; break; }
        }
    for (int i = 0; i < g.enemyCount; i++) {
        Enemy& e = g.enemies[i]; if (!e.active) continue;
        e.flash = clampValue(e.flash - dt, 0, 1);
        if (std::fabs(e.x - g.p.x) > SCREEN_W * 1.5f) continue;
        Rect r = enemyRect(e);
        if (e.frozen > 0) {
            // Frozen solid: no movement, no attacks, no contact damage. Gravity still applies.
            e.frozen = std::max(0.0f, e.frozen - dt);
            if (e.kind != Insect && e.kind != Drone && e.kind != Fish) {
                e.vx = 0; e.vy = clampValue(e.vy + 1100 * dt, -550, 650);
                moveBody(g, e.x, e.y, e.vx, e.vy, r.w, r.h, dt, e.grounded);
            }
            continue;
        }
        e.timer += dt;
        e.dir = g.p.x > e.x ? 1 : -1;
        if (e.kind == Insect) {
            e.x += e.dir * 70 * dt; e.y = e.homeY + std::sin(e.timer * 3) * 42;
        } else if (e.kind == Drone) {
            // Hover above and to the side of the player, firing aimed shots.
            float targetX = g.p.x + 14 - e.dir * 220 - r.w / 2, targetY = clampValue(g.p.y - 150, 120, 420);
            e.x += clampValue(targetX - e.x, -90 * dt, 90 * dt);
            e.y += clampValue(targetY - e.y, -70 * dt, 70 * dt) + std::sin(e.timer * 4) * 0.6f;
            if (e.timer > 2.6f) { fireBolt(g, e, true, false); e.timer = 0; }
        } else if (e.kind == Boss) {
            int phase = bossPhaseOf(e);
            if (phase != g.bossPhase) { g.bossPhase = phase; g.bossAttackSerial++; e.timer = 0; }
            float dx = g.p.x + 14 - (e.x + r.w / 2);
            float cx = e.x + r.w / 2, cy = e.y + 40;
            e.vx = std::fabs(dx) < 150 ? 0.0f : float(e.dir * (30 + 25 * phase));
            if (phase == 1 && e.timer > 2.0f) {
                // Fan of three aimed plasma bolts
                float tx = g.p.x + 14 - cx, ty = g.p.y + 27 - cy, a = std::atan2(ty, tx);
                for (int k = -1; k <= 1; k++) spawnBolt(g, cx, cy, std::cos(a + k * 0.25f) * 280, std::sin(a + k * 0.25f) * 280, 0, 14);
                e.timer = 0; g.bossAttackSerial++;
            } else if (phase == 2) {
                if (e.grounded && e.charge <= 0 && e.timer > 2.4f) { e.vy = -640; e.charge = 1; e.timer = 0; }
                if (e.grounded && e.charge > 0 && e.vy >= 0 && e.timer > 0.2f) {
                    // Landing: shockwaves race along the floor both ways
                    float fy = e.y + r.h - 18;
                    spawnBolt(g, cx, fy, 330, 0, 0, 16); spawnBolt(g, cx, fy, -330, 0, 0, 16);
                    e.charge = 0; g.bossAttackSerial++;
                    g.explosion = .3f; g.explosionX = cx; g.explosionY = e.y + r.h; g.explosionRadius = 120;
                }
                if (e.charge <= 0 && std::fmod(e.timer, 1.6f) < dt) {
                    float tx = g.p.x + 14 - cx, ty = g.p.y + 27 - cy, len = std::max(1.0f, std::sqrt(tx * tx + ty * ty));
                    spawnBolt(g, cx, cy, tx / len * 300, ty / len * 300, 0, 12);
                }
            } else if (phase == 3) {
                if (e.timer > 1.8f) {
                    // Rain of lobbed gel blobs around the hero
                    for (int k = 0; k < 4; k++) {
                        float t = 1.1f, tx = g.p.x + 14 + (k - 1.5f) * 70 - cx, ty = g.p.y + 27 - cy;
                        spawnBolt(g, cx, cy - 30, clampValue(tx / t, -420, 420), clampValue((ty - 0.5f * 700 * t * t) / t, -750, 200), 700, 14);
                    }
                    e.timer = 0; g.bossAttackSerial++;
                }
                e.charge += dt;
                if (e.charge > 7) {
                    int drones = 0;
                    for (int k = 0; k < g.enemyCount; k++) drones += g.enemies[k].active && g.enemies[k].kind == Drone;
                    if (drones < 3) { spawnEnemy(g, Drone, cx - 200, 200); spawnEnemy(g, Drone, cx + 200, 200); g.bossAttackSerial++; }
                    e.charge = 0;
                }
            }
            e.vy = clampValue(e.vy + 1100 * dt, -700, 700);
            moveBody(g, e.x, e.y, e.vx, e.vy, r.w, r.h, dt, e.grounded);
        } else if (e.kind == Fish) {
            e.y = e.homeY - std::fabs(std::sin(e.timer * 1.8f)) * 190;
            if (e.timer > 3.5f) { fireBolt(g, e, false, false); e.timer = 0; }
        } else if (e.kind == Spitter) {
            // Rooted plant: lobs gel blobs at the player when in range.
            e.vx = 0;
            e.vy = clampValue(e.vy + 1100 * dt, -550, 650);
            moveBody(g, e.x, e.y, e.vx, e.vy, r.w, r.h, dt, e.grounded);
            if (e.timer > 3.0f && std::fabs(e.x - g.p.x) < 520) { fireBolt(g, e, false, true); e.timer = 0; }
        } else {
            if (e.kind == Brute) {
                // Slow walk, then a short charge when the player is close.
                if (e.charge > 0) e.charge -= dt;
                if (e.charge <= 0 && e.timer > 3.5f && std::fabs(e.x - g.p.x) < 360) { e.charge = 0.9f; e.timer = 0; }
                if (e.grounded || e.vx == 0) e.vx = float(e.dir * (e.charge > 0 ? 230 : 42));
            } else {
                bool knocked = !e.grounded && std::fabs(e.vx) > 100 && e.kind != Leopard;
                if (!knocked) e.vx = e.kind == Shooter ? 0 : float(e.dir * (e.kind == Leopard ? 145 : (e.kind == Crawler ? 55 : 80)));
            }
            if ((e.kind == Jumper || e.kind == Leopard) && e.grounded && e.timer > 1.1f) { e.vy = -350; e.timer = 0; }
            if (e.kind == Shooter && e.timer > 2.2f) { fireBolt(g, e, false, false); e.timer = 0; }
            if (e.kind == Warrior && std::fabs(e.x - g.p.x) < 65) e.vx = 0;
            // Patrol at ledges; jumpers can cross short gaps while airborne.
            int ahead = int((e.x + (e.dir > 0 ? r.w + 6 : -6)) / TILE), below = int((e.y + r.h + 6) / TILE);
            if (e.grounded && !solidAt(g, ahead, below)) e.vx = 0;
            e.vy = clampValue(e.vy + 1100 * dt, -550, 650);
            moveBody(g, e.x, e.y, e.vx, e.vy, r.w, r.h, dt, e.grounded);
            if (e.y > 720) { e.x = e.homeX; e.y = e.homeY; e.vy = 0; }
        }
        if (overlaps(playerRect(g.p), enemyRect(e))) damagePlayer(g, ENEMIES[e.kind].contactDamage);
    }
}

static void updateProjectiles(Game& g, float dt) {
    for (auto& b : g.bullets) {
        if (!b.active) continue;
        // Substeps ensure a fast bullet cannot skip a narrow enemy.
        int steps = 1 + int((std::fabs(b.vx) + std::fabs(b.vy)) * dt / 8);
        for (int n = 0; n < steps && b.active; n++) {
            b.x += b.vx * dt / steps;
            b.y += b.vy * dt / steps;
            if (blocked(g, {b.x, b.y, 9, 5})) { b.active = false; g.impactX = b.x; g.impactY = b.y; g.bulletImpactSerial++; }
            for (int i = 0; i < g.enemyCount && b.active; i++)
                if (g.enemies[i].active && overlaps({b.x, b.y, 9, 5}, enemyRect(g.enemies[i]))) {
                    hitEnemy(g, i, b.damage); b.active = false;
                    g.impactX = b.x; g.impactY = b.y; g.bulletImpactSerial++;
                }
        }
        b.life -= dt; if (b.life <= 0) b.active = false;
    }
    Projectile& gr = g.grenade;
    if (gr.active) {
        const HeroDef& h = heroOf(g.p);
        gr.life -= dt; gr.vy += gr.gravity * dt;
        bool floor = false;
        float vx0 = gr.vx, vy0 = gr.vy;
        moveBody(g, gr.x, gr.y, gr.vx, gr.vy, 12, 12, dt, floor);
        bool hitWall = (vx0 != 0 && gr.vx == 0) || (vy0 != 0 && gr.vy == 0);
        bool hitEnemyBody = false;
        if (h.bombOnContact)
            for (int i = 0; i < g.enemyCount; i++)
                if (g.enemies[i].active && overlaps({gr.x, gr.y, 12, 12}, enemyRect(g.enemies[i]))) hitEnemyBody = true;
        if (h.bombOnContact && (hitWall || hitEnemyBody || gr.life <= 0)) {
            explode(g, gr.x + 6, gr.y + 6, gr.damage, h.bombRadius, h.bombFreeze);
        } else {
            if (floor) { gr.vy = -100; gr.vx *= .7f; }
            if (gr.life <= 0) explode(g, gr.x + 6, gr.y + 6, gr.damage, h.bombRadius, h.bombFreeze);
        }
    }
    for (auto& bolt : g.bolts)
        if (bolt.active) {
            bolt.x += bolt.vx * dt; bolt.y += bolt.vy * dt; bolt.vy += bolt.gravity * dt; bolt.life -= dt;
            if (blocked(g, {bolt.x, bolt.y, 12, 8}) || bolt.life <= 0 || bolt.y > SCREEN_H + 40) bolt.active = false;
            if (bolt.active && overlaps({bolt.x, bolt.y, 12, 8}, playerRect(g.p))) { damagePlayer(g, bolt.damage); bolt.active = false; }
        }
}

void updateGame(Game& g, const Input& in, float dt) {
    if (g.mode != Playing) return;
    dt = clampValue(dt, 0, .025f); g.elapsed += dt; g.healthClock += dt;
    float* timers[] = {&g.p.hurt, &g.p.attackTime, &g.p.cooldown, &g.p.shield, &g.p.boost, &g.p.slow, &g.explosion, &g.p.specialTimer};
    for (float* t : timers) *t = clampValue(*t - dt, 0, 10000);
    for (int i = 0; i < g.vineCount; i++) {
        g.vines[i].angle = std::sin(g.elapsed * 1.7f + i) * .65f;
        g.vines[i].regrow = clampValue(g.vines[i].regrow - dt, 0, 10);
    }
    updatePlayer(g, in, dt);
    if (g.mode != Playing) return;
    float worldDt = dt * (g.p.slow > 0 ? .5f : 1);
    updateEnemies(g, worldDt); updateProjectiles(g, worldDt);
    Rect body = playerRect(g.p);
    Rect feet = {g.p.x, g.p.y + body.h, 28, 3};
    // Lava and laser grids
    {
        int c0 = int(body.x / TILE), c1 = int((body.x + body.w - 1) / TILE);
        int r0 = std::max(0, int(body.y / TILE)), r1 = std::min(ROWS - 1, int((body.y + body.h - 1) / TILE));
        bool lava = false, laser = false;
        for (int r = r0; r <= r1; r++)
            for (int c = c0; c <= c1; c++) {
                if (c < 0 || c >= COLS) continue;
                if (g.tiles[r][c] == 'H') lava = true;
                if (g.tiles[r][c] == 'Z' && laserOn(g, c)) laser = true;
            }
        if (lava && g.p.y + body.h > 15 * TILE + 8) { g.lavaSerial++; g.p.hurt = 0; g.p.shield = 0; loseLife(g); if (g.mode != Playing) return; }
        if (laser) damagePlayer(g, 20);
    }
    if (g.bossDefeated > 0) {
        g.bossDefeated += dt;
        if (g.bossDefeated > 2.8f) { completeLevel(g); return; }
    }
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < g.screens * 24; x++) {
            float& timer = g.crumble[y][x]; char& tile = g.tiles[y][x];
            Rect cell = {float(x * TILE), float(y * TILE), 40, 40};
            if (tile == 'B') {
                if (overlaps(feet, cell)) timer += dt;
                else if (timer > 0) timer += dt;
                if (timer > CRUMBLE_DELAY) { tile = 'b'; timer = CRUMBLE_REGROW; }
            } else if (tile == 'b') {
                // A dropped girder returns once its timer runs out and the hero is clear of it.
                timer -= dt;
                if (timer <= 0 && !overlaps(body, cell)) { tile = 'B'; timer = 0; }
            }
            if (tile == 'V' && timer < 0) { timer += dt; if (timer > 0) timer = 0; }
        }
    if (g.healthClock >= 25) {
        g.healthClock -= 25; g.healthSerial++;
        // Choose an exposed surface on the player's current screen; never above a pit.
        for (int attempt = 0; attempt < 12; attempt++) {
            int c = currentScreen(g) * 24 + 2 + randomNumber(g) % 20;
            int row = -1;
            for (int r = 3; r < 15; r++) if (solidAt(g, c, r) && !solidAt(g, c, r - 1)) { row = r; break; }
            if (row < 0) continue;
            addPickup(g, float(c * TILE + 5), float(row * TILE - 30), Health, 6);
            break;
        }
    }
    for (auto& p : g.pickups)
        if (p.active) {
            p.life -= dt; if (p.life <= 0) p.active = false;
            if (p.active && overlaps(playerRect(g.p), {p.x, p.y, 28, 28})) { collectPickup(g, p.kind); p.active = false; }
        }
    // The final stage ends when the boss falls, not at the edge.
    if (g.level != STAGE_COUNT - 1 && g.p.x >= g.screens * SCREEN_W - 70) completeLevel(g);
}
