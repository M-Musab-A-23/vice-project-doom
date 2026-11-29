// Headless gameplay tests. Build and run with: cmake --build build --target game_tests
#include "../src/game.h"
#include <cstdio>
#include <cstdlib>

static int failures = 0, checks = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { failures++; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static void run(Game& g, const Input& in, int frames, float dt = .016f) {
    for (int i = 0; i < frames; i++) updateGame(g, in, dt);
}

static void testEnemyTotals() {
    Game g; newGame(g, 42);
    const int expected[3][7] = {{4, 5, 6, 0, 0, 0, 0}, {0, 0, 0, 10, 4, 8, 0}, {0, 5, 7, 10, 0, 8, 10}};
    for (int level = 0; level < 3; level++) {
        loadLevel(g, level); int counts[7] = {};
        for (int i = 0; i < g.enemyCount; i++) counts[g.enemies[i].kind]++;
        for (int k = 0; k < 7; k++) CHECK(counts[k] == expected[level][k]);
        CHECK(g.p.ammo == 10 && g.p.grenades == 3);
    }
}

static void testPersistenceAndScoring() {
    Game g; newGame(g, 23); g.p.x = SCREEN_W - 2;
    int count = g.enemyCount; Input right; right.right = true; updateGame(g, right, .025f);
    CHECK(currentScreen(g) == 1 && g.enemyCount == count);
    g.enemies[0].active = true; g.enemies[0].spawned = true; g.enemies[0].hp = 10;
    hitEnemy(g, 0, 40); CHECK(!g.enemies[0].active);
    Input left; left.left = true;
    g.p.x = SCREEN_W + 2; updateGame(g, left, .025f);
    CHECK(!g.enemies[0].active);
    int score = g.score; completeLevel(g); CHECK(g.mode == StageClear && g.score >= score + 1000);
}

static void testPickupsAndLives() {
    Game g; newGame(g, 7);
    loadLevel(g, 1); g.mode = Playing; g.p.hp = 50; collectPickup(g, Health); CHECK(g.p.hp == 150 && g.p.shield == 4);
    collectPickup(g, SlowTime); CHECK(g.p.slow == 7);
    g.p.hp = 1; g.p.hurt = 0; int lives = g.p.lives; damagePlayer(g, 100); CHECK(g.p.lives == lives - 1);
    g.mode = Playing; g.p.lives = 1; g.p.hurt = 0; damagePlayer(g, 999); CHECK(g.mode == GameOver);
}

static void testAimedShots() {
    Game g; newGame(g, 41); g.p.x = 100; g.p.y = 450; g.p.weapon = 2;
    Input aim; aim.attack = true; aim.aiming = true; aim.aimX = 400; aim.aimY = 380;
    updateGame(g, aim, .016f);
    CHECK(g.bullet.active && g.bullet.vx > 0 && g.bullet.vy < 0 && g.p.ammo == 9);
    run(g, aim, 5); // a second shot cannot consume ammo while the first bullet flies
    CHECK(g.p.ammo == 9);
    newGame(g, 42); g.p.x = 100; g.p.y = 506; g.p.weapon = 2;
    for (int i = 0; i < g.enemyCount; i++) g.enemies[i].spawned = true;
    g.enemies[0].active = true; g.enemies[0].kind = Shooter; g.enemies[0].x = 400; g.enemies[0].y = 520; g.enemies[0].hp = 10;
    aim.aimX = 405; aim.aimY = 528; updateGame(g, aim, .016f); aim.attack = false;
    run(g, aim, 30);
    CHECK(!g.enemies[0].active);
}

static void testLadders() {
    Game g; Input climb; climb.up = true;
    newGame(g, 100); g.p.x = 6 * TILE + 6; g.p.y = 506;
    run(g, climb, 90); CHECK(g.p.y < 400); // reached the y=440 upper deck
    newGame(g, 101); g.p.x = 5 * TILE - 3; g.p.y = 506;
    run(g, climb, 90); CHECK(g.p.y < 400); // W catches the ladder from its left side
    // From the deck, Down climbs back to the ground.
    Input down; down.down = true;
    run(g, Input(), 10);
    float top = g.p.y;
    run(g, down, 120);
    CHECK(g.p.y > top + 60);
}

static void testWhipHitsOncePerSwing() {
    Game g; newGame(g, 5);
    for (int i = 0; i < g.enemyCount; i++) { g.enemies[i].spawned = true; g.enemies[i].active = false; }
    Enemy& e = g.enemies[0];
    e.active = true; e.kind = Warrior; e.hp = 90; e.x = 140; e.y = 520; e.homeX = 140; e.homeY = 520;
    g.p.x = 100; g.p.y = 506; g.p.weapon = 1; g.p.facing = 1; g.p.hurt = 5;
    Input swing; swing.attack = true;
    updateGame(g, swing, .016f);
    Input idle;
    run(g, idle, 14); // longer than the swing; one swing must deal exactly 30
    CHECK(e.hp == 60);
}

static void testSpawnPlacement() {
    for (unsigned seed = 1; seed < 30; seed++) {
        Game g; newGame(g, seed); loadLevel(g, 2);
        for (int i = 0; i < g.enemyCount; i++) {
            const Enemy& e = g.enemies[i];
            int c = int((e.x + enemyRect(e).w / 2) / TILE);
            if (e.kind == Fish) CHECK(isWaterColumn(g, c));
            else if (e.kind != Insect) CHECK(solidAt(g, c, 14));
        }
    }
}

static void testCrumbleRegrows() {
    Game g; newGame(g, 9);
    int r = 11, c = 11;
    CHECK(g.tiles[r][c] == 'B');
    g.p.x = c * TILE + 6; g.p.y = r * TILE - 54; g.p.vy = 0; g.p.hurt = 50;
    run(g, Input(), 60);
    CHECK(g.tiles[r][c] == 'b' || g.tiles[r][c - 1] == 'b');
    g.p.x = 60; g.p.y = 506;
    run(g, Input(), int((CRUMBLE_REGROW + 1) / .016f));
    for (int x = 10; x <= 13; x++) CHECK(g.tiles[r][x] == 'B');
}

static void testNoFreeAirJump() {
    Game g; newGame(g, 3); g.p.doubleJump = true; g.p.hurt = 50;
    // Walk off the left edge of the upper deck (cols 5-10, row 11)
    g.p.x = 5 * TILE + 2; g.p.y = 11 * TILE - 54; g.p.grounded = true;
    for (int r = 11; r < 14; r++) g.tiles[r][6] = '.'; // remove the ladder for this check
    g.tiles[11][6] = '#';
    Input left; left.left = true;
    run(g, left, 20);
    CHECK(!g.p.grounded);
    Input jump; jump.jump = true;
    updateGame(g, jump, .016f);
    run(g, Input(), 2);
    updateGame(g, jump, .016f);
    CHECK(g.p.jumps == 2);
    int before = g.jumpSerial;
    run(g, Input(), 2);
    updateGame(g, jump, .016f);
    CHECK(g.jumpSerial == before); // no third jump
}

static void testFullLevelExit() {
    Game g; newGame(g, 77);
    for (int level = 0; level < 3; level++) {
        loadLevel(g, level); g.mode = Playing;
        g.p.x = float(g.screens * SCREEN_W - 80); g.p.y = 480; g.p.hurt = 50;
        Input right; right.right = true;
        run(g, right, 60);
        CHECK(g.mode == (level == 2 ? Victory : StageClear));
    }
}

int main() {
    testEnemyTotals();
    testPersistenceAndScoring();
    testPickupsAndLives();
    testAimedShots();
    testLadders();
    testWhipHitsOncePerSwing();
    testSpawnPlacement();
    testCrumbleRegrows();
    testNoFreeAirJump();
    testFullLevelExit();
    if (failures) { std::printf("%d of %d checks failed\n", failures, checks); return 1; }
    std::printf("PASS %d checks: totals, persistence, scoring, pickups, lives, aiming, ladders, whip, spawns, crumble, jumps, exits\n", checks);
    return 0;
}
