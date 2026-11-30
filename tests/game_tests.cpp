// Headless gameplay tests. Build and run with: cmake --build build --target game_tests
#include "../src/game.h"
#include <cstdio>
#include <cstdlib>
#include <string>

static int failures = 0, checks = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { failures++; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static void run(Game& g, const Input& in, int frames, float dt = .016f) {
    for (int i = 0; i < frames; i++) updateGame(g, in, dt);
}

static void testEnemyTotals() {
    Game g; newGame(g, 42);
    const int expected[STAGE_COUNT][ENEMY_KINDS] = {
        {4, 5, 6, 0, 0, 0, 0, 2, 2, 0, 0}, {0, 0, 0, 10, 4, 8, 0, 2, 4, 0, 0}, {0, 5, 7, 10, 0, 8, 10, 2, 2, 5, 0},
        {0, 5, 4, 4, 5, 0, 0, 2, 6, 0, 0}, {6, 5, 0, 4, 4, 0, 0, 3, 5, 0, 0}, {8, 0, 6, 0, 0, 0, 0, 4, 3, 4, 0},
        {4, 0, 0, 0, 6, 0, 0, 3, 6, 0, 1}};
    for (int level = 0; level < STAGE_COUNT; level++) {
        loadLevel(g, level); int counts[ENEMY_KINDS] = {};
        for (int i = 0; i < g.enemyCount; i++) counts[g.enemies[i].kind]++;
        for (int k = 0; k < ENEMY_KINDS; k++) CHECK(counts[k] == expected[level][k]);
        for (int i = 0; i < g.enemyCount; i++) CHECK(g.enemies[i].hp == ENEMIES[g.enemies[i].kind].hp);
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
    CHECK(activeBullets(g) == 1 && g.bullets[0].vx > 0 && g.bullets[0].vy < 0 && g.p.ammo == 9);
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
    for (unsigned seed = 1; seed < 30; seed++)
      for (int level = 0; level < STAGE_COUNT; level++) {
        Game g; newGame(g, seed); loadLevel(g, level);
        for (int i = 0; i < g.enemyCount; i++) {
            const Enemy& e = g.enemies[i];
            int c = int((e.x + enemyRect(e).w / 2) / TILE);
            if (e.kind == Fish) CHECK(isWaterColumn(g, c));
            else if (e.kind != Insect && e.kind != Drone) CHECK(solidAt(g, c, 14));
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
    for (int level = 0; level < STAGE_COUNT - 1; level++) {
        loadLevel(g, level); g.mode = Playing;
        g.p.x = float(g.screens * SCREEN_W - 80); g.p.y = 480; g.p.hurt = 50;
        Input right; right.right = true;
        run(g, right, 60);
        CHECK(g.mode == StageClear);
    }
    // The final stage does not end at the edge while the boss lives.
    loadLevel(g, STAGE_COUNT - 1); g.mode = Playing;
    g.p.x = float(g.screens * SCREEN_W - 80); g.p.y = 480; g.p.hurt = 50;
    Input right; right.right = true;
    run(g, right, 60);
    CHECK(g.mode == Playing);
    CHECK(std::string(levelName(STAGE_COUNT - 1)) == "THE SYNDICATE LAB");
}


static void clearEnemies(Game& g) {
    for (int i = 0; i < g.enemyCount; i++) { g.enemies[i].spawned = true; g.enemies[i].active = false; }
}
static Enemy& placeEnemy(Game& g, int idx, int kind, float x) {
    Enemy& e = g.enemies[idx];
    e = Enemy(); e.kind = kind; e.hp = ENEMIES[kind].hp; e.active = e.spawned = true;
    e.x = x; e.y = 560 - ENEMIES[kind].h; e.homeX = x; e.homeY = e.y;
    return e;
}

static void testVariableEnemyHealth() {
    // The laser whip (30) drops a hornet (20) in one strike but a crawler (40) needs two.
    Game g; newGame(g, 11); clearEnemies(g);
    Enemy& crawler = placeEnemy(g, 0, Crawler, 140);
    Enemy& hornet = placeEnemy(g, 1, Insect, 150);
    hornet.y = 520; hornet.homeY = 520;
    g.p.x = 100; g.p.y = 506; g.p.weapon = 1; g.p.facing = 1; g.p.hurt = 50;
    Input swing; swing.attack = true;
    updateGame(g, swing, .016f);
    CHECK(!hornet.active);
    CHECK(crawler.active && crawler.hp == 10);
    run(g, Input(), 25);
    updateGame(g, swing, .016f);
    CHECK(!crawler.active);
    // Brutes soak far more than anything else.
    int hpMax = 0;
    for (int k = 0; k < Boss; k++) if (ENEMIES[k].hp > hpMax) hpMax = ENEMIES[k].hp;  // regular enemies
    CHECK(ENEMIES[Brute].hp == hpMax && ENEMIES[Warrior].hp > ENEMIES[Crawler].hp);
}

static void testHeroStats() {
    Game g;
    newGame(g, 1, Kira);
    CHECK(g.p.hero == Kira && g.p.hp == 80 && g.p.ammo == HEROES[Kira].gunAmmo && g.p.grenades == HEROES[Kira].bombCount);
    loadLevel(g, 1);
    CHECK(g.p.hero == Kira && g.p.ammo == HEROES[Kira].gunAmmo);
    newGame(g, 1, Marcus);
    CHECK(g.p.hp == 160);
    g.p.hurt = 0; damagePlayer(g, 20);
    CHECK(g.p.hp == 160 - 14); // 30% armour
    // Speed differs: run right for half a second from the same spot.
    float dist[HERO_COUNT];
    for (int h = 0; h < HERO_COUNT; h++) {
        newGame(g, 2, h); clearEnemies(g); g.p.x = 60; g.p.y = 506; g.p.hurt = 50;
        Input right; right.right = true; run(g, right, 30);
        dist[h] = g.p.x - 60;
    }
    CHECK(dist[Kira] > dist[Quinn] && dist[Quinn] > dist[Marcus]);
}

static void testKiraWeapons() {
    Game g; newGame(g, 3, Kira); clearEnemies(g);
    g.p.x = 100; g.p.y = 506; g.p.hurt = 50;
    // Innate double jump without the pickup.
    Input jump; jump.jump = true;
    updateGame(g, jump, .016f); run(g, Input(), 6); updateGame(g, jump, .016f);
    CHECK(g.p.jumps == 2);
    // SMGs keep several bullets in the air.
    newGame(g, 3, Kira); clearEnemies(g);
    g.p.x = 100; g.p.y = 506; g.p.weapon = 2; g.p.hurt = 50;
    Input fire; fire.attack = true; fire.aiming = true; fire.aimX = 900; fire.aimY = 530;
    run(g, fire, 20);
    CHECK(activeBullets(g) >= 2 && g.p.ammo < HEROES[Kira].gunAmmo - 2);
    // Cryo grenade freezes what it doesn't kill.
    newGame(g, 3, Kira); clearEnemies(g);
    Enemy& w = placeEnemy(g, 0, Warrior, 300);
    g.p.x = 100; g.p.y = 506; g.p.weapon = 3; g.p.hurt = 50;
    Input lob; lob.attack = true; lob.aiming = true; lob.aimX = 310; lob.aimY = 420;
    updateGame(g, lob, .016f);
    lob.attack = false;
    for (int i = 0; i < 120 && g.grenade.active; i++) updateGame(g, lob, .016f);
    CHECK(w.active && w.frozen > 0 && w.hp == ENEMIES[Warrior].hp - HEROES[Kira].bombDamage);
    float fx = w.x; run(g, Input(), 30);
    CHECK(w.x == fx);
}

static void testMarcusWeapons() {
    Game g; newGame(g, 4, Marcus); clearEnemies(g);
    g.p.x = 100; g.p.y = 506; g.p.weapon = 2; g.p.hurt = 50;
    Input fire; fire.attack = true; fire.aiming = true; fire.aimX = 600; fire.aimY = 528;
    updateGame(g, fire, .016f);
    CHECK(activeBullets(g) == 5 && g.p.ammo == HEROES[Marcus].gunAmmo - 1);
    // Shotgun pellets die out at short range.
    run(g, Input(), 40);
    CHECK(activeBullets(g) == 0);
    // Rockets explode on contact.
    newGame(g, 4, Marcus); clearEnemies(g);
    Enemy& b = placeEnemy(g, 0, Brute, 420);
    g.p.x = 100; g.p.y = 506; g.p.weapon = 3; g.p.hurt = 50;
    Input rocket; rocket.attack = true; rocket.aiming = true; rocket.aimX = 440; rocket.aimY = 528;
    updateGame(g, rocket, .016f);
    rocket.attack = false;
    for (int i = 0; i < 60 && g.grenade.active; i++) updateGame(g, rocket, .016f);
    CHECK(!g.grenade.active && b.hp == ENEMIES[Brute].hp - HEROES[Marcus].bombDamage);
}

static void testSpecials() {
    Game g; Input q; q.special = true;
    newGame(g, 5, Quinn); clearEnemies(g); g.p.x = 100; g.p.y = 506;
    updateGame(g, q, .016f);
    CHECK(g.p.slow > 3 && g.p.specialTimer > 14);
    updateGame(g, Input(), .016f); updateGame(g, q, .016f);
    CHECK(g.specialSerial == 1); // still on cooldown
    newGame(g, 5, Kira); clearEnemies(g);
    Enemy& e = placeEnemy(g, 0, Crawler, 200);
    g.p.x = 100; g.p.y = 506; g.p.facing = 1; g.p.hurt = 0;
    updateGame(g, q, .016f);
    run(g, Input(), 14);
    CHECK(g.p.x > 220 && e.hp == ENEMIES[Crawler].hp - 25 && g.p.hp == HEROES[Kira].maxHp);
    newGame(g, 5, Marcus); clearEnemies(g);
    Enemy& a = placeEnemy(g, 0, Leopard, 200);
    Enemy& far = placeEnemy(g, 1, Leopard, 700);
    g.p.x = 100; g.p.y = 506; g.p.hurt = 50;
    run(g, Input(), 3);
    updateGame(g, q, .016f);
    CHECK(a.hp == ENEMIES[Leopard].hp - 40 && far.hp == ENEMIES[Leopard].hp);
}

static void testNewEnemies() {
    // Drones fire aimed shots that travel toward the hero.
    Game g; newGame(g, 6); clearEnemies(g);
    Enemy& d = placeEnemy(g, 0, Drone, 400);
    d.y = 300; d.homeY = 300; d.timer = 2.59f;
    g.p.x = 100; g.p.y = 506; g.p.hurt = 50;
    run(g, Input(), 3);
    bool aimed = false;
    for (auto& b : g.bolts) if (b.active && b.vy > 0 && b.vx < 0) aimed = true;
    CHECK(aimed);
    // Spitters lob arcing blobs.
    newGame(g, 6); clearEnemies(g);
    Enemy& sp = placeEnemy(g, 0, Spitter, 400);
    sp.timer = 2.99f;
    g.p.x = 100; g.p.y = 506; g.p.hurt = 50;
    run(g, Input(), 3);
    bool lobbed = false;
    for (auto& b : g.bolts) if (b.active && b.gravity > 0 && b.vy < 0) lobbed = true;
    CHECK(lobbed);
    // Brutes charge when the hero is near.
    newGame(g, 6); clearEnemies(g);
    Enemy& br = placeEnemy(g, 0, Brute, 400);
    br.timer = 3.6f;
    g.p.x = 200; g.p.y = 506; g.p.hurt = 50;
    run(g, Input(), 10);
    CHECK(br.charge > 0 && br.x < 400 - 20);
}


static void testStageHazards() {
    // Ice: hero keeps sliding after letting go.
    Game g; newGame(g, 12); loadLevel(g, 4); g.mode = Playing; clearEnemies(g);
    g.p.x = 5 * TILE; g.p.y = 506; g.p.hurt = 50;
    run(g, Input(), 5);
    Input right; right.right = true;
    run(g, right, 40);
    float vRun = g.p.vx;
    run(g, Input(), 3);
    CHECK(vRun > 0 && g.p.vx > 0);  // still moving with no input
    // Conveyor: standing still on a belt carries the hero.
    newGame(g, 12); loadLevel(g, 6); g.mode = Playing; clearEnemies(g);
    g.p.x = 5 * TILE; g.p.y = 506; g.p.hurt = 50;
    run(g, Input(), 5);
    float x0 = g.p.x; run(g, Input(), 20);
    CHECK(g.p.x > x0 + 20);
    // Laser grid hurts while it is on.
    newGame(g, 12); loadLevel(g, 6); g.mode = Playing; clearEnemies(g);
    int col = 16;
    while (!laserOn(g, col)) run(g, Input(), 1);
    g.p.x = col * TILE + 6; g.p.y = 506; g.p.hurt = 0; int hp = g.p.hp;
    updateGame(g, Input(), .016f);
    CHECK(g.p.hp < hp);
    // Lava costs a life.
    newGame(g, 12); loadLevel(g, 5); g.mode = Playing; clearEnemies(g);
    int lives = g.p.lives;
    g.tiles[14][24 + 10] = '.';   // break the bridge
    g.p.x = (24 + 10) * TILE + 6; g.p.y = 15 * TILE; g.p.hurt = 50;
    run(g, Input(), 20);
    CHECK(g.p.lives == lives - 1 && g.lavaSerial > 0);
}

static void testBoss() {
    Game g; newGame(g, 21); loadLevel(g, STAGE_COUNT - 1); g.mode = Playing;
    CHECK(g.bossIndex >= 0 && g.enemies[g.bossIndex].kind == Boss);
    Enemy& b = g.enemies[g.bossIndex];
    CHECK(int(b.homeX / SCREEN_W) == g.screens - 1);
    for (int i = 0; i < g.enemyCount; i++) if (i != g.bossIndex) { g.enemies[i].spawned = true; g.enemies[i].active = false; }
    // Walk into the arena: the boss wakes and attacks.
    g.p.x = float((g.screens - 1) * SCREEN_W + 120); g.p.y = 506; g.p.hurt = 1000;
    run(g, Input(), 200);
    CHECK(b.active && g.bossPhase == 1 && g.bossAttackSerial > 0);
    // Damage moves it through its phases.
    b.hp = ENEMIES[Boss].hp / 2; run(g, Input(), 2);
    CHECK(g.bossPhase == 2);
    b.hp = ENEMIES[Boss].hp / 4; run(g, Input(), 2);
    CHECK(g.bossPhase == 3);
    run(g, Input(), 500);
    int drones = 0;
    for (int i = 0; i < g.enemyCount; i++) drones += g.enemies[i].active && g.enemies[i].kind == Drone;
    CHECK(drones > 0);
    // Defeating it wins the game after a short pause.
    int score = g.score;
    hitEnemy(g, g.bossIndex, 99999);
    CHECK(!b.active && g.bossDefeated > 0 && g.score >= score + ENEMIES[Boss].points);
    run(g, Input(), 200);
    CHECK(g.mode == Victory);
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
    testVariableEnemyHealth();
    testHeroStats();
    testKiraWeapons();
    testMarcusWeapons();
    testSpecials();
    testNewEnemies();
    testStageHazards();
    testBoss();
    if (failures) { std::printf("%d of %d checks failed\n", failures, checks); return 1; }
    std::printf("PASS %d checks: totals, persistence, scoring, pickups, lives, aiming, ladders, whip, spawns, crumble, jumps, exits, enemy health, heroes, specials, new enemies, 7 stages, hazards, boss\n", checks);
    return 0;
}
