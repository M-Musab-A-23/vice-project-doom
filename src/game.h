#pragma once

// Gameplay simulation. It is independent of any rendering library.
// Coordinates are world pixels with Y pointing down. One tile is 40 pixels.
// The 3D renderer maps these to world units (1 unit = 1 tile, Y up).
const int SCREEN_W = 960, SCREEN_H = 640, TILE = 40;
const int ROWS = 16, COLS = 144, MAX_ENEMIES = 48;
const int MAX_BOLTS = 32, MAX_PICKUPS = 24, MAX_VINES = 12;

enum EnemyKind { Crawler, Jumper, Insect, Leopard, Shooter, Warrior, Fish };
enum PickupKind { Health, Ammo, DamageBoost, SlowTime, DoubleJump };
enum Mode { Title, Playing, Paused, StageClear, GameOver, Victory, Help, Story };

struct Rect { float x, y, w, h; };

struct Input {
    bool left = false, right = false, up = false, down = false;
    bool jump = false, attack = false, grab = false;
    int weapon = 0;
    bool aiming = false;
    float aimX = 0, aimY = 0; // world coordinates supplied by the input layer
};

struct Player {
    float x = 80, y = 480, vx = 0, vy = 0, hurt = 0, attackTime = 0, cooldown = 0;
    float shield = 0, boost = 0, slow = 0, energy = 0;
    float coyote = 0, jumpBuffer = 0;
    int hp = 100, reserve = 0, lives = 3, weapon = 1, ammo = 10, grenades = 3;
    int facing = 1, jumps = 0, vine = -1;
    bool grounded = false, crouch = false, climbing = false, doubleJump = false;
};

struct Enemy {
    float x = 0, y = 0, homeX = 0, homeY = 0, vx = 0, vy = 0, timer = 0, flash = 0;
    int kind = 0, hp = 10, dir = -1, lastSwing = -1;
    bool active = false, spawned = false, grounded = false;
};

struct Projectile {
    float x = 0, y = 0, vx = 0, vy = 0, life = 0;
    int damage = 0;
    bool active = false;
};

struct Pickup { float x = 0, y = 0, life = 0; int kind = 0; bool active = false; };
struct Vine { float x = 0, y = 0, length = 220, angle = 0, regrow = 0; };

struct Game {
    Player p;
    Enemy enemies[MAX_ENEMIES];
    Projectile bullet, grenade, bolts[MAX_BOLTS];
    Pickup pickups[MAX_PICKUPS];
    Vine vines[MAX_VINES];
    char tiles[ROWS][COLS];
    float crumble[ROWS][COLS];
    int level = 0, screens = 4, enemyCount = 0, kills = 0, score = 0, deaths = 0, mode = Title;
    int vineCount = 0, healthSerial = 0, shotSerial = 0, hitSerial = 0, pickupSerial = 0;
    int swingSerial = 0, jumpSerial = 0, boltSerial = 0, explodeSerial = 0, lastPickupKind = 0;
    unsigned seed = 1;
    float elapsed = 0, healthClock = 0, spawnClock = 0, explosion = 0, explosionX = 0, explosionY = 0;
    bool lastJump = false, lastAttack = false, lastGrab = false;
};

const float CRUMBLE_DELAY = 0.65f;   // seconds standing on a crumbling girder before it drops
const float CRUMBLE_REGROW = 6.0f;   // seconds before a dropped girder returns
const float COYOTE_TIME = 0.10f;
const float JUMP_BUFFER = 0.12f;

float clampValue(float value, float low, float high);
bool overlaps(Rect a, Rect b);
Rect playerRect(const Player& p);
Rect enemyRect(const Enemy& e);
unsigned randomNumber(Game& g);
void newGame(Game& g, unsigned seed);
void loadLevel(Game& g, int level);
void updateGame(Game& g, const Input& in, float dt);
void damagePlayer(Game& g, int damage);
void hitEnemy(Game& g, int index, int damage);
void collectPickup(Game& g, int kind);
void completeLevel(Game& g);
bool solidAt(const Game& g, int col, int row);
bool isWaterColumn(const Game& g, int col);
int currentScreen(const Game& g);
const char* levelName(int level);
