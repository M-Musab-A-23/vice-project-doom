#pragma once
// Character backstories shown in the in-game CHARACTERS gallery and hero select.
#include "game.h"

struct HeroLore {
    const char* bio;
    const char* passive;
    const char* specialText;
    int power, agility, toughness;   // 1..5 for the gallery stat bars
};

struct EnemyLore {
    const char* bio;
    const char* behaviour;
    const char* habitat;
    int threat;                      // 1..5
};

static const HeroLore HERO_LORE[HERO_COUNT] = {
    {"A former special-operations agent who walked away from the job and swore never to come back. "
     "When the Gel surfaced in downtown Vice, Quinn was the only one who recognised the shipping codes "
     "on the leaking crates. Calm, precise and stubborn, Quinn fights with a laser whip that can cut "
     "through steel cable and a Magnum built for one perfect shot at a time.",
     "Balanced in every way. The Magnum hits hard, but only one round can be in the air.",
     "CHRONO BURST: overclocks Quinn's neural implant, slowing every enemy and projectile for 3.5 seconds.",
     4, 3, 3},
    {"Kira grew up running deliveries across the rooftops of Vice's Neon District, where nobody moves faster. "
     "Her younger brother vanished in the first outbreak, and she has been tracking the Gel couriers ever since. "
     "She travels light: twin plasma blades strapped to her forearms, two compact SMGs and a pouch of cryo "
     "grenades stolen from a syndicate lab.",
     "Fastest hero with a built-in double jump, but only 80 HP. SMGs keep up to four rounds in flight.",
     "PHASE DASH: a blinding burst forward that passes straight through enemies, cutting each one it touches. "
     "Kira can't be hurt while dashing.",
     3, 5, 2},
    {"Twenty years a crane operator at Ricardo Port and ten before that in heavy infantry, Marcus 'Anvil' Brody "
     "watched the Gel being loaded onto ships under his own cranes. He tried to report it, and someone tried to "
     "bury him under a container. Now he carries a shock hammer, a scatter shotgun and a rocket launcher, and he "
     "is done asking politely.",
     "160 HP and heavy armour that shrugs off 30% of all damage, but slower and with a lower jump. "
     "Hammer blows knock enemies back.",
     "SEISMIC SLAM: smashes the ground, sending a shockwave that damages and launches every grounded enemy nearby.",
     5, 1, 5},
};

static const EnemyLore ENEMY_LORE[ENEMY_KINDS] = {
    {"Construction-site scavengers that crawled through the first Gel spill. The ooze fused rebar and glass "
     "into their shells, and now they hunt in the dark between the girders.",
     "Slow but armoured. Two whip strikes to bring one down. Sometimes drops ammo or a Magnum overcharge.",
     "Construction Site, Frozen Dam, Volcanic Mine, Syndicate Lab", 1},
    {"Maintenance robots whose spring-loaded legs were rewired by the Gel. They bounce at anything that moves "
     "and never get tired.",
     "Leaps toward you every second or so. Fragile: one solid hit usually finishes it.",
     "Construction Site, Jungle, Neon District, Frozen Dam", 2},
    {"Ordinary hornets that drank from the Gel and swelled to the size of a dog. Their wings hum at a pitch "
     "that sets teeth on edge.",
     "Weaves through the air in waves. Dies to a single strike, but swarms quickly.",
     "Construction Site, Jungle, Neon District, Volcanic Mine", 1},
    {"Smuggled into Vice as exotic cargo and dosed with Gel to make them vicious. They escaped the shipping "
     "containers and now prowl the docks and the jungle trails.",
     "Very fast and pounces from range. Takes two strikes.",
     "Ricardo Port, Jungle, Neon District, Frozen Dam", 3},
    {"Port security officers who were sealed inside a contaminated warehouse. Their hazmat armour has fused "
     "to their skin, and their sidearms now fire concentrated Gel.",
     "Stands its ground and fires plasma bolts every couple of seconds. Takes two strikes.",
     "Ricardo Port, Neon District, Frozen Dam, Syndicate Lab", 3},
    {"Members of a jungle tribe who guarded the waterfalls for generations, until the Gel found its way into "
     "their river. They wear the masks of their ancestors and obey a voice none of them can see.",
     "Closes in with a spear and hits hard up close. Takes three whip strikes.",
     "Ricardo Port, Jungle", 4},
    {"The pools beneath the waterfalls are where the Gel runs thickest. The piranhas there have learned to "
     "leap clear of the water and spit it back.",
     "Leaps from the water pits beneath the stepping stones and fires plasma. Takes two strikes.",
     "Jungle", 3},
    {"Dock workers exposed to raw, concentrated Gel. They grew to twice their size and lost everything but "
     "rage. The glowing veins under their skin are pure Gel.",
     "Slow, but charges when you get close and hits harder than anything else. Very tough: Magnum users "
     "should bring extra rounds. Drops supplies.",
     "Every stage", 5},
    {"The smuggling syndicate's eyes in the sky. These sentry drones escort every Gel shipment and report "
     "anyone who gets too close.",
     "Hovers out of reach and fires aimed shots straight at you. Two strikes, if you can reach it.",
     "Everywhere", 3},
    {"Near the source, the Gel has started growing things of its own. Spitters root themselves along the "
     "jungle paths and lob burning blobs at anything warm.",
     "Never moves, but lobs arcing gel blobs that land where you're standing. Takes two strikes.",
     "Jungle, Volcanic Mine", 2},
    {"Silas Vane built the syndicate that smuggled the Gel into Vice, and he meant to sell it to the highest "
     "bidder. Then he made the mistake of bathing in it. Now the Gel wears him like armour, and the voice the "
     "jungle tribes obey is his. He waits at the bottom of the Syndicate Lab, beside the last tank.",
     "Three phases. First he fires fans of plasma. Hurt him and he starts leaping, sending shockwaves along the "
     "floor. Near death he rains gel from above and calls in drones. 1400 HP: use everything you have.",
     "The Syndicate Lab", 5},
};
