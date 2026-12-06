#include <gba.h>
#include <stdint.h>
#include <stdio.h>

#define MAX_MAP_W 32
#define MAX_MAP_H 32
#define VIEW_W 15
#define VIEW_H 9
#define MAX_UNITS 32
#define MAX_CITIES 16
#define TILE_OFFSET 64
#define NUM_TECHS 6
#define NUM_CIVS 4
#define NUM_UNIT_BUILD_ITEMS 8
#define NUM_BLDG_BUILD_ITEMS 3

// GBA SRAM Save Address (8-bit bus only!)
#define SRAM_ADDR ((volatile uint8_t *)0x0E000000)

// GBA Serial Link Cable Registers (16-Bit Multi-Play Mode)
#define REG_RCNT_MP      (*(volatile uint16_t *)0x04000134)
#define REG_SIOCNT_MP    (*(volatile uint16_t *)0x04000128)
#define REG_SIOMLT_SEND  (*(volatile uint16_t *)0x0400012A)
#define REG_SIOMULTI0    (*(volatile uint16_t *)0x04000120)
#define REG_SIOMULTI1    (*(volatile uint16_t *)0x04000122)

// Link Protocol Packet Types (16-bit word: [type:4][arg1:6][arg2:6])
#define PKT_NONE       0
#define PKT_HELLO      1
#define PKT_CONFIG     2
#define PKT_SEED_LO    3
#define PKT_SEED_HI    4
#define PKT_MOVE       5
#define PKT_FOUND_CITY 6
#define PKT_BUILD      7
#define PKT_TECH       8
#define PKT_END_TURN   9

// Civilization IDs
#define CIV_ROME    0
#define CIV_GREECE  1
#define CIV_VIKINGS 2
#define CIV_EGYPT   3

// Unit Types
#define UNIT_SETTLER   1
#define UNIT_WARRIOR   2
#define UNIT_ARCHER    3
#define UNIT_CATAPULT  4
#define UNIT_SCOUT     5
#define UNIT_HORSEMAN  6
#define UNIT_SWORDSMAN 7
#define UNIT_KNIGHT    8

// City Building Bitmask Flags
#define BLDG_LIBRARY 0x01
#define BLDG_GRANARY 0x02
#define BLDG_WALLS   0x04

// Fog of War states
#define FOG_UNEXPLORED 0
#define FOG_EXPLORED   1
#define FOG_VISIBLE    2

const char *civ_names[NUM_CIVS] = {
    "ROME",
    "GREECE",
    "VIKINGS",
    "EGYPT"
};

const char *civ_titles[NUM_CIVS] = {
    "1. ROME    (LEGION)",
    "2. GREECE  (ACADEMY)",
    "3. VIKINGS (RAIDERS)",
    "4. EGYPT   (BUILDERS)"
};

const char *civ_bonus1[NUM_CIVS] = {
    "+1 INFANTRY ATK & +1 HP",
    "+3 SCIENCE PER CITY/TRN",
    "STARTS W/ SAILING TECH",
    "+3 PROD PER CITY/TURN"
};

const char *civ_bonus2[NUM_CIVS] = {
    "+1 PROD PER CITY/TURN",
    "+2 EXTRA LIB SCIENCE",
    "+4 STARTING PROD & +1 ATK",
    "SETTLERS -2P & +1 CITY DEF"
};

const char *map_size_names[3] = {
    "SMALL  (16X16)",
    "MEDIUM (24X24)",
    "LARGE  (32X32)"
};

const char *game_pace_names[3] = {
    "QUICK    (1.25X)",
    "STANDARD (1.75X)",
    "EPIC     (2.5X) "
};

const char *game_pace_descs[3] = {
    "+25% HIGHER TECH/PROD COSTS",
    "+75% HIGHER TECH/PROD COSTS",
    "2.5X TECH/PROD FOR LONG WARS"
};

const uint8_t map_dims[3] = { 16, 24, 32 };

// 8x8 1bpp font bitmaps (Index 48 = solid banner fill, Index 49 = bottom gold trim, Index 50 = top gold trim)
const uint8_t font_1bpp[51][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 0: space
    {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00}, // 1: A
    {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00}, // 2: B
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00}, // 3: C
    {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00}, // 4: D
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00}, // 5: E
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00}, // 6: F
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00}, // 7: G
    {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, // 8: H
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // 9: I
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00}, // 10: J
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00}, // 11: K
    {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00}, // 12: L
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00}, // 13: M
    {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00}, // 14: N
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // 15: O
    {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00}, // 16: P
    {0x3C,0x66,0x66,0x66,0x6E,0x3C,0x06,0x00}, // 17: Q
    {0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00}, // 18: R
    {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00}, // 19: S
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00}, // 20: T
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // 21: U
    {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00}, // 22: V
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, // 23: W
    {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00}, // 24: X
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00}, // 25: Y
    {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}, // 26: Z
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00}, // 27: 0
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // 28: 1
    {0x3C,0x66,0x06,0x0C,0x18,0x30,0x7E,0x00}, // 29: 2
    {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, // 30: 3
    {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00}, // 31: 4
    {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, // 32: 5
    {0x1C,0x30,0x60,0x7C,0x66,0x66,0x3C,0x00}, // 33: 6
    {0x7E,0x66,0x0C,0x18,0x18,0x18,0x18,0x00}, // 34: 7
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00}, // 35: 8
    {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00}, // 36: 9
    {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00}, // 37: :
    {0x30,0x18,0x0C,0x06,0x0C,0x18,0x30,0x00}, // 38: >
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00}, // 39: =
    {0x00,0x66,0x3C,0x7E,0x3C,0x66,0x00,0x00}, // 40: *
    {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00}, // 41: (
    {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00}, // 42: )
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, // 43: +
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, // 44: -
    {0x06,0x06,0x0C,0x18,0x30,0x60,0x60,0x00}, // 45: /
    {0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00}, // 46: !
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, // 47: .
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 48: solid banner fill
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xFF}, // 49: solid banner with bottom trim
    {0xFF,0x00,0x00,0x00,0x00,0x00,0x00,0x00}  // 50: solid banner with top trim
};

// Multi-tone 16x16 4bpp Pixel Art
const char *terrain_art[8][16] = {
    { // 0: Fog Clouds
        "..11111.........",".12222211..1111.","1223322221122221",".122222211223321",
        "..111111..122221","..4..4.....1111.","................","......111111....",
        ".....12233221...",".11.1222222221..","1221222222221...","122222221111....",
        ".1222221...4...4","..11111.........","................","..4.........4..."
    },
    { // 1: Plains
        "................","..1........4....",".121......454...","..1........4....",
        ".......1........","......121....1..","............121.","...6............",
        "..656......1....","...6......121...","................",".....1........4.",
        "....121......474","............1.4.","...........121..","................"
    },
    { // 2: Forest
        "....4......4....","...424....424...","..42124..42124..",".42111244211124.",
        "4213111221311124",".433334..433334.","...55......55...","...55..44..55...",
        "......4224......",".....421124.....","....42131124....","...4213311124...",
        "..421111111124..",".43333333333334.","......5555......",".....455554....."
    },
    { // 3: Mountain
        ".......44.......","......4224......",".....422224.....","....42211224....",
        "...4211551124...","..411156651114..",".41115633651114.","4111563333651114",
        "...44......44...","..4224....4224..",".421124..421124.","4115511441155114",
        "1156651115665111","1563365156336511","4333333333333334","4333333333333334"
    },
    { // 4: Water
        "................",".3333......3333.","321123....321123",".3333......3333.",
        "................",".....33333......","....3211123.....",".....33333......",
        "................","33333......33333","211123....321112","33333......33333",
        "................","....3333333.....","...321111123....","....3333333....."
    },
    { // 5: Player 1 City
        ".....444444.....",".....422224.....","..44.415514.44..",".42244155144224.",
        ".41144444444114.",".41666622666614.",".41677622677614.",".41666666666614.",
        "4416666666666144","4116664444666114","4166664334666614","4166664334666614",
        "4116664334666114","4116664444666114","4444444444444444","................"
    },
    { // 6: Player 2 / AI Citadel
        ".44..........44.","424....44....424","414...4224...414","4144..4114..4414",
        "4111444114441114","4111111111111114",".41551122115514.",".41551122115514.",
        ".411111111111114.","4411114444111144","4111114334111114","4155114334115514",
        "4111114334111114","4111114444111114","4444444444444444","................"
    },
    { // 7: Ancient Ruins
        "................","..444444444444..",".42222222222224.","4211111111111124",
        "4444444444444444","..4214....4124..","..4214....4124..","..4214.44.4124..",
        "..421442244124..","..421441144124..","..4214....4124..",".444444..444444.",
        "4222222442222224","4444444444444444","................","................"
    }
};

// Detailed 16x16 4bpp Sprites (10 entries: 0=Cursor, 1..8=Unit Types, 9=Enemy Raider)
const char *sprite_art[10][16] = {
    { // 0: Tactical Corner Reticle Cursor
        "333333....333333","325523....325523","323333....333323","353..........353",
        "323..........323","333..........333","................","................",
        "................","................","333..........333","323..........323",
        "353..........353","323333....333323","325523....325523","333333....333333"
    },
    { // 1: Settler
        "......3333......",".....355553.....","....35222253....","....35244253....",
        "....35444453....","...3333333333...","..311111111113..","..312211112213..",
        "..311111111113..","..333333333333..","...3623..3623...","...3263..3263...",
        "....33....33....","................","................","................"
    },
    { // 2: Warrior
        "......3333......",".....325523.....",".....313313.....","......3443......",
        "..35.311113.33..",".32533122133663.",".35133111133623.",".35133111133663.",
        "..33..3113..33..",".....313313.....",".....313313.....","....36633663....",
        "....333..333....","................","................","................"
    },
    { // 3: Archer
        ".....3333.......","....311113..33..","....3143343.343.",".....34443.343..",
        "....31111343....","...312211353....","...311111353....","....31111343....",
        ".....3113.343...","....313313.343..","....313313..33..","...36633663.....",
        "...333..333.....","................","................","................"
    },
    { // 4: Catapult
        "..........3333..",".........355553.","........35566553",".......33333333.",
        "......3443......",".....3443..33...","....3443..3443..","..3333333334433.",
        ".344444444444443",".312211111122113",".333333333333333","..3623....3623..",
        "..3263....3263..","...33......33...","................","................"
    },
    { // 5: Scout
        ".....3333.......","....312213..353.","...31111113.343.",".....34443..343.",
        "....311113..343.","...31122113.343.","..3111111113343.","...31311313.343.",
        ".....3113...343.","....363363..343.","....363363..343.","...36633663.333.",
        "...333..333.....","................","................","................"
    },
    { // 6: Horseman
        "......333...353.",".....31113..353.","......3443..343.",".....312213.343.",
        "...333111133343.","..3666111166343.",".36466666666643.","3633666666666343",
        "33..363333363.33","....363....363..","....363....363..","...333......333.",
        "................","................","................","................"
    },
    { // 7: Swordsman
        ".....333333.....","....35522553....","....35333353....","....35455453....",
        "..3535122153333.",".355351111535253",".352355555535153",".355351111535253",
        "..33.351153.333.",".....353353.....","....35533553....","....35533553....",
        "...3333..3333...","................","................","................"
    },
    { // 8: Knight
        ".....3223....353","....355553...353","....353353...353","...35512153..343",
        "..35551115533343",".312155555121343","3111155555111143","3533121112135343",
        "33..35333353..33","....363....363..","....353....353..","...333......333.",
        "................","................","................","................"
    },
    { // 9: Enemy Raider / Barbarian Elite
        "..35........35..",".323..3333..323.",".353.311113.353.","..333142241333..",
        "....34444443....",".35531211213553.","3525311111135253","3555311111135553",
        ".333..3113..333.",".....313313.....","....31133113....","...3663..3663...",
        "...333....333...","................","................","................"
    }
};

const uint8_t terrain_pal[] = { 15, 1, 2, 3, 4, 5, 6, 7 };

// D-Minor Medieval Chiptune
#define N_REST 0
#define N_A2   862
#define N_Bb2  928
#define N_C3   1046
#define N_D3   1155
#define N_D4   1546
#define N_E4   1602
#define N_F4   1627
#define N_G4   1673
#define N_A4   1714
#define N_Bb4  1732
#define N_C5   1772
#define N_D5   1798

const uint16_t melody_notes[32] = {
    N_D4, N_REST, N_A4, N_A4,   N_F4, N_G4, N_A4, N_REST,
    N_Bb4, N_A4, N_G4, N_F4,    N_G4, N_E4, N_F4, N_D4,
    N_D4, N_REST, N_A4, N_C5,   N_D5, N_C5, N_Bb4, N_A4,
    N_G4, N_A4, N_Bb4, N_G4,    N_A4, N_E4, N_D4, N_REST
};

const uint16_t bass_notes[32] = {
    N_D3, N_REST, N_D3, N_REST,   N_D3, N_REST, N_D3, N_REST,
    N_Bb2, N_REST, N_Bb2, N_REST, N_C3, N_REST, N_A2, N_REST,
    N_D3, N_REST, N_D3, N_REST,   N_Bb2, N_REST, N_Bb2, N_REST,
    N_C3, N_REST, N_C3, N_REST,   N_A2, N_REST, N_D3, N_REST
};

const uint16_t base_tech_costs[NUM_TECHS] = { 15, 25, 30, 40, 55, 80 };
const char *tech_labels[NUM_TECHS] = {
    "1. ARCHERY",
    "2. SAILING",
    "3. MASONRY",
    "4. IRONWRK",
    "5. MATH   ",
    "6. SCI WIN"
};
const char *tech_descs[NUM_TECHS] = {
    "UNLOCKS ARCHER & HORSEMAN",
    "UNITS CROSS WATER TILES",
    "+2 PROD/TRN & CITY DEF",
    "SWORDSMAN & +1 ATK/HP",
    "KNIGHT, CATAPULT & +6 LIB",
    "LAUNCH SPACE VICTORY!"
};

typedef struct {
    uint8_t active, owner, type, x, y, hp, max_hp, moves, dest_x, dest_y;
} Unit;

typedef struct {
    uint8_t active, owner, x, y, buildings;
} City;

typedef struct {
    char magic[8];
    uint8_t map_size_idx;
    uint8_t cur_map_w;
    uint8_t cur_map_h;
    uint8_t cur_x;
    uint8_t cur_y;
    uint16_t turn;
    uint16_t prod;
    uint16_t science;
    uint16_t ai_prod;
    uint8_t player_civ;
    uint8_t ai_civ;
    uint8_t tech_unlocked;
    uint8_t hard_mode;
    uint8_t game_pace;
    uint32_t rng_state;
    uint8_t world[MAX_MAP_H][MAX_MAP_W];
    uint8_t fog[MAX_MAP_H][MAX_MAP_W];
    Unit units[MAX_UNITS];
    City cities[MAX_CITIES];
    uint32_t checksum;
} SaveData;

uint8_t world[MAX_MAP_H][MAX_MAP_W];
uint8_t fog[MAX_MAP_H][MAX_MAP_W];
Unit units[MAX_UNITS];
City cities[MAX_CITIES];

uint8_t map_size_idx = 0; // 0=16x16, 1=24x24, 2=32x32
uint8_t game_pace = 1;    // 0=Quick (1.25x), 1=Standard (1.75x), 2=Epic (2.5x)
uint8_t cur_map_w = 16;
uint8_t cur_map_h = 16;

uint8_t cur_x = 2, cur_y = 3;
uint8_t cam_x = 0, cam_y = 0;
int8_t selected_unit = -1;
uint16_t turn = 1;
uint16_t prod[3] = { 0, 6, 6 };
uint16_t science[3] = { 0, 4, 4 };
uint8_t tech_unlocked[3] = { 0, 0, 0 };

uint8_t player_civ = CIV_ROME;
uint8_t ai_civ = CIV_VIKINGS;

uint8_t hard_mode = 0;
uint8_t music_on = 1;
// ui_mode: 0=Map, 1=Tech, 2=City, 3=Title, 4=Help, 5=CivSelect, 6=GameSetup, 7=PauseMenu, 8=LinkLobby
uint8_t ui_mode = 3;
uint8_t menu_idx = 0;
uint8_t tech_scroll = 0;
uint8_t city_tab = 0;    // 0 = UNITS tab, 1 = BUILDINGS tab
uint8_t city_scroll = 0;
uint8_t inspect_open = 0;
uint8_t game_over = 0;
uint8_t anim_timer = 0;
uint8_t event_msg = 0;

// Interactive Tutorial state (0 = normal game, 1..8 = active tutorial steps)
uint8_t tutorial_mode = 0;
uint8_t tut_step = 0;

// Fast Cursor DAS (Delayed Auto-Shift) state
uint16_t dpad_hold_dir = 0;
uint8_t dpad_hold_timer = 0;

// Multiplayer Link State
uint8_t link_mode = 0;
uint8_t my_player_id = 1;
uint8_t active_turn_id = 1;
uint16_t link_seed_lo = 0;
uint16_t link_seed_hi = 0;
uint8_t peer_civ = CIV_VIKINGS;
uint8_t peer_ready = 0;

#define TX_QUEUE_SIZE 16
uint16_t tx_queue[TX_QUEUE_SIZE];
uint8_t tx_head = 0, tx_tail = 0;
uint16_t last_rx_word = 0;

uint8_t has_save_file = 0;
uint8_t saved_civ_preview = 0;
uint8_t saved_size_preview = 0;
uint16_t saved_turn_preview = 1;

uint8_t music_step = 0;
uint8_t music_tick = 12;
uint8_t sfx_hold = 0;

uint32_t rng_state = 0x12345678u;

uint8_t iabs(int8_t v) { return (v < 0) ? -v : v; }

// Dynamic cost scaling by Game Pace (Tutorial keeps 1.0x; Quick=1.25x, Standard=1.75x, Epic=2.5x)
uint16_t scale_cost(uint16_t base_cost) {
    if (tutorial_mode) return base_cost;
    if (game_pace == 0) {
        return (base_cost * 5 + 2) / 4; // 1.25x rounded
    }
    if (game_pace == 1) {
        return (base_cost * 7 + 2) / 4; // 1.75x rounded
    }
    return (base_cost * 5 + 1) / 2;     // 2.5x rounded
}

uint16_t get_tech_cost(uint8_t tech_idx) {
    if (tech_idx >= NUM_TECHS) return 999;
    return scale_cost(base_tech_costs[tech_idx]);
}

uint16_t get_unit_prod_cost(uint8_t build_idx, uint8_t actor_civ) {
    uint16_t base = 6;
    if (build_idx == 0) base = 4;       // Scout
    else if (build_idx == 1) base = 6;  // Warrior
    else if (build_idx == 2) base = 8;  // Archer
    else if (build_idx == 3) base = 9;  // Horseman
    else if (build_idx == 4) base = (actor_civ == CIV_EGYPT) ? 8 : 10; // Settler
    else if (build_idx == 5) base = 10; // Swordsman
    else if (build_idx == 6) base = 12; // Catapult
    else if (build_idx == 7) base = 14; // Knight
    return scale_cost(base);
}

uint16_t get_bldg_prod_cost(uint8_t bldg_idx) {
    uint16_t base = (bldg_idx == 0) ? 8 : 10; // Library=8, Granary=10, Walls=10
    return scale_cost(base);
}

uint32_t next_rand(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x ? x : 0x9E3779B9u;
    return rng_state;
}

uint8_t rand_range(uint8_t max_val) {
    return (uint8_t)(next_rand() % max_val);
}

uint8_t get_unit_max_moves(uint8_t type) {
    if (type == UNIT_SCOUT || type == UNIT_HORSEMAN || type == UNIT_KNIGHT) return 2;
    return 1;
}

uint8_t is_combat_unit(uint8_t type) {
    return (type != UNIT_SETTLER);
}

const char *get_unit_name(uint8_t type) {
    if (type == UNIT_SETTLER) return "SETTLER";
    if (type == UNIT_WARRIOR) return "WARRIOR";
    if (type == UNIT_ARCHER) return "ARCHER";
    if (type == UNIT_CATAPULT) return "CATAPULT";
    if (type == UNIT_SCOUT) return "SCOUT";
    if (type == UNIT_HORSEMAN) return "HORSEMAN";
    if (type == UNIT_SWORDSMAN) return "SWORDSMAN";
    if (type == UNIT_KNIGHT) return "KNIGHT";
    return "UNIT";
}

const char *get_unit_desc(uint8_t type) {
    if (type == UNIT_SETTLER) return "PRESS B TO FOUND A NEW CITY";
    if (type == UNIT_WARRIOR) return "BASIC MELEE INFANTRY (MV:1)";
    if (type == UNIT_ARCHER) return "RANGED BOWMAN (ATK RNG:2)";
    if (type == UNIT_CATAPULT) return "SIEGE ENGINE (RNG:2 +1 CITY)";
    if (type == UNIT_SCOUT) return "RECON UNIT (MV:2, SIGHT:2)";
    if (type == UNIT_HORSEMAN) return "FAST CAVALRY (2 MOVES/TRN)";
    if (type == UNIT_SWORDSMAN) return "HEAVY ARMORED INFANTRY";
    if (type == UNIT_KNIGHT) return "ELITE HEAVY CAVALRY (MV:2)";
    return "MILITARY UNIT";
}

// =========================================================================
// GBA 16-BIT MULTI-PLAY LINK CABLE DRIVER (LINKBOY / REAL HARDWARE COMPATIBLE)
// =========================================================================
uint16_t make_pkt(uint8_t type, uint8_t arg1, uint8_t arg2) {
    return ((uint16_t)(type & 0x0F) << 12) |
           ((uint16_t)(arg1 & 0x3F) << 6)  |
           ((uint16_t)(arg2 & 0x3F));
}

void queue_link_packet(uint16_t pkt) {
    if (!link_mode) return;
    uint8_t next = (tx_head + 1) % TX_QUEUE_SIZE;
    if (next != tx_tail) {
        tx_queue[tx_head] = pkt;
        tx_head = next;
    }
}

void init_link_hardware(void) {
    REG_RCNT_MP = 0x0000;
    REG_SIOCNT_MP = 0x2003;
    REG_SIOMLT_SEND = 0x0000;
    tx_head = 0;
    tx_tail = 0;
    last_rx_word = 0;
}

uint16_t link_exchange_frame(void) {
    uint16_t out_word = 0;
    if (tx_tail != tx_head) {
        out_word = tx_queue[tx_tail];
        tx_tail = (tx_tail + 1) % TX_QUEUE_SIZE;
    }
    REG_SIOMLT_SEND = out_word;

    uint16_t sio = REG_SIOCNT_MP;
    if ((sio & 0x0004) == 0) {
        uint16_t guard = 0;
        while ((REG_SIOCNT_MP & 0x0080) && guard < 2000) guard++;
        REG_SIOCNT_MP = 0x2083;
        guard = 0;
        while ((REG_SIOCNT_MP & 0x0080) && guard < 4000) guard++;
        uint16_t rx = REG_SIOMULTI1;
        if (rx == 0xFFFF) return 0;
        return rx;
    } else {
        uint16_t rx = REG_SIOMULTI0;
        if (rx == 0xFFFF) return 0;
        return rx;
    }
}

// =========================================================================
// BYTE-BY-BYTE GBA SRAM SAVE/LOAD
// =========================================================================
void sram_write_bytes(uint32_t offset, const void *src, uint32_t len) {
    const uint8_t *p = (const uint8_t *)src;
    uint32_t i;
    for (i = 0; i < len; i++) {
        SRAM_ADDR[offset + i] = p[i];
    }
}

void sram_read_bytes(uint32_t offset, void *dst, uint32_t len) {
    uint8_t *p = (uint8_t *)dst;
    uint32_t i;
    for (i = 0; i < len; i++) {
        p[i] = SRAM_ADDR[offset + i];
    }
}

uint32_t compute_save_checksum(const SaveData *sd) {
    const uint8_t *p = (const uint8_t *)sd;
    uint32_t len = sizeof(SaveData) - sizeof(uint32_t);
    uint32_t sum = 0x5A17C0DEu;
    uint32_t i;
    for (i = 0; i < len; i++) {
        sum = ((sum << 5) | (sum >> 27)) ^ (uint32_t)p[i];
    }
    return sum;
}

uint8_t check_save_exists(void) {
    SaveData sd;
    sram_read_bytes(0, &sd, sizeof(SaveData));
    if (sd.magic[0] != 'P' || sd.magic[1] != 'C' || sd.magic[2] != 'I' ||
        sd.magic[3] != 'V' || sd.magic[4] != '2' || sd.magic[5] != '8') {
        has_save_file = 0;
        return 0;
    }
    if (compute_save_checksum(&sd) != sd.checksum) {
        has_save_file = 0;
        return 0;
    }
    if (sd.map_size_idx > 2 || sd.player_civ >= NUM_CIVS || sd.game_pace > 2) {
        has_save_file = 0;
        return 0;
    }
    has_save_file = 1;
    saved_civ_preview = sd.player_civ;
    saved_size_preview = sd.map_size_idx;
    saved_turn_preview = sd.turn;
    return 1;
}

void save_game_to_sram(void) {
    if (link_mode || tutorial_mode) return;
    SaveData sd;
    uint16_t x, y, i;

    sd.magic[0] = 'P'; sd.magic[1] = 'C'; sd.magic[2] = 'I'; sd.magic[3] = 'V';
    sd.magic[4] = '2'; sd.magic[5] = '8'; sd.magic[6] = 0;   sd.magic[7] = 0;
    sd.map_size_idx = map_size_idx;
    sd.cur_map_w = cur_map_w;
    sd.cur_map_h = cur_map_h;
    sd.cur_x = cur_x;
    sd.cur_y = cur_y;
    sd.turn = turn;
    sd.prod = prod[1];
    sd.science = science[1];
    sd.ai_prod = prod[2];
    sd.player_civ = player_civ;
    sd.ai_civ = ai_civ;
    sd.tech_unlocked = tech_unlocked[1];
    sd.hard_mode = hard_mode;
    sd.game_pace = game_pace;
    sd.rng_state = rng_state;

    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            sd.world[y][x] = world[y][x];
            sd.fog[y][x] = fog[y][x];
        }
    }
    for (i = 0; i < MAX_UNITS; i++) sd.units[i] = units[i];
    for (i = 0; i < MAX_CITIES; i++) sd.cities[i] = cities[i];

    sd.checksum = compute_save_checksum(&sd);
    sram_write_bytes(0, &sd, sizeof(SaveData));
    check_save_exists();
}

uint8_t load_game_from_sram(void) {
    SaveData sd;
    uint16_t x, y, i;
    if (!check_save_exists()) return 0;

    sram_read_bytes(0, &sd, sizeof(SaveData));
    link_mode = 0;
    tutorial_mode = 0;
    tut_step = 0;
    my_player_id = 1;
    active_turn_id = 1;
    map_size_idx = sd.map_size_idx;
    cur_map_w = sd.cur_map_w;
    cur_map_h = sd.cur_map_h;
    cur_x = sd.cur_x;
    cur_y = sd.cur_y;
    turn = sd.turn;
    prod[1] = sd.prod;
    science[1] = sd.science;
    prod[2] = sd.ai_prod;
    science[2] = 4;
    player_civ = sd.player_civ;
    ai_civ = sd.ai_civ;
    tech_unlocked[1] = sd.tech_unlocked;
    tech_unlocked[2] = 0;
    hard_mode = sd.hard_mode;
    game_pace = sd.game_pace;
    rng_state = sd.rng_state;

    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            world[y][x] = sd.world[y][x];
            fog[y][x] = sd.fog[y][x];
        }
    }
    for (i = 0; i < MAX_UNITS; i++) units[i] = sd.units[i];
    for (i = 0; i < MAX_CITIES; i++) cities[i] = sd.cities[i];

    selected_unit = -1;
    tech_scroll = 0;
    city_tab = 0;
    city_scroll = 0;
    inspect_open = 0;
    game_over = 0;
    event_msg = 6;
    ui_mode = 0;
    return 1;
}

uint8_t get_owner_civ(uint8_t owner) {
    if (link_mode) {
        return (owner == my_player_id) ? player_civ : peer_civ;
    }
    return (owner == 1) ? player_civ : ai_civ;
}

uint8_t count_adj_terrain(uint8_t cx, uint8_t cy, uint8_t terrain) {
    uint8_t count = 0;
    int8_t dx, dy;
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            int8_t nx = (int8_t)cx + dx;
            int8_t ny = (int8_t)cy + dy;
            if (nx >= 0 && nx < cur_map_w && ny >= 0 && ny < cur_map_h) {
                if (world[ny][nx] == terrain) count++;
            }
        }
    }
    return count;
}

void clear_landing_zone(uint8_t cx, uint8_t cy) {
    world[cy][cx] = 1;
    if (cx > 1 && world[cy][cx - 1] == 4) world[cy][cx - 1] = 1;
    if (cx + 1 < cur_map_w - 1 && world[cy][cx + 1] == 4) world[cy][cx + 1] = 1;
    if (cy > 1 && world[cy - 1][cx] == 4) world[cy - 1][cx] = 2;
    if (cy + 1 < cur_map_h - 1 && world[cy + 1][cx] == 4) world[cy + 1][cx] = 3;
}

void generate_random_map(uint8_t use_fixed_seed) {
    uint8_t temp[MAX_MAP_H][MAX_MAP_W];
    uint8_t x, y;

    if (!use_fixed_seed) {
        rng_state ^= ((uint32_t)anim_timer << 16) ^ ((uint32_t)REG_VCOUNT << 8) ^ (uint32_t)turn;
    }
    if (rng_state == 0) rng_state = 0xA5A51234u;
    next_rand();

    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            fog[y][x] = FOG_UNEXPLORED;
            if (x == 0 || y == 0 || x >= cur_map_w - 1 || y >= cur_map_h - 1) {
                world[y][x] = 4;
            } else {
                uint8_t r = rand_range(100);
                if (r < 44) world[y][x] = 1;
                else if (r < 68) world[y][x] = 2;
                else if (r < 81) world[y][x] = 3;
                else world[y][x] = 4;
            }
        }
    }

    for (y = 1; y < cur_map_h - 1; y++) {
        for (x = 1; x < cur_map_w - 1; x++) {
            uint8_t water_n = count_adj_terrain(x, y, 4);
            uint8_t forest_n = count_adj_terrain(x, y, 2);
            if (water_n >= 5) temp[y][x] = 4;
            else if (water_n <= 1 && world[y][x] == 4) temp[y][x] = 1;
            else if (forest_n >= 4 && world[y][x] == 1) temp[y][x] = 2;
            else temp[y][x] = world[y][x];
        }
    }
    for (y = 1; y < cur_map_h - 1; y++) {
        for (x = 1; x < cur_map_w - 1; x++) {
            world[y][x] = temp[y][x];
        }
    }

    uint8_t path_y = 3 + rand_range(cur_map_h - 6);
    for (x = 2; x <= cur_map_w - 3; x++) {
        if (world[path_y][x] == 4) world[path_y][x] = 1;
        if (path_y > 2 && world[path_y - 1][x] == 4) world[path_y - 1][x] = (rand_range(2) == 0) ? 1 : 2;
        if (x > 3 && x < cur_map_w - 4) {
            uint8_t dir = rand_range(3);
            if (dir == 0 && path_y > 3) path_y--;
            else if (dir == 2 && path_y < cur_map_h - 4) path_y++;
        }
    }

    uint8_t path_x = 3 + rand_range(cur_map_w - 6);
    for (y = 2; y <= cur_map_h - 3; y++) {
        if (world[y][path_x] == 4) world[y][path_x] = 1;
        if (y > 3 && y < cur_map_h - 4) {
            uint8_t dir = rand_range(3);
            if (dir == 0 && path_x > 3) path_x--;
            else if (dir == 2 && path_x < cur_map_w - 4) path_x++;
        }
    }

    clear_landing_zone(2, 3);
    world[3][3] = 1;

    uint8_t c1x = cur_map_w - 3;
    uint8_t c1y = cur_map_h - 5;
    clear_landing_zone(c1x, c1y);
    world[c1y - 1][c1x - 1] = 1;

    if (!link_mode) {
        uint8_t c2x = cur_map_w - 4;
        uint8_t c2y = 3;
        clear_landing_zone(c2x, c2y);
        world[c2y][c2x - 1] = 1;

        if (map_size_idx >= 1) {
            uint8_t c3x = 4;
            uint8_t c3y = cur_map_h - 4;
            clear_landing_zone(c3x, c3y);
            world[c3y - 1][c3x] = 1;
        }
        if (map_size_idx >= 2) {
            uint8_t c4x = cur_map_w / 2;
            uint8_t c4y = cur_map_h / 2;
            clear_landing_zone(c4x, c4y);
            world[c4y][c4x - 1] = 1;
        }
    }

    uint8_t target_ruins = (map_size_idx == 0) ? 5 : ((map_size_idx == 1) ? 9 : 14);
    uint8_t ruins_placed = 0;
    uint16_t attempts = 0;
    while (ruins_placed < target_ruins && attempts < 300) {
        attempts++;
        uint8_t rx = 1 + rand_range(cur_map_w - 2);
        uint8_t ry = 1 + rand_range(cur_map_h - 2);
        if (world[ry][rx] != 1 && world[ry][rx] != 2) continue;
        if (rx <= 4 && ry <= 4) continue;
        if (iabs((int8_t)rx - (int8_t)c1x) <= 2 && iabs((int8_t)ry - (int8_t)c1y) <= 2) continue;
        world[ry][rx] = 7;
        ruins_placed++;
    }
}

void init_audio(void) {
    REG_SOUNDCNT_X = 0x0080;
    REG_SOUNDBIAS  = 0x0200;
    REG_SOUNDCNT_L = 0xFF77;
    REG_SOUNDCNT_H = 0x0002;

    REG_SOUND1CNT_L = 0x0000;
    REG_SOUND1CNT_H = 0xF380;
    REG_SOUND1CNT_X = 0x8000 | (N_A4 & 0x07FF);
}

void play_sfx(uint8_t id) {
    if (!music_on) return;
    sfx_hold = 10;
    if (id == 1) {
        REG_SOUND2CNT_L = 0xD280;
        REG_SOUND2CNT_H = 0x8700;
    } else if (id == 2) {
        REG_SOUND2CNT_L = 0xF380;
        REG_SOUND2CNT_H = 0x8660;
    } else if (id == 3) {
        REG_SOUND4CNT_L = 0xF300;
        REG_SOUND4CNT_H = 0x8055;
    } else if (id == 4) {
        REG_SOUND2CNT_L = 0xF540;
        REG_SOUND2CNT_H = 0x86C0;
    }
}

void update_music(void) {
    uint8_t step_len = (ui_mode >= 3 && ui_mode <= 6) ? 12 : 16;
    if (!music_on) {
        REG_SOUNDCNT_L = 0x0077;
        return;
    }
    REG_SOUNDCNT_L = 0xFF77;

    if (sfx_hold > 0) sfx_hold--;
    music_tick++;
    if (music_tick < step_len) return;
    music_tick = 0;

    uint16_t m_freq = melody_notes[music_step];
    if (m_freq != N_REST) {
        REG_SOUND1CNT_L = 0x0000;
        REG_SOUND1CNT_H = 0xE380;
        REG_SOUND1CNT_X = 0x8000 | (m_freq & 0x07FF);
    }

    if (sfx_hold == 0) {
        uint16_t b_freq = bass_notes[music_step];
        if (b_freq != N_REST) {
            REG_SOUND2CNT_L = 0xB340;
            REG_SOUND2CNT_H = 0x8000 | (b_freq & 0x07FF);
        }
    }
    music_step = (music_step + 1) & 31;
}

uint8_t ascii_to_px(char c) {
    if (c >= '1' && c <= '9') return (uint8_t)(c - '0');
    return 0;
}

void upload_16x16_art(uint32_t *vram_base, uint16_t start_tile, const char *art[16]) {
    uint8_t q, row, col;
    for (q = 0; q < 4; q++) {
        uint8_t ox = (q & 1) * 8;
        uint8_t oy = (q >> 1) * 8;
        uint32_t *dst = &vram_base[(start_tile + q) * 8];
        for (row = 0; row < 8; row++) {
            uint32_t packed = 0;
            for (col = 0; col < 8; col++) {
                uint32_t px = ascii_to_px(art[oy + row][ox + col]);
                packed |= (px << (col * 4));
            }
            dst[row] = packed;
        }
    }
}

void init_graphics(void) {
    uint8_t g, row, col, t;
    uint32_t *bg_vram = (uint32_t *)CHAR_BASE_BLOCK(0);
    uint32_t *obj_vram = (uint32_t *)OBJ_BASE_ADR;

    // Palette 0: Crisp HUD Font, Gold Accents & Dark Navy Banner Backdrop
    BG_PALETTE[0] = RGB5(2, 3, 7);
    BG_PALETTE[1] = RGB5(12, 16, 24);
    BG_PALETTE[2] = RGB5(28, 22, 5);   // Banner gold trim
    BG_PALETTE[3] = RGB5(31, 31, 31);  // Crisp white text
    BG_PALETTE[4] = RGB5(3, 5, 13);    // Deep royal navy banner fill

    // Palette 1: Lush Plains
    BG_PALETTE[16 + 0] = RGB5(15, 25, 9);
    BG_PALETTE[16 + 1] = RGB5(10, 20, 6);
    BG_PALETTE[16 + 2] = RGB5(21, 29, 12);
    BG_PALETTE[16 + 3] = RGB5(6, 12, 4);
    BG_PALETTE[16 + 4] = RGB5(28, 30, 14);
    BG_PALETTE[16 + 5] = RGB5(31, 26, 5);
    BG_PALETTE[16 + 6] = RGB5(30, 12, 14);
    BG_PALETTE[16 + 7] = RGB5(14, 22, 31);

    // Palette 2: Deep Forest
    BG_PALETTE[32 + 0] = RGB5(13, 22, 8);
    BG_PALETTE[32 + 1] = RGB5(4, 15, 6);
    BG_PALETTE[32 + 2] = RGB5(7, 21, 9);
    BG_PALETTE[32 + 3] = RGB5(13, 27, 13);
    BG_PALETTE[32 + 4] = RGB5(2, 7, 3);
    BG_PALETTE[32 + 5] = RGB5(14, 9, 4);

    // Palette 3: Alpine Mountains
    BG_PALETTE[48 + 0] = RGB5(14, 22, 9);
    BG_PALETTE[48 + 1] = RGB5(15, 16, 19);
    BG_PALETTE[48 + 2] = RGB5(26, 28, 30);
    BG_PALETTE[48 + 3] = RGB5(31, 31, 31);
    BG_PALETTE[48 + 4] = RGB5(4, 5, 7);
    BG_PALETTE[48 + 5] = RGB5(10, 11, 14);
    BG_PALETTE[48 + 6] = RGB5(21, 23, 26);

    // Palette 4: Ocean Water
    BG_PALETTE[64 + 0] = RGB5(2, 9, 23);
    BG_PALETTE[64 + 1] = RGB5(5, 17, 29);
    BG_PALETTE[64 + 2] = RGB5(13, 25, 31);
    BG_PALETTE[64 + 3] = RGB5(1, 5, 14);

    // Palette 5: Player 1 City
    BG_PALETTE[80 + 0] = RGB5(15, 25, 9);
    BG_PALETTE[80 + 1] = RGB5(4, 12, 30);
    BG_PALETTE[80 + 2] = RGB5(31, 26, 5);
    BG_PALETTE[80 + 3] = RGB5(3, 2, 2);
    BG_PALETTE[80 + 4] = RGB5(1, 2, 6);
    BG_PALETTE[80 + 5] = RGB5(11, 21, 31);
    BG_PALETTE[80 + 6] = RGB5(23, 23, 25);
    BG_PALETTE[80 + 7] = RGB5(15, 16, 19);

    // Palette 6: Player 2 / AI Citadel
    BG_PALETTE[96 + 0] = RGB5(15, 25, 9);
    BG_PALETTE[96 + 1] = RGB5(25, 4, 4);
    BG_PALETTE[96 + 2] = RGB5(31, 19, 5);
    BG_PALETTE[96 + 3] = RGB5(4, 1, 1);
    BG_PALETTE[96 + 4] = RGB5(2, 1, 2);
    BG_PALETTE[96 + 5] = RGB5(31, 11, 7);

    // Palette 7: Ancient Ruins
    BG_PALETTE[112 + 0] = RGB5(15, 25, 9);
    BG_PALETTE[112 + 1] = RGB5(23, 18, 8);
    BG_PALETTE[112 + 2] = RGB5(30, 27, 17);
    BG_PALETTE[112 + 3] = RGB5(6, 5, 2);
    BG_PALETTE[112 + 4] = RGB5(9, 7, 3);

    // Dimmed Fog-of-War Explored Terrain Palettes (Palettes 8..14)
    uint8_t p, c;
    for (p = 1; p <= 7; p++) {
        for (c = 0; c < 8; c++) {
            uint16_t orig = BG_PALETTE[p * 16 + c];
            uint16_t r = ((orig & 0x1F) * 5) >> 3;
            uint16_t g5 = (((orig >> 5) & 0x1F) * 5) >> 3;
            uint16_t b = (((orig >> 10) & 0x1F) * 5) >> 3;
            BG_PALETTE[(p + 7) * 16 + c] = RGB5(r, g5, b);
        }
    }

    // Palette 15: Unexplored Fog-of-War Cloud Shroud
    BG_PALETTE[15 * 16 + 0] = RGB5(3, 4, 10);
    BG_PALETTE[15 * 16 + 1] = RGB5(5, 8, 15);
    BG_PALETTE[15 * 16 + 2] = RGB5(9, 13, 21);
    BG_PALETTE[15 * 16 + 3] = RGB5(13, 18, 27);
    BG_PALETTE[15 * 16 + 4] = RGB5(1, 2, 5);

    // Sprite Palette 0: Gold / White Tactical Cursor
    SPRITE_PALETTE[1] = RGB5(28, 18, 0);
    SPRITE_PALETTE[2] = RGB5(31, 28, 4);
    SPRITE_PALETTE[3] = RGB5(0, 0, 0);
    SPRITE_PALETTE[5] = RGB5(31, 31, 26);

    // Sprite Palette 1: Player 1 (Royal Blue + Gold + Steel + Chestnut/Leather)
    SPRITE_PALETTE[16 + 1] = RGB5(5, 14, 31);
    SPRITE_PALETTE[16 + 2] = RGB5(31, 27, 6);
    SPRITE_PALETTE[16 + 3] = RGB5(0, 0, 0);
    SPRITE_PALETTE[16 + 4] = RGB5(28, 21, 14);
    SPRITE_PALETTE[16 + 5] = RGB5(27, 29, 31);
    SPRITE_PALETTE[16 + 6] = RGB5(15, 9, 4);

    // Sprite Palette 2: Player 2 / AI (Crimson Red + Amber + Steel + Dark Steed)
    SPRITE_PALETTE[32 + 1] = RGB5(29, 4, 4);
    SPRITE_PALETTE[32 + 2] = RGB5(31, 22, 5);
    SPRITE_PALETTE[32 + 3] = RGB5(0, 0, 0);
    SPRITE_PALETTE[32 + 4] = RGB5(26, 19, 13);
    SPRITE_PALETTE[32 + 5] = RGB5(24, 25, 27);
    SPRITE_PALETTE[32 + 6] = RGB5(10, 6, 4);

    // Upload 1bpp font glyphs (0..47)
    for (g = 0; g < 48; g++) {
        for (row = 0; row < 8; row++) {
            uint8_t bits = font_1bpp[g][row];
            uint32_t packed = 0;
            for (col = 0; col < 8; col++) {
                uint32_t px = ((bits >> (7 - col)) & 1) ? 3u : 0u;
                packed |= (px << (col * 4));
            }
            bg_vram[g * 8 + row] = packed;
        }
    }

    // Tile 48: Solid dark navy HUD banner tile
    for (row = 0; row < 8; row++) {
        bg_vram[48 * 8 + row] = 0x44444444u;
    }
    // Tile 49: Solid dark navy HUD banner tile with gold bottom border line
    for (row = 0; row < 7; row++) {
        bg_vram[49 * 8 + row] = 0x44444444u;
    }
    bg_vram[49 * 8 + 7] = 0x22222222u;
    // Tile 50: Solid dark navy banner tile with gold top border line
    bg_vram[50 * 8 + 0] = 0x22222222u;
    for (row = 1; row < 8; row++) {
        bg_vram[50 * 8 + row] = 0x44444444u;
    }

    for (t = 0; t < 8; t++) {
        upload_16x16_art(bg_vram, TILE_OFFSET + t * 4, terrain_art[t]);
    }

    for (t = 0; t < 10; t++) {
        upload_16x16_art(obj_vram, t * 4, sprite_art[t]);
    }

    for (t = 0; t < 128; t++) {
        OAM[t].attr0 = OBJ_DISABLE;
    }
}

void animate_visuals(void) {
    uint8_t phase = (anim_timer >> 3) & 3;
    if (phase == 0) {
        BG_PALETTE[64 + 1] = RGB5(5, 17, 29);
        BG_PALETTE[64 + 2] = RGB5(13, 25, 31);
        SPRITE_PALETTE[2]  = RGB5(31, 28, 4);
        SPRITE_PALETTE[5]  = RGB5(31, 31, 28);
    } else if (phase == 1) {
        BG_PALETTE[64 + 1] = RGB5(7, 19, 30);
        BG_PALETTE[64 + 2] = RGB5(18, 28, 31);
        SPRITE_PALETTE[2]  = RGB5(31, 30, 12);
        SPRITE_PALETTE[5]  = RGB5(31, 31, 31);
    } else if (phase == 2) {
        BG_PALETTE[64 + 1] = RGB5(9, 21, 31);
        BG_PALETTE[64 + 2] = RGB5(23, 30, 31);
        SPRITE_PALETTE[2]  = RGB5(31, 26, 3);
        SPRITE_PALETTE[5]  = RGB5(31, 29, 18);
    } else {
        BG_PALETTE[64 + 1] = RGB5(6, 18, 30);
        BG_PALETTE[64 + 2] = RGB5(16, 27, 31);
        SPRITE_PALETTE[2]  = RGB5(29, 23, 2);
        SPRITE_PALETTE[5]  = RGB5(31, 28, 12);
    }
}

uint8_t char_to_tile(char c) {
    if (c >= 'A' && c <= 'Z') return (uint8_t)(c - 'A' + 1);
    if (c >= 'a' && c <= 'z') return (uint8_t)(c - 'a' + 1);
    if (c >= '0' && c <= '9') return (uint8_t)(c - '0' + 27);
    if (c == ':') return 37;
    if (c == '>') return 38;
    if (c == '=') return 39;
    if (c == '*') return 40;
    if (c == '(') return 41;
    if (c == ')') return 42;
    if (c == '+') return 43;
    if (c == '-') return 44;
    if (c == '/') return 45;
    if (c == '!') return 46;
    if (c == '.') return 47;
    return 0;
}

void print_at(uint8_t sx, uint8_t sy, const char *str) {
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(27);
    while (*str && sx < 30) {
        hud_map[sy * 32 + sx] = char_to_tile(*str++);
        sx++;
    }
}

void print_banner_at(uint8_t sx, uint8_t sy, const char *str, uint8_t fill_tile) {
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(27);
    while (*str && sx < 30) {
        char ch = *str++;
        hud_map[sy * 32 + sx] = (ch == ' ') ? fill_tile : char_to_tile(ch);
        sx++;
    }
    while (sx < 30) {
        hud_map[sy * 32 + sx] = fill_tile;
        sx++;
    }
}

void clear_hud_layer(void) {
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(27);
    uint16_t i;
    for (i = 0; i < 32 * 32; i++) hud_map[i] = 0;
}

void clear_hud_rows(uint8_t start_y, uint8_t end_y) {
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(27);
    uint8_t y, x;
    for (y = start_y; y <= end_y; y++) {
        for (x = 0; x < 32; x++) {
            hud_map[y * 32 + x] = 0;
        }
    }
}

int8_t unit_at(uint8_t x, uint8_t y) {
    uint8_t i;
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].x == x && units[i].y == y) return i;
    }
    return -1;
}

int8_t city_at(uint8_t x, uint8_t y) {
    uint8_t i;
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].x == x && cities[i].y == y) return i;
    }
    return -1;
}

uint8_t count_cities(uint8_t owner) {
    uint8_t i, count = 0;
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == owner) count++;
    }
    return count;
}

uint8_t count_units(uint8_t owner, uint8_t type_filter) {
    uint8_t i, count = 0;
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].owner == owner) {
            if (type_filter == 0 || units[i].type == type_filter) count++;
        }
    }
    return count;
}

void hide_all_sprites(void) {
    uint8_t i;
    for (i = 0; i < 64; i++) OAM[i].attr0 = OBJ_DISABLE;
}

void set_bg1_tile(uint8_t tx, uint8_t ty, uint16_t entry) {
    uint8_t sb = 28 + ((ty >> 5) * 2) + (tx >> 5);
    uint16_t *map = (uint16_t *)SCREEN_BASE_BLOCK(sb);
    map[(ty & 31) * 32 + (tx & 31)] = entry;
}

void draw_meta_tile_pal(uint8_t tile_id, uint8_t pal_idx, uint8_t sx, uint8_t sy) {
    uint16_t base = TILE_OFFSET + (tile_id * 4);
    uint16_t pal = (uint16_t)pal_idx << 12;

    set_bg1_tile(sx,     sy,     base | pal);
    set_bg1_tile(sx + 1, sy,     (base + 1) | pal);
    set_bg1_tile(sx,     sy + 1, (base + 2) | pal);
    set_bg1_tile(sx + 1, sy + 1, (base + 3) | pal);
}

void reveal_area(uint8_t cx, uint8_t cy, uint8_t radius) {
    int8_t dx, dy;
    for (dy = -(int8_t)radius; dy <= (int8_t)radius; dy++) {
        for (dx = -(int8_t)radius; dx <= (int8_t)radius; dx++) {
            int8_t nx = (int8_t)cx + dx;
            int8_t ny = (int8_t)cy + dy;
            if (nx >= 0 && nx < cur_map_w && ny >= 0 && ny < cur_map_h) {
                fog[ny][nx] = FOG_VISIBLE;
            }
        }
    }
}

void update_fog_of_war(void) {
    uint8_t x, y, i;
    for (y = 0; y < cur_map_h; y++) {
        for (x = 0; x < cur_map_w; x++) {
            if (fog[y][x] == FOG_VISIBLE) fog[y][x] = FOG_EXPLORED;
        }
    }

    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == my_player_id) {
            reveal_area(cities[i].x, cities[i].y, 2);
        }
    }
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].owner == my_player_id) {
            uint8_t sight = (units[i].type == UNIT_ARCHER || units[i].type == UNIT_SCOUT) ? 2 : 1;
            reveal_area(units[i].x, units[i].y, sight);
        }
    }
}

void draw_map(void) {
    uint8_t x, y;
    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            if (x >= cur_map_w || y >= cur_map_h) {
                set_bg1_tile(x * 2,     y * 2,     0);
                set_bg1_tile(x * 2 + 1, y * 2,     0);
                set_bg1_tile(x * 2,     y * 2 + 1, 0);
                set_bg1_tile(x * 2 + 1, y * 2 + 1, 0);
            } else if (fog[y][x] == FOG_UNEXPLORED) {
                draw_meta_tile_pal(0, 15, x * 2, y * 2);
            } else if (fog[y][x] == FOG_EXPLORED) {
                uint8_t t = world[y][x];
                uint8_t dim_pal = (t >= 1 && t <= 7) ? (terrain_pal[t] + 7) : 15;
                draw_meta_tile_pal(t, dim_pal, x * 2, y * 2);
            } else {
                uint8_t t = world[y][x];
                draw_meta_tile_pal(t, terrain_pal[t], x * 2, y * 2);
            }
        }
    }
}

void refresh_visibility_and_map(void) {
    update_fog_of_war();
    draw_map();
}

void update_camera(void) {
    if (cur_x < 7) cam_x = 0;
    else if (cur_x > cur_map_w - 8) cam_x = cur_map_w - VIEW_W;
    else cam_x = cur_x - 7;

    if (cur_y < 4) cam_y = 0;
    else if (cur_y > cur_map_h - 5) cam_y = cur_map_h - VIEW_H;
    else cam_y = cur_y - 4;

    if (ui_mode == 0) {
        REG_BG1HOFS = cam_x * 16;
        REG_BG1VOFS = (uint16_t)((int16_t)(cam_y * 16) - 16);
    } else {
        REG_BG1HOFS = 0;
        REG_BG1VOFS = 0;
    }
}

void set_oam_16x16(uint8_t idx, int16_t x, int16_t y, uint16_t tile, uint16_t pal) {
    if (x < -16 || x >= 240 || y < 16 || y >= 160) {
        OAM[idx].attr0 = OBJ_DISABLE;
        return;
    }
    OAM[idx].attr0 = OBJ_Y(y) | OBJ_16_COLOR | OBJ_SQUARE;
    OAM[idx].attr1 = OBJ_X(x) | OBJ_SIZE(Sprite_16x16);
    OAM[idx].attr2 = OBJ_CHAR(tile) | OBJ_PALETTE(pal) | OBJ_PRIORITY(1);
}

void update_sprites(void) {
    uint8_t i;
    if (ui_mode != 0) {
        hide_all_sprites();
        return;
    }

    int16_t sx = ((int16_t)cur_x - cam_x) * 16;
    int16_t sy = ((int16_t)cur_y - cam_y) * 16 + 16;
    set_oam_16x16(0, sx, sy, 0, 0);

    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active) {
            if (units[i].owner != my_player_id && fog[units[i].y][units[i].x] != FOG_VISIBLE) {
                OAM[i + 1].attr0 = OBJ_DISABLE;
                continue;
            }
            uint16_t tile;
            if (units[i].owner == 1) {
                tile = units[i].type * 4;
            } else {
                if (units[i].type == UNIT_WARRIOR) tile = 36;
                else tile = units[i].type * 4;
            }
            uint16_t pal = (units[i].owner == 1) ? 1 : 2;
            int16_t ux = ((int16_t)units[i].x - cam_x) * 16;
            int16_t uy = ((int16_t)units[i].y - cam_y) * 16 + 16;
            set_oam_16x16(i + 1, ux, uy, tile, pal);
        } else {
            OAM[i + 1].attr0 = OBJ_DISABLE;
        }
    }
}

uint8_t get_unit_attack(uint8_t actor_id, uint8_t type, uint8_t target_tile) {
    uint8_t enemy_city_tile = (actor_id == 1) ? 6 : 5;
    uint8_t actor_civ = get_owner_civ(actor_id);
    uint8_t actor_tech = tech_unlocked[actor_id];
    uint8_t atk = 2;

    if (type == UNIT_SCOUT) atk = 1;
    else if (type == UNIT_WARRIOR || type == UNIT_ARCHER) atk = 2;
    else if (type == UNIT_HORSEMAN || type == UNIT_SWORDSMAN) atk = 3;
    else if (type == UNIT_CATAPULT || type == UNIT_KNIGHT) atk = 4;

    if (is_combat_unit(type) && actor_tech >= 4) atk++;
    if ((type == UNIT_WARRIOR || type == UNIT_SWORDSMAN) && actor_civ == CIV_ROME) atk++;
    if (actor_civ == CIV_VIKINGS && is_combat_unit(type)) atk++;
    if (type == UNIT_CATAPULT && target_tile == enemy_city_tile) atk++;

    return atk;
}

void draw_tile_inspector(void) {
    int8_t hover_u = unit_at(cur_x, cur_y);
    int8_t hover_c = city_at(cur_x, cur_y);
    uint8_t tile_fog = fog[cur_y][cur_x];
    uint8_t t = world[cur_y][cur_x];
    char line15[48];
    char line16[48];
    char line17[48];
    char line18[48];

    if (tile_fog == FOG_UNEXPLORED) {
        sprintf(line15, "UNCHARTED TERRITORY (%u,%u)", cur_x, cur_y);
        sprintf(line16, "MOVE UNITS NEARBY TO EXPLORE");
        sprintf(line17, "HIDDEN TERRAIN & ENEMY FORCES");
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    } else if (hover_u != -1 && (units[hover_u].owner == my_player_id || tile_fog == FOG_VISIBLE)) {
        Unit *u = &units[hover_u];
        uint8_t u_atk = get_unit_attack(u->owner, u->type, 1);
        uint8_t u_rng = (u->type == UNIT_ARCHER || u->type == UNIT_CATAPULT) ? 2 : 1;
        const char *side = (u->owner == my_player_id) ? "YOU" : (link_mode ? "P2" : "AI");
        sprintf(line15, "%s (%s)  HP:%u/%u", get_unit_name(u->type), side, u->hp, u->max_hp);
        sprintf(line16, "ATK:%u  MOVES:%u/%u  RNG:%u", u_atk, u->moves, get_unit_max_moves(u->type), u_rng);
        sprintf(line17, "%s", get_unit_desc(u->type));
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    } else if (t == 5 || t == 6) {
        uint8_t is_mine = ((my_player_id == 1 && t == 5) || (my_player_id == 2 && t == 6));
        uint8_t b = (hover_c != -1) ? cities[hover_c].buildings : 0;
        sprintf(line15, "%s (%u,%u) %s%s%s", is_mine ? "YOUR CITY" : "ENEMY CITADEL",
                cur_x, cur_y,
                (b & BLDG_LIBRARY) ? "L" : "",
                (b & BLDG_GRANARY) ? "G" : "",
                (b & BLDG_WALLS)   ? "W" : "");
        sprintf(line16, "BASE YIELD: +4 PROD  +4 SCI");
        sprintf(line17, is_mine ? "PRESS B TO BUILD UNITS/BLDGS" : "CAPTURE ALL CITADELS TO WIN");
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    } else if (t == 1) {
        sprintf(line15, "PLAINS (%u,%u)", cur_x, cur_y);
        sprintf(line16, "OPEN GRASSLAND TERRAIN");
        sprintf(line17, "IDEAL FOR FOUNDING NEW CITIES");
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    } else if (t == 2) {
        sprintf(line15, "DEEP FOREST (%u,%u)", cur_x, cur_y);
        sprintf(line16, "CITY BONUS: +2 PROD PER TURN");
        sprintf(line17, "GIVES +2 PROD TO ADJ CITIES");
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    } else if (t == 3) {
        sprintf(line15, "ALPINE MOUNTAIN (%u,%u)", cur_x, cur_y);
        sprintf(line16, "CITY BONUS: +3 SCI PER TURN");
        sprintf(line17, "GIVES +3 SCI TO ADJ CITIES");
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    } else if (t == 4) {
        sprintf(line15, "OCEAN WATER (%u,%u)", cur_x, cur_y);
        sprintf(line16, "IMPASSABLE WITHOUT SAILING");
        sprintf(line17, "RESEARCH SAILING (T2) TO CROSS");
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    } else {
        sprintf(line15, "ANCIENT RUINS (%u,%u)", cur_x, cur_y);
        sprintf(line16, "REWARD: +10 SCI & +5 PROD");
        sprintf(line17, "MOVE ANY UNIT ONTO TILE");
        sprintf(line18, "R OR B: CLOSE INSPECTOR");
    }

    line15[30] = '\0';
    line16[30] = '\0';
    line17[30] = '\0';
    line18[30] = '\0';

    print_banner_at(0, 15, line15, 50);
    print_banner_at(0, 16, line16, 48);
    print_banner_at(0, 17, line17, 48);
    print_banner_at(0, 18, line18, 49);
    print_banner_at(0, 19, "", 48);
}

void draw_title_screen(void) {
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(5, 1,  "====================");
    print_at(5, 2,  "*    POCKET CIV    *");
    print_at(5, 3,  "====================");

    if (has_save_file) {
        print_at(6, 5,  (menu_idx == 0) ? "> CONTINUE GAME" : "  CONTINUE GAME");
        sprintf(buf, "(%s %UX%U T%u)", civ_names[saved_civ_preview],
                map_dims[saved_size_preview], map_dims[saved_size_preview], saved_turn_preview);
        print_at(7, 6, buf);

        print_at(6, 8,  (menu_idx == 1) ? "> 1P CAMPAIGN" : "  1P CAMPAIGN");
        print_at(6, 10, (menu_idx == 2) ? "> 2P LINK BATTLE" : "  2P LINK BATTLE");
        print_at(6, 12, (menu_idx == 3) ? "> TUTORIAL" : "  TUTORIAL");
        print_at(6, 14, (menu_idx == 4) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                        : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
        print_at(6, 16, (menu_idx == 5) ? "> HOW TO PLAY" : "  HOW TO PLAY");
    } else {
        print_at(6, 6,  (menu_idx == 0) ? "> 1P CAMPAIGN" : "  1P CAMPAIGN");
        print_at(6, 8,  (menu_idx == 1) ? "> 2P LINK BATTLE" : "  2P LINK BATTLE");
        print_at(6, 10, (menu_idx == 2) ? "> TUTORIAL" : "  TUTORIAL");
        print_at(6, 12, (menu_idx == 3) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                        : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
        print_at(6, 14, (menu_idx == 4) ? "> HOW TO PLAY" : "  HOW TO PLAY");
    }

    print_at(4, 18, "LINKBOY MULTI-PLAY READY");
}

void draw_civ_select_screen(void) {
    uint8_t c;
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(3, 1, link_mode ? "== 2P SELECT CIVILIZATION ==" : "=== SELECT CIVILIZATION ===");

    for (c = 0; c < NUM_CIVS; c++) {
        uint8_t y = 3 + c * 3;
        sprintf(buf, "%c%s", (menu_idx == c) ? '>' : ' ', civ_titles[c]);
        print_at(2, y, buf);
        print_at(5, y + 1, civ_bonus1[c]);
    }

    sprintf(buf, "BONUS 2: %s", civ_bonus2[menu_idx]);
    print_at(2, 16, buf);
    print_at(2, 18, link_mode ? "A:LINK LOBBY    B:BACK TO MENU" : "A:NEXT SETUP    B:BACK TO MENU");
}

void draw_setup_screen(void) {
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(4, 1, "===== WORLD SETUP =====");
    sprintf(buf, "CIVILIZATION: %s", civ_names[player_civ]);
    print_at(4, 3, buf);

    sprintf(buf, "%cMAP SIZE: %s", (menu_idx == 0) ? '>' : ' ', map_size_names[map_size_idx]);
    print_at(2, 5, buf);
    if (map_size_idx == 0) print_at(4, 6, "2 AI CITADELS / FAST GAME");
    else if (map_size_idx == 1) print_at(4, 6, "3 AI CITADELS / BALANCED");
    else print_at(4, 6, "4 AI CITADELS / EPIC WAR");

    sprintf(buf, "%cDIFFICULTY: %s", (menu_idx == 1) ? '>' : ' ', hard_mode ? "HARD  " : "NORMAL");
    print_at(2, 8, buf);
    print_at(4, 9, hard_mode ? "STRONGER AI UNITS & PROD" : "STANDARD AI OPPONENT");

    sprintf(buf, "%cGAME PACE: %s", (menu_idx == 2) ? '>' : ' ', game_pace_names[game_pace]);
    print_at(2, 11, buf);
    print_at(4, 12, game_pace_descs[game_pace]);

    print_at(2, 15, (menu_idx == 3) ? "> LAUNCH CAMPAIGN!" : "  LAUNCH CAMPAIGN!");

    print_at(2, 18, "L/R OR A:CHANGE   B:CIV SELECT");
}

void draw_link_lobby(void) {
    char buf[48];
    uint16_t sio = REG_SIOCNT_MP;
    uint8_t is_host = ((sio & 0x0004) == 0);
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(3, 1, "=== LINKBOY MULTIPLAYER ===");
    sprintf(buf, "ROLE: %s", is_host ? "PLAYER 1 (HOST / BLUE)" : "PLAYER 2 (CLIENT / RED)");
    print_at(2, 3, buf);

    sprintf(buf, "YOUR CIV: %s", civ_names[player_civ]);
    print_at(2, 5, buf);

    if (is_host) {
        sprintf(buf, "MAP: %s (L/R)", map_size_names[map_size_idx]);
        print_at(2, 7, buf);
        sprintf(buf, "PACE: %s (SEL)", game_pace_names[game_pace]);
        print_at(2, 8, buf);
        if (peer_ready) {
            sprintf(buf, "P2 JOINED! (%s)", civ_names[peer_civ]);
            print_at(2, 11, buf);
            print_at(2, 13, "PRESS A TO LAUNCH MATCH!");
        } else {
            print_at(2, 11, "WAITING FOR PLAYER 2...");
            print_at(2, 12, "OPEN LINK IN LINKBOY MENU");
        }
    } else {
        if (peer_ready) {
            sprintf(buf, "HOST P1: %s (%UX%U)", civ_names[peer_civ],
                    map_dims[map_size_idx], map_dims[map_size_idx]);
            print_at(2, 7, buf);
            sprintf(buf, "PACE: %s", game_pace_names[game_pace]);
            print_at(2, 8, buf);
            print_at(2, 11, "CONNECTED! WAITING FOR");
            print_at(2, 12, "HOST TO PRESS A...");
        } else {
            print_at(2, 9, "SEARCHING FOR HOST P1...");
            print_at(2, 11, "CONNECT VIA LINKBOY NOW");
        }
    }

    print_at(2, 17, "B: CANCEL LINK");
}

void draw_pause_menu(void) {
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(5, 2, "===== SYSTEM MENU =====");
    if (tutorial_mode) {
        sprintf(buf, "TUTORIAL STEP %u/7", tut_step);
    } else {
        sprintf(buf, "%s  TURN %u  (%UX%U)", civ_names[player_civ], turn, cur_map_w, cur_map_h);
    }
    print_at(4, 4, buf);

    print_at(6, 7,  (menu_idx == 0) ? "> RESUME GAME" : "  RESUME GAME");
    if (!link_mode && !tutorial_mode) {
        print_at(6, 9,  (menu_idx == 1) ? "> SAVE GAME TO SRAM" : "  SAVE GAME TO SRAM");
        print_at(6, 11, (menu_idx == 2) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                        : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
        print_at(6, 13, (menu_idx == 3) ? "> SAVE & QUIT TO TITLE" : "  SAVE & QUIT TO TITLE");
    } else {
        print_at(6, 9,  (menu_idx == 1) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                        : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
        print_at(6, 11, (menu_idx == 2) ? "> EXIT TO TITLE" : "  EXIT TO TITLE");
    }

    print_at(4, 17, "A:SELECT       B:BACK TO MAP");
}

void draw_help_screen(void) {
    clear_hud_layer();
    print_at(3, 2,  "====== HOW TO PLAY ======");
    print_at(3, 4,  "A: SELECT / MOVE / ATTACK");
    print_at(3, 5,  "B ON SETTLER: FOUND CITY");
    print_at(3, 6,  "B ON CITY: UNITS/BUILDINGS");
    print_at(3, 7,  "R: INSPECT TILE/UNIT INFO");
    print_at(3, 8,  "SELECT: TECH   L: SYSTEM MENU");
    print_at(3, 9,  "START: END TURN");

    print_at(3, 11, "-FAST CAVALRY & SCOUTS-");
    print_at(3, 12, "SCOUT/HORSE/KNIGHT MOVE 2!");
    print_at(3, 13, "ARCHER & CATAPULT RANGE 2!");
    print_at(3, 14, "2P LINKBOY MULTIPLAYER READY");

    print_at(3, 17, "PRESS B TO RETURN");
}

void draw_hud(void) {
    int8_t hover_u = unit_at(cur_x, cur_y);
    uint8_t enemy_id = (my_player_id == 1) ? 2 : 1;
    uint8_t enemy_cities = count_cities(enemy_id);
    uint8_t tile_fog = fog[cur_y][cur_x];
    char line0[48];
    char line1[48];

    if (tutorial_mode) {
        sprintf(line0, "TUTORIAL %u/7  P:%u S:%u (%u,%u)", tut_step, prod[1], science[1], cur_x, cur_y);
    } else {
        sprintf(line0, "T%u P%u S%u %s:%u (%u,%u)", turn, prod[my_player_id], science[my_player_id],
                link_mode ? "P2" : "AI", enemy_cities, cur_x, cur_y);
    }
    line0[30] = '\0';
    print_banner_at(0, 0, line0, 48);

    if (tutorial_mode) {
        if (tut_step == 1) {
            print_banner_at(0, 1, "1.PRESS B ON SETTLER=FOUND CTY", 49);
        } else if (tut_step == 2) {
            print_banner_at(0, 1, "2.MOVE TO RUINS & PRESS R:INFO", 49);
        } else if (tut_step == 3) {
            print_banner_at(0, 1, "3.A:SELECT SCOUT -> A:ON RUINS", 49);
        } else if (tut_step == 4) {
            print_banner_at(0, 1, "4.SELECT:TECH -> A:ARCHERY", 49);
        } else if (tut_step == 5) {
            print_banner_at(0, 1, "5.B ON CITY -> BUILD ARCHER", 49);
        } else if (tut_step == 6) {
            print_banner_at(0, 1, "6.PRESS START TO END TURN", 49);
        } else if (tut_step == 7) {
            print_banner_at(0, 1, "7.SELECT UNIT (A) & BEAT FOE!", 49);
        } else {
            print_banner_at(0, 1, "TUTORIAL DONE! START=MAIN MENU", 49);
        }
    } else if (game_over == 1) {
        print_banner_at(0, 1, "DOMINATION WIN! START=MENU", 49);
    } else if (game_over == 3) {
        print_banner_at(0, 1, "SCIENCE VICTORY! START=MENU", 49);
    } else if (game_over == 2) {
        print_banner_at(0, 1, "DEFEAT! PRESS START TO MENU", 49);
    } else if (link_mode && active_turn_id != my_player_id) {
        print_banner_at(0, 1, "OPPONENT TURN... WATCHING LINK", 49);
    } else if (event_msg == 1) {
        print_banner_at(0, 1, "RUINS EXPLORED! +10S +5P!", 49);
    } else if (event_msg == 2) {
        print_banner_at(0, 1, "NEW CITY FOUNDED!", 49);
    } else if (event_msg == 3) {
        print_banner_at(0, 1, "ENEMY CITADEL CAPTURED!", 49);
    } else if (event_msg == 4) {
        print_banner_at(0, 1, "ENEMY FOUNDED A NEW CITADEL!", 49);
    } else if (event_msg == 5) {
        sprintf(line1, "%s VS %s (%UX%U)!", civ_names[player_civ],
                civ_names[link_mode ? peer_civ : ai_civ], cur_map_w, cur_map_h);
        line1[30] = '\0';
        print_banner_at(0, 1, line1, 49);
    } else if (event_msg == 6) {
        print_banner_at(0, 1, "CAMPAIGN LOADED FROM SRAM!", 49);
    } else if (event_msg == 7) {
        print_banner_at(0, 1, "GAME SAVED TO SRAM!", 49);
    } else if (selected_unit != -1) {
        Unit *u = &units[selected_unit];
        if (u->type == UNIT_SETTLER) {
            sprintf(line1, "SETTLER HP:%u/%u B:CITY R:INFO", u->hp, u->max_hp);
        } else {
            sprintf(line1, "%s HP:%u/%u MV:%u R:INFO", get_unit_name(u->type), u->hp, u->max_hp, u->moves);
        }
        line1[30] = '\0';
        print_banner_at(0, 1, line1, 49);
    } else if (tile_fog == FOG_UNEXPLORED) {
        print_banner_at(0, 1, "FOG OF WAR        R:INSPECT", 49);
    } else if (hover_u != -1 && units[hover_u].owner == my_player_id) {
        Unit *hu = &units[hover_u];
        if (hu->type == UNIT_SETTLER) {
            sprintf(line1, "SETTLER HP:%u/%u B:CITY R:INFO", hu->hp, hu->max_hp);
        } else {
            sprintf(line1, "%s HP:%u/%u MV:%u R:INFO", get_unit_name(hu->type), hu->hp, hu->max_hp, hu->moves);
        }
        line1[30] = '\0';
        print_banner_at(0, 1, line1, 49);
    } else if (hover_u != -1 && units[hover_u].owner == enemy_id && tile_fog == FOG_VISIBLE) {
        Unit *eu = &units[hover_u];
        sprintf(line1, "ENEMY %s HP:%u/%u R:INFO", get_unit_name(eu->type), eu->hp, eu->max_hp);
        line1[30] = '\0';
        print_banner_at(0, 1, line1, 49);
    } else if ((my_player_id == 1 && world[cur_y][cur_x] == 5) ||
               (my_player_id == 2 && world[cur_y][cur_x] == 6)) {
        print_banner_at(0, 1, "CITY: B=BUILD R:INFO SEL:TECH", 49);
    } else if ((my_player_id == 1 && world[cur_y][cur_x] == 6) ||
               (my_player_id == 2 && world[cur_y][cur_x] == 5)) {
        print_banner_at(0, 1, "ENEMY CITY        R:INSPECT", 49);
    } else if (world[cur_y][cur_x] == 7) {
        print_banner_at(0, 1, "RUINS (+10S/+5P)  R:INSPECT", 49);
    } else if (world[cur_y][cur_x] == 3) {
        print_banner_at(0, 1, "MOUNTAIN (+3 SCI) R:INSPECT", 49);
    } else if (world[cur_y][cur_x] == 2) {
        print_banner_at(0, 1, "FOREST (+2 PROD)  R:INSPECT", 49);
    } else {
        print_banner_at(0, 1, "A:SEL R:INFO SEL:TECH L:MENU", 49);
    }

    if (inspect_open) {
        draw_tile_inspector();
    } else {
        clear_hud_rows(15, 19);
    }
}

void draw_tech_menu(void) {
    char buf[48];
    uint8_t row_idx, t;
    uint8_t my_tech = tech_unlocked[my_player_id];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    sprintf(buf, "%s TECH TREE (1-6)", civ_names[player_civ]);
    print_at(3, 1, buf);
    sprintf(buf, "SCIENCE: %u   TIER: %u/6", science[my_player_id], my_tech);
    print_at(3, 2, buf);

    for (row_idx = 0; row_idx < 4; row_idx++) {
        t = tech_scroll + row_idx;
        if (t >= NUM_TECHS) break;
        uint8_t y = 4 + row_idx * 3;
        uint16_t t_cost = get_tech_cost(t);
        sprintf(buf, "%c%s (%uS) %s", (menu_idx == t) ? '>' : ' ',
                tech_labels[t], t_cost, (my_tech > t) ? "[DONE]" : "");
        print_at(2, y, buf);
        print_at(5, y + 1, tech_descs[t]);
    }

    print_at(2, 17, "UP/DN:SCROLL  A:RESEARCH B:MAP");
}

void draw_city_menu(void) {
    int8_t c_idx = city_at(cur_x, cur_y);
    uint8_t bldgs = (c_idx != -1) ? cities[c_idx].buildings : 0;
    uint8_t my_tech = tech_unlocked[my_player_id];
    uint8_t lib_sci = ((my_tech >= 5) ? 6 : 4) + ((player_civ == CIV_GREECE) ? 2 : 0);

    uint8_t inf_hp_b = ((my_tech >= 4) ? 1 : 0) + ((player_civ == CIV_ROME) ? 1 : 0);
    uint8_t inf_atk_b = ((my_tech >= 4) ? 1 : 0) + ((player_civ == CIV_ROME) ? 1 : 0)
                      + ((player_civ == CIV_VIKINGS) ? 1 : 0);
    uint8_t all_hp_b = (my_tech >= 4) ? 1 : 0;
    uint8_t all_atk_b = ((my_tech >= 4) ? 1 : 0) + ((player_civ == CIV_VIKINGS) ? 1 : 0);

    char item_line[48];
    char desc_line[48];
    char buf[48];
    uint8_t row_idx, item;

    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    sprintf(buf, "%s CITY (PROD: %u)", civ_names[player_civ], prod[my_player_id]);
    print_at(3, 1, buf);

    if (city_tab == 0) {
        print_at(2, 3, ">[1. UNITS]    2. BUILDINGS");
        for (row_idx = 0; row_idx < 4; row_idx++) {
            item = city_scroll + row_idx;
            if (item >= NUM_UNIT_BUILD_ITEMS) break;
            uint8_t y = 5 + row_idx * 3;
            uint16_t u_cost = get_unit_prod_cost(item, player_civ);

            if (item == 0) {
                sprintf(item_line, "%c1. SCOUT     (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                sprintf(desc_line, "HP:%u ATK:%u MV:2 SIGHT:2", 2 + all_hp_b, 1 + all_atk_b);
            } else if (item == 1) {
                sprintf(item_line, "%c2. WARRIOR   (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                sprintf(desc_line, "HP:%u ATK:%u MV:1", 3 + inf_hp_b, 2 + inf_atk_b);
            } else if (item == 2) {
                sprintf(item_line, "%c3. ARCHER    (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                if (my_tech >= 1) sprintf(desc_line, "HP:%u ATK:%u RNG:2", 2 + all_hp_b, 2 + all_atk_b);
                else sprintf(desc_line, "REQUIRES ARCHERY (T1)");
            } else if (item == 3) {
                sprintf(item_line, "%c4. HORSEMAN  (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                if (my_tech >= 1) sprintf(desc_line, "HP:%u ATK:%u MV:2 CAVALRY", 3 + all_hp_b, 3 + all_atk_b);
                else sprintf(desc_line, "REQUIRES ARCHERY (T1)");
            } else if (item == 4) {
                sprintf(item_line, "%c5. SETTLER   (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                sprintf(desc_line, "FOUNDS A NEW CITY");
            } else if (item == 5) {
                sprintf(item_line, "%c6. SWORDSMAN (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                if (my_tech >= 4) sprintf(desc_line, "HP:%u ATK:%u HEAVY INF", 3 + inf_hp_b, 3 + inf_atk_b);
                else sprintf(desc_line, "REQUIRES IRONWRK (T4)");
            } else if (item == 6) {
                sprintf(item_line, "%c7. CATAPULT  (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                if (my_tech >= 5) sprintf(desc_line, "HP:%u ATK:%u RNG:2 SIEGE", 3 + all_hp_b, 4 + all_atk_b);
                else sprintf(desc_line, "REQUIRES MATH (T5)");
            } else {
                sprintf(item_line, "%c8. KNIGHT    (%uP)", (menu_idx == item) ? '>' : ' ', u_cost);
                if (my_tech >= 5) sprintf(desc_line, "HP:%u ATK:%u MV:2 HVY CAV", 4 + all_hp_b, 4 + all_atk_b);
                else sprintf(desc_line, "REQUIRES MATH (T5)");
            }

            print_at(2, y, item_line);
            print_at(5, y + 1, desc_line);
        }
    } else {
        print_at(2, 3, " 1. UNITS    >[2. BUILDINGS]");
        for (row_idx = 0; row_idx < NUM_BLDG_BUILD_ITEMS; row_idx++) {
            uint8_t y = 5 + row_idx * 3;
            uint16_t b_cost = get_bldg_prod_cost(row_idx);
            if (row_idx == 0) {
                sprintf(item_line, "%c1. LIBRARY  (%uP) %s", (menu_idx == 0) ? '>' : ' ',
                        b_cost, (bldgs & BLDG_LIBRARY) ? "[DONE]" : "");
                sprintf(desc_line, "+%u SCIENCE PER TURN", lib_sci);
            } else if (row_idx == 1) {
                sprintf(item_line, "%c2. GRANARY  (%uP) %s", (menu_idx == 1) ? '>' : ' ',
                        b_cost, (bldgs & BLDG_GRANARY) ? "[DONE]" : "");
                sprintf(desc_line, "+2 PRODUCTION PER TURN");
            } else {
                sprintf(item_line, "%c3. WALLS    (%uP) %s", (menu_idx == 2) ? '>' : ' ',
                        b_cost, (bldgs & BLDG_WALLS) ? "[DONE]" : "");
                sprintf(desc_line, "+1 CITY DEFENSE & HEAL");
            }
            print_at(2, y, item_line);
            print_at(5, y + 1, desc_line);
        }
    }

    print_at(1, 18, "L/R:TAB  U/D:MOVE  A:BUILD B:MAP");
}

uint8_t found_city(uint8_t owner, uint8_t x, uint8_t y) {
    uint8_t i;
    if (world[y][x] == 4 || world[y][x] == 5 || world[y][x] == 6) return 0;
    for (i = 0; i < MAX_CITIES; i++) {
        if (!cities[i].active) {
            cities[i].active = 1;
            cities[i].owner = owner;
            cities[i].x = x;
            cities[i].y = y;
            cities[i].buildings = 0;
            world[y][x] = (owner == 1) ? 5 : 6;
            return 1;
        }
    }
    return 0;
}

void spawn_unit(uint8_t owner, uint8_t type, uint8_t x, uint8_t y) {
    uint8_t i;
    uint8_t owner_civ = get_owner_civ(owner);
    uint8_t owner_tech = tech_unlocked[owner];
    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) {
            units[i].active = 1;
            units[i].owner = owner;
            units[i].type = type;
            units[i].x = x;
            units[i].y = y;
            units[i].moves = get_unit_max_moves(type);
            units[i].dest_x = x;
            units[i].dest_y = y;

            uint8_t base_hp = 2;
            if (type == UNIT_SETTLER) base_hp = 2;
            else if (type == UNIT_SCOUT) base_hp = 2;
            else if (type == UNIT_WARRIOR) base_hp = 3;
            else if (type == UNIT_ARCHER) base_hp = 2;
            else if (type == UNIT_HORSEMAN) base_hp = 3;
            else if (type == UNIT_SWORDSMAN) base_hp = 3;
            else if (type == UNIT_CATAPULT) base_hp = 3;
            else if (type == UNIT_KNIGHT) base_hp = 4;

            if (link_mode || owner == 1) {
                uint8_t tech_bonus = (type != UNIT_SETTLER && owner_tech >= 4) ? 1 : 0;
                uint8_t rome_bonus = (owner_civ == CIV_ROME &&
                                     (type == UNIT_WARRIOR || type == UNIT_SWORDSMAN)) ? 1 : 0;
                units[i].max_hp = base_hp + tech_bonus + rome_bonus;
            } else {
                uint8_t ai_rome_bonus = (ai_civ == CIV_ROME &&
                                        (type == UNIT_WARRIOR || type == UNIT_SWORDSMAN)) ? 1 : 0;
                uint8_t ai_hard_bonus = (type != UNIT_SETTLER && hard_mode) ? 1 : 0;
                units[i].max_hp = base_hp + ai_hard_bonus + ai_rome_bonus;
            }
            units[i].hp = units[i].max_hp;
            break;
        }
    }
}

uint8_t find_ai_city_site(uint8_t sx, uint8_t sy, uint8_t *out_x, uint8_t *out_y) {
    uint8_t x, y, c, best_dist = 255, found = 0;
    for (y = 1; y < cur_map_h - 1; y++) {
        for (x = 1; x < cur_map_w - 1; x++) {
            uint8_t t = world[y][x];
            if (t != 1 && t != 2) continue;
            if (unit_at(x, y) != -1) continue;

            uint8_t too_close = 0;
            for (c = 0; c < MAX_CITIES; c++) {
                if (cities[c].active) {
                    uint8_t cd = iabs((int8_t)cities[c].x - (int8_t)x) +
                                 iabs((int8_t)cities[c].y - (int8_t)y);
                    if (cd < 4) { too_close = 1; break; }
                }
            }
            if (too_close) continue;

            uint8_t d = iabs((int8_t)sx - (int8_t)x) + iabs((int8_t)sy - (int8_t)y);
            if (d < best_dist) {
                best_dist = d;
                *out_x = x;
                *out_y = y;
                found = 1;
            }
        }
    }
    return found;
}

uint8_t get_city_defense_bonus(uint8_t owner, uint8_t x, uint8_t y) {
    int8_t c_idx = city_at(x, y);
    uint8_t owner_civ = get_owner_civ(owner);
    uint8_t def = ((tech_unlocked[owner] >= 3) ? 1 : 0) + ((owner_civ == CIV_EGYPT) ? 1 : 0);
    if (c_idx != -1 && (cities[c_idx].buildings & BLDG_WALLS)) def += 1;
    return def;
}

void ai_step_toward(uint8_t u_idx, uint8_t tx, uint8_t ty, uint8_t can_sail, uint8_t allow_attack, uint8_t ai_atk) {
    int8_t dx, dy;
    uint8_t ux = units[u_idx].x;
    uint8_t uy = units[u_idx].y;
    uint16_t best_score = 0xFFFF;
    uint8_t best_x = ux, best_y = uy, found_step = 0;

    if (allow_attack) {
        for (dy = -1; dy <= 1; dy++) {
            for (dx = -1; dx <= 1; dx++) {
                if (dx == 0 && dy == 0) continue;
                int8_t nx = (int8_t)ux + dx;
                int8_t ny = (int8_t)uy + dy;
                if (nx < 0 || nx >= cur_map_w || ny < 0 || ny >= cur_map_h) continue;
                if (world[ny][nx] == 4 && !can_sail) continue;

                int8_t target = unit_at((uint8_t)nx, (uint8_t)ny);
                if (target != -1 && units[target].owner == 1) {
                    uint8_t dmg = ai_atk;
                    if (world[ny][nx] == 5) {
                        uint8_t city_def = get_city_defense_bonus(1, (uint8_t)nx, (uint8_t)ny);
                        if (city_def > 0) dmg = (dmg > city_def) ? (dmg - city_def) : 1;
                    }
                    play_sfx(3);
                    if (units[target].hp <= dmg) units[target].active = 0;
                    else units[target].hp -= dmg;
                    units[u_idx].moves = 0;
                    return;
                }
                if (target == -1 && world[ny][nx] == 5) {
                    units[u_idx].x = (uint8_t)nx;
                    units[u_idx].y = (uint8_t)ny;
                    units[u_idx].moves = 0;
                    int8_t cap_c = city_at((uint8_t)nx, (uint8_t)ny);
                    if (cap_c != -1) {
                        cities[cap_c].owner = 2;
                        cities[cap_c].buildings = 0;
                    }
                    world[ny][nx] = 6;
                    event_msg = 3;
                    play_sfx(3);
                    if (count_cities(1) == 0) game_over = 2;
                    return;
                }
            }
        }
    }

    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int8_t nx = (int8_t)ux + dx;
            int8_t ny = (int8_t)uy + dy;
            if (nx < 0 || nx >= cur_map_w || ny < 0 || ny >= cur_map_h) continue;

            uint8_t tile = world[ny][nx];
            if (tile == 4 && !can_sail) continue;
            if (unit_at((uint8_t)nx, (uint8_t)ny) != -1) continue;

            uint8_t adx = iabs((int8_t)tx - nx);
            uint8_t ady = iabs((int8_t)ty - ny);
            uint8_t chebyshev = (adx > ady) ? adx : ady;
            uint16_t score = (uint16_t)chebyshev * 16 + (uint16_t)(adx + ady);

            if (tile == 6 && ((uint8_t)nx != tx || (uint8_t)ny != ty)) score += 4;

            if (score < best_score) {
                best_score = score;
                best_x = (uint8_t)nx;
                best_y = (uint8_t)ny;
                found_step = 1;
            }
        }
    }

    if (found_step) {
        units[u_idx].x = best_x;
        units[u_idx].y = best_y;
    }
    if (units[u_idx].moves > 0) units[u_idx].moves--;
}

void enter_map_mode(void) {
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | BG1_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;
    refresh_visibility_and_map();
    update_camera();
    draw_hud();
    update_sprites();
}

void check_ruins(uint8_t owner, uint8_t x, uint8_t y) {
    if (world[y][x] == 7) {
        world[y][x] = 1;
        science[owner] += 10;
        prod[owner] += 5;
        if (owner == my_player_id) {
            event_msg = 1;
            play_sfx(4);
            if (tutorial_mode && tut_step == 3) tut_step = 4;
        }
    }
}

void execute_unit_action(uint8_t actor_id, uint8_t u_idx, uint8_t tx, uint8_t ty) {
    if (u_idx >= MAX_UNITS || !units[u_idx].active) return;
    Unit *u = &units[u_idx];
    if (u->owner != actor_id || u->moves == 0) return;

    uint8_t enemy_id = (actor_id == 1) ? 2 : 1;
    uint8_t enemy_city_tile = (actor_id == 1) ? 6 : 5;
    uint8_t friendly_city_tile = (actor_id == 1) ? 5 : 6;
    uint8_t actor_tech = tech_unlocked[actor_id];

    int8_t target_u = unit_at(tx, ty);
    uint8_t dist_x = iabs((int8_t)tx - (int8_t)u->x);
    uint8_t dist_y = iabs((int8_t)ty - (int8_t)u->y);
    uint8_t max_dist = (dist_x > dist_y) ? dist_x : dist_y;
    uint8_t atk = get_unit_attack(actor_id, u->type, world[ty][tx]);

    if ((u->type == UNIT_ARCHER || u->type == UNIT_CATAPULT) &&
        max_dist >= 1 && max_dist <= 2 && target_u != -1 && units[target_u].owner == enemy_id) {
        if (units[target_u].hp <= atk) {
            units[target_u].active = 0;
            if (tutorial_mode && tut_step == 7) {
                tut_step = 8;
                game_over = 1;
            }
        } else {
            units[target_u].hp -= atk;
        }
        u->moves = 0;
        play_sfx(3);
    } else if (max_dist == 1) {
        uint8_t passable = (world[ty][tx] != 4 || actor_tech >= 2);
        if (passable) {
            if (target_u != -1 && units[target_u].owner == enemy_id) {
                uint8_t dmg = atk;
                if (world[ty][tx] == enemy_city_tile) {
                    uint8_t city_def = get_city_defense_bonus(enemy_id, tx, ty);
                    if (city_def > 0) dmg = (dmg > city_def) ? (dmg - city_def) : 1;
                }
                play_sfx(3);
                if (units[target_u].hp <= dmg) {
                    units[target_u].active = 0;
                    u->x = tx;
                    u->y = ty;
                    check_ruins(actor_id, tx, ty);
                    if (tutorial_mode && tut_step == 7) {
                        tut_step = 8;
                        game_over = 1;
                    }
                } else {
                    units[target_u].hp -= dmg;
                    if (u->hp > 1) u->hp -= 1;
                }
                u->moves = 0;
            } else if (target_u == -1) {
                u->x = tx;
                u->y = ty;
                if (u->moves > 0) u->moves--;
                if (actor_id == my_player_id) play_sfx(2);
                check_ruins(actor_id, tx, ty);
                if (world[ty][tx] == enemy_city_tile) {
                    int8_t cap_c = city_at(tx, ty);
                    if (cap_c != -1) {
                        cities[cap_c].owner = actor_id;
                        cities[cap_c].buildings = 0;
                    }
                    world[ty][tx] = friendly_city_tile;
                    u->moves = 0;
                    if (actor_id == my_player_id) {
                        event_msg = 3;
                        play_sfx(4);
                        if (count_cities(enemy_id) == 0) game_over = 1;
                    } else {
                        play_sfx(3);
                        if (count_cities(my_player_id) == 0) game_over = 2;
                    }
                }
            }
        }
    }
}

void execute_found_city(uint8_t actor_id, uint8_t u_idx) {
    if (u_idx >= MAX_UNITS || !units[u_idx].active) return;
    if (units[u_idx].owner != actor_id || units[u_idx].type != UNIT_SETTLER) return;
    if (found_city(actor_id, units[u_idx].x, units[u_idx].y)) {
        units[u_idx].active = 0;
        if (actor_id == my_player_id) {
            event_msg = 2;
            play_sfx(4);
            if (tutorial_mode && tut_step == 1) tut_step = 2;
        }
    }
}

// Encoded build_code:
// 0..7   = Units (Scout, Warrior, Archer, Horseman, Settler, Swordsman, Catapult, Knight)
// 16..18 = Buildings (16=Library, 17=Granary, 18=Walls)
void execute_city_build(uint8_t actor_id, uint8_t cx, uint8_t cy, uint8_t build_code) {
    int8_t c_idx = city_at(cx, cy);
    if (c_idx == -1 || cities[c_idx].owner != actor_id) return;
    uint8_t actor_civ = get_owner_civ(actor_id);
    uint8_t actor_tech = tech_unlocked[actor_id];

    if (build_code >= 16) {
        uint8_t bldg_idx = build_code - 16;
        uint16_t b_cost = get_bldg_prod_cost(bldg_idx);
        if (bldg_idx == 0 && prod[actor_id] >= b_cost && !(cities[c_idx].buildings & BLDG_LIBRARY)) {
            prod[actor_id] -= b_cost;
            cities[c_idx].buildings |= BLDG_LIBRARY;
        } else if (bldg_idx == 1 && prod[actor_id] >= b_cost && !(cities[c_idx].buildings & BLDG_GRANARY)) {
            prod[actor_id] -= b_cost;
            cities[c_idx].buildings |= BLDG_GRANARY;
        } else if (bldg_idx == 2 && prod[actor_id] >= b_cost && !(cities[c_idx].buildings & BLDG_WALLS)) {
            prod[actor_id] -= b_cost;
            cities[c_idx].buildings |= BLDG_WALLS;
        }
        return;
    }

    if (unit_at(cx, cy) != -1 || build_code >= NUM_UNIT_BUILD_ITEMS) return;

    uint16_t u_cost = get_unit_prod_cost(build_code, actor_civ);
    if (prod[actor_id] < u_cost) return;

    if (build_code == 0) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_SCOUT, cx, cy);
    } else if (build_code == 1) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_WARRIOR, cx, cy);
    } else if (build_code == 2 && actor_tech >= 1) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_ARCHER, cx, cy);
        if (tutorial_mode && tut_step == 5) tut_step = 6;
    } else if (build_code == 3 && actor_tech >= 1) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_HORSEMAN, cx, cy);
    } else if (build_code == 4) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_SETTLER, cx, cy);
    } else if (build_code == 5 && actor_tech >= 4) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_SWORDSMAN, cx, cy);
    } else if (build_code == 6 && actor_tech >= 5) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_CATAPULT, cx, cy);
    } else if (build_code == 7 && actor_tech >= 5) {
        prod[actor_id] -= u_cost; spawn_unit(actor_id, UNIT_KNIGHT, cx, cy);
    }
}

void execute_research_tech(uint8_t actor_id, uint8_t tech_idx) {
    uint8_t i;
    if (tech_idx != tech_unlocked[actor_id] || tech_idx >= NUM_TECHS) return;
    uint16_t t_cost = get_tech_cost(tech_idx);
    if (science[actor_id] < t_cost) return;

    science[actor_id] -= t_cost;
    tech_unlocked[actor_id]++;

    if (tutorial_mode && actor_id == 1 && tech_idx == 0 && tut_step == 4) {
        tut_step = 5;
    }

    if (tech_unlocked[actor_id] == 4) {
        for (i = 0; i < MAX_UNITS; i++) {
            if (units[i].active && units[i].owner == actor_id && is_combat_unit(units[i].type)) {
                units[i].max_hp++;
                units[i].hp++;
            }
        }
    }
    if (tech_unlocked[actor_id] == NUM_TECHS) {
        game_over = (actor_id == my_player_id) ? 3 : 2;
        ui_mode = 0;
    }
}

void collect_player_income(uint8_t owner) {
    uint8_t i;
    uint8_t civ = get_owner_civ(owner);
    uint8_t tech = tech_unlocked[owner];
    uint8_t masonry_bonus = (tech >= 3) ? 2 : 0;
    uint8_t civ_prod_bonus = (civ == CIV_ROME) ? 1 : ((civ == CIV_EGYPT) ? 3 : 0);
    uint8_t civ_sci_bonus = (civ == CIV_GREECE) ? 3 : 0;
    uint8_t lib_sci = ((tech >= 5) ? 6 : 4) + ((civ == CIV_GREECE) ? 2 : 0);
    uint8_t city_tile = (owner == 1) ? 5 : 6;

    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == owner) {
            uint8_t mtn_bonus = count_adj_terrain(cities[i].x, cities[i].y, 3) * 3;
            uint8_t for_bonus = count_adj_terrain(cities[i].x, cities[i].y, 2) * 2;
            uint8_t lib_bonus = (cities[i].buildings & BLDG_LIBRARY) ? lib_sci : 0;
            uint8_t gran_bonus = (cities[i].buildings & BLDG_GRANARY) ? 2 : 0;
            prod[owner] += 4 + for_bonus + masonry_bonus + civ_prod_bonus + gran_bonus;
            science[owner] += 4 + mtn_bonus + lib_bonus + civ_sci_bonus;
        }
    }
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].owner == owner) {
            units[i].moves = get_unit_max_moves(units[i].type);
            if (world[units[i].y][units[i].x] == city_tile && units[i].hp < units[i].max_hp) {
                int8_t c_idx = city_at(units[i].x, units[i].y);
                uint8_t heal = (c_idx != -1 && (cities[c_idx].buildings & BLDG_WALLS)) ? 2 : 1;
                units[i].hp += heal;
                if (units[i].hp > units[i].max_hp) units[i].hp = units[i].max_hp;
            }
        }
    }
}

void start_tutorial_game(void) {
    uint8_t x, y, i;

    link_mode = 0;
    tutorial_mode = 1;
    tut_step = 1;
    my_player_id = 1;
    active_turn_id = 1;
    player_civ = CIV_ROME;
    ai_civ = CIV_VIKINGS;
    hard_mode = 0;

    cur_map_w = 15;
    cur_map_h = 10;

    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            fog[y][x] = FOG_UNEXPLORED;
            if (x == 0 || y == 0 || x >= cur_map_w - 1 || y >= cur_map_h - 1) {
                world[y][x] = 4;
            } else {
                world[y][x] = 1;
            }
        }
    }

    // Hand-crafted tutorial features: Forest, Mountain, and Ancient Ruins
    world[2][4] = 2; // Forest (+2 Prod)
    world[4][4] = 3; // Mountain (+3 Sci)
    world[3][5] = 7; // Ancient Ruins (+10 Sci, +5 Prod)

    for (i = 0; i < MAX_UNITS; i++) units[i].active = 0;
    for (i = 0; i < MAX_CITIES; i++) cities[i].active = 0;

    selected_unit = -1;
    menu_idx = 0;
    turn = 1;
    tech_scroll = 0;
    city_tab = 0;
    city_scroll = 0;
    inspect_open = 0;
    game_over = 0;
    event_msg = 0;
    ui_mode = 0;

    prod[1] = 6;
    science[1] = 5;
    tech_unlocked[1] = 0;

    cur_x = 3;
    cur_y = 3;

    // Player starter units
    spawn_unit(1, UNIT_SETTLER, 3, 3);
    spawn_unit(1, UNIT_SCOUT, 4, 3);
    spawn_unit(1, UNIT_WARRIOR, 3, 4);

    // Weak tutorial enemy raider for final combat lesson
    spawn_unit(2, UNIT_WARRIOR, 6, 3);
    units[3].max_hp = 2;
    units[3].hp = 2;

    play_sfx(4);
    enter_map_mode();
}

void start_new_game(uint8_t is_multiplayer) {
    uint8_t i;

    tutorial_mode = 0;
    tut_step = 0;
    link_mode = is_multiplayer;
    cur_map_w = map_dims[map_size_idx];
    cur_map_h = map_dims[map_size_idx];

    if (link_mode) {
        rng_state = ((uint32_t)link_seed_hi << 16) | (uint32_t)link_seed_lo;
        generate_random_map(1);
    } else {
        my_player_id = 1;
        generate_random_map(0);
        uint8_t offset = 1 + rand_range(NUM_CIVS - 1);
        ai_civ = (player_civ + offset) % NUM_CIVS;
    }

    for (i = 0; i < MAX_UNITS; i++) units[i].active = 0;
    for (i = 0; i < MAX_CITIES; i++) cities[i].active = 0;

    selected_unit = -1;
    menu_idx = 0;
    turn = 1;
    active_turn_id = 1;
    tech_scroll = 0;
    city_tab = 0;
    city_scroll = 0;
    inspect_open = 0;
    game_over = 0;
    event_msg = 5;
    ui_mode = 0;

    uint8_t p1_civ = get_owner_civ(1);
    uint8_t p2_civ = get_owner_civ(2);

    prod[1] = (p1_civ == CIV_VIKINGS) ? 10 : 6;
    science[1] = 4;
    tech_unlocked[1] = (p1_civ == CIV_VIKINGS) ? 2 : 0;

    if (link_mode) {
        prod[2] = (p2_civ == CIV_VIKINGS) ? 10 : 6;
        science[2] = 4;
        tech_unlocked[2] = (p2_civ == CIV_VIKINGS) ? 2 : 0;

        spawn_unit(1, UNIT_SETTLER, 2, 3);
        spawn_unit(1, UNIT_WARRIOR, 3, 3);
        spawn_unit(1, UNIT_SCOUT, 2, 2);

        uint8_t p2x = cur_map_w - 3;
        uint8_t p2y = cur_map_h - 5;
        spawn_unit(2, UNIT_SETTLER, p2x, p2y);
        spawn_unit(2, UNIT_WARRIOR, p2x - 1, p2y - 1);
        spawn_unit(2, UNIT_SCOUT, p2x, p2y - 1);

        if (my_player_id == 1) {
            cur_x = 2; cur_y = 3;
        } else {
            cur_x = p2x; cur_y = p2y;
        }
    } else {
        cur_x = 2; cur_y = 3;
        prod[2] = (ai_civ == CIV_VIKINGS) ? 8 : 4;
        science[2] = 4;
        tech_unlocked[2] = 0;

        uint8_t c1x = cur_map_w - 3;
        uint8_t c1y = cur_map_h - 5;
        found_city(2, c1x, c1y);
        spawn_unit(2, UNIT_WARRIOR, c1x - 1, c1y - 1);

        uint8_t c2x = cur_map_w - 4;
        uint8_t c2y = 3;
        found_city(2, c2x, c2y);
        spawn_unit(2, UNIT_WARRIOR, c2x - 1, c2y);

        if (map_size_idx >= 1) {
            uint8_t c3x = 4;
            uint8_t c3y = cur_map_h - 4;
            found_city(2, c3x, c3y);
            spawn_unit(2, UNIT_WARRIOR, c3x, c3y - 1);
        }
        if (map_size_idx >= 2) {
            uint8_t c4x = cur_map_w / 2;
            uint8_t c4y = cur_map_h / 2;
            found_city(2, c4x, c4y);
            spawn_unit(2, UNIT_WARRIOR, c4x - 1, c4y);
        }

        spawn_unit(1, UNIT_SETTLER, 2, 3);
        spawn_unit(1, UNIT_WARRIOR, 3, 3);
        spawn_unit(1, UNIT_SCOUT, 2, 2);
    }

    play_sfx(4);
    enter_map_mode();
}

void end_turn_singleplayer(void) {
    uint8_t i, c, step;

    if (tutorial_mode) {
        turn++;
        event_msg = 0;
        play_sfx(2);
        collect_player_income(1);
        if (tut_step == 6) tut_step = 7;
        selected_unit = -1;
        refresh_visibility_and_map();
        draw_hud();
        update_sprites();
        return;
    }

    uint8_t ai_can_sail = (ai_civ == CIV_VIKINGS || turn >= 8);

    turn++;
    event_msg = 0;
    play_sfx(2);

    collect_player_income(1);

    uint8_t ai_city_count = count_cities(2);
    uint8_t ai_civ_prod = (ai_civ == CIV_ROME) ? 1 : ((ai_civ == CIV_EGYPT) ? 2 : 0);
    prod[2] += ai_city_count * ((hard_mode ? 4 : 3) + ai_civ_prod);

    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active || units[i].owner != 2) continue;
        units[i].moves = get_unit_max_moves(units[i].type);

        if (units[i].type == UNIT_SETTLER) {
            uint8_t gx = 0, gy = 0;
            if (find_ai_city_site(units[i].x, units[i].y, &gx, &gy)) {
                ai_step_toward(i, gx, gy, ai_can_sail, 0, 0);

                uint8_t t = world[units[i].y][units[i].x];
                if (t == 1 || t == 2) {
                    uint8_t too_close = 0;
                    for (c = 0; c < MAX_CITIES; c++) {
                        if (cities[c].active) {
                            uint8_t cd = iabs((int8_t)cities[c].x - (int8_t)units[i].x) +
                                         iabs((int8_t)cities[c].y - (int8_t)units[i].y);
                            if (cd < 4) { too_close = 1; break; }
                        }
                    }
                    if (!too_close && found_city(2, units[i].x, units[i].y)) {
                        uint8_t cx = units[i].x;
                        uint8_t cy = units[i].y;
                        units[i].active = 0;
                        if (fog[cy][cx] == FOG_VISIBLE) event_msg = 4;
                        play_sfx(3);
                    }
                }
            }
        } else {
            uint8_t unit_atk = (hard_mode ? 3 : 2)
                             + ((ai_civ == CIV_ROME || ai_civ == CIV_VIKINGS) ? 1 : 0);
            if (units[i].type == UNIT_HORSEMAN || units[i].type == UNIT_SWORDSMAN) unit_atk += 1;
            else if (units[i].type == UNIT_KNIGHT) unit_atk += 2;

            uint8_t max_steps = get_unit_max_moves(units[i].type);
            for (step = 0; step < max_steps; step++) {
                if (!units[i].active || units[i].moves == 0) break;

                uint8_t tx = 2, ty = 3, best_d = 255;
                for (c = 0; c < MAX_CITIES; c++) {
                    if (cities[c].active && cities[c].owner == 1) {
                        uint8_t d = iabs((int8_t)cities[c].x - (int8_t)units[i].x) +
                                    iabs((int8_t)cities[c].y - (int8_t)units[i].y);
                        if (d < best_d) {
                            best_d = d;
                            tx = cities[c].x;
                            ty = cities[c].y;
                        }
                    }
                }
                if (best_d == 255) {
                    for (c = 0; c < MAX_UNITS; c++) {
                        if (units[c].active && units[c].owner == 1) {
                            uint8_t d = iabs((int8_t)units[c].x - (int8_t)units[i].x) +
                                        iabs((int8_t)units[c].y - (int8_t)units[i].y);
                            if (d < best_d) {
                                best_d = d;
                                tx = units[c].x;
                                ty = units[c].y;
                            }
                        }
                    }
                }

                ai_step_toward(i, tx, ty, ai_can_sail, 1, unit_atk);
            }
        }
    }

    uint8_t dummy_x, dummy_y;
    uint8_t max_ai_cities = 5 + map_size_idx;
    uint16_t ai_settler_cost = scale_cost((ai_civ == CIV_EGYPT) ? 10 : 12);
    uint8_t can_expand = (count_cities(2) < max_ai_cities && count_units(2, UNIT_SETTLER) == 0 &&
                          find_ai_city_site(cur_map_w - 4, cur_map_h / 2, &dummy_x, &dummy_y));

    if (can_expand && prod[2] >= ai_settler_cost) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && world[cities[c].y][cities[c].x] == 6) {
                if (unit_at(cities[c].x, cities[c].y) == -1) {
                    prod[2] -= ai_settler_cost;
                    spawn_unit(2, UNIT_SETTLER, cities[c].x, cities[c].y);
                    break;
                }
            }
        }
    } else {
        uint8_t recruit_type = UNIT_WARRIOR;
        uint16_t recruit_cost = scale_cost(8);
        uint16_t knight_cost = scale_cost(14);
        uint16_t sword_cost = scale_cost(11);
        uint16_t horse_cost = scale_cost(10);

        if (turn >= 14 && prod[2] >= knight_cost) {
            recruit_type = UNIT_KNIGHT;
            recruit_cost = knight_cost;
        } else if (turn >= 10 && prod[2] >= sword_cost) {
            recruit_type = UNIT_SWORDSMAN;
            recruit_cost = sword_cost;
        } else if (turn >= 5 && prod[2] >= horse_cost) {
            recruit_type = UNIT_HORSEMAN;
            recruit_cost = horse_cost;
        }

        if (prod[2] >= recruit_cost) {
            for (c = 0; c < MAX_CITIES; c++) {
                if (cities[c].active && cities[c].owner == 2 && world[cities[c].y][cities[c].x] == 6) {
                    if (unit_at(cities[c].x, cities[c].y) == -1) {
                        prod[2] -= recruit_cost;
                        spawn_unit(2, recruit_type, cities[c].x, cities[c].y);
                        break;
                    }
                }
            }
        }
    }

    selected_unit = -1;
    refresh_visibility_and_map();
    draw_hud();
    update_sprites();
}

void end_turn_multiplayer(uint8_t ending_player_id) {
    selected_unit = -1;
    event_msg = 0;
    play_sfx(2);

    if (ending_player_id == 1) {
        active_turn_id = 2;
        collect_player_income(2);
    } else {
        turn++;
        active_turn_id = 1;
        collect_player_income(1);
    }

    refresh_visibility_and_map();
    draw_hud();
    update_sprites();
}

void move_map_cursor(uint16_t dir_mask) {
    uint8_t moved = 0;
    if ((dir_mask & KEY_LEFT) && cur_x > 0) { cur_x--; moved = 1; }
    if ((dir_mask & KEY_RIGHT) && cur_x < cur_map_w - 1) { cur_x++; moved = 1; }
    if ((dir_mask & KEY_UP) && cur_y > 0) { cur_y--; moved = 1; }
    if ((dir_mask & KEY_DOWN) && cur_y < cur_map_h - 1) { cur_y++; moved = 1; }

    if (moved) {
        event_msg = 0;
        play_sfx(1);
        update_camera();
        draw_hud();
    }
}

int main(void) {
    uint8_t pending_rx_u = 0;

    irqInit();
    irqEnable(IRQ_VBLANK);

    REG_BG0CNT = BG_PRIORITY(0) | CHAR_BASE(0) | BG_16_COLOR | SCREEN_BASE(27) | TEXTBG_SIZE_256x256;
    REG_BG1CNT = BG_PRIORITY(2) | CHAR_BASE(0) | BG_16_COLOR | SCREEN_BASE(28) | TEXTBG_SIZE_512x512;

    init_graphics();
    init_audio();
    check_save_exists();

    ui_mode = 3;
    menu_idx = 0;
    hide_all_sprites();
    draw_title_screen();

    while (1) {
        VBlankIntrWait();
        scanKeys();
        uint16_t pressed = keysDown();
        uint16_t held = keysHeld();
        anim_timer++;
        rng_state = (rng_state << 1) ^ (rng_state >> 31) ^ (uint32_t)pressed ^ (uint32_t)REG_VCOUNT;
        update_music();
        animate_visuals();

        // Continuous Linkboy Multi-Play polling when in Link Lobby or 2P Match
        if (ui_mode == 8 || link_mode) {
            if (ui_mode == 8 && (anim_timer & 7) == 0) {
                uint8_t is_host = ((REG_SIOCNT_MP & 0x0004) == 0);
                my_player_id = is_host ? 1 : 2;
                if (is_host) {
                    uint8_t cfg_packed = (map_size_idx & 0x03) | ((game_pace & 0x03) << 2);
                    queue_link_packet(make_pkt(PKT_CONFIG, cfg_packed, player_civ));
                } else {
                    queue_link_packet(make_pkt(PKT_HELLO, player_civ, 0));
                }
                draw_link_lobby();
            }

            uint16_t rx = link_exchange_frame();
            if (rx != 0 && rx != last_rx_word) {
                last_rx_word = rx;
                uint8_t pkt_type = (rx >> 12) & 0x0F;
                uint8_t arg1 = (rx >> 6) & 0x3F;
                uint8_t arg2 = rx & 0x3F;

                if (ui_mode == 8) {
                    uint8_t is_host = ((REG_SIOCNT_MP & 0x0004) == 0);
                    my_player_id = is_host ? 1 : 2;
                    if (pkt_type == PKT_HELLO) {
                        peer_civ = arg1 % NUM_CIVS;
                        if (!peer_ready) { peer_ready = 1; play_sfx(4); }
                        draw_link_lobby();
                    } else if (!is_host && pkt_type == PKT_CONFIG) {
                        map_size_idx = (arg1 & 0x03) % 3;
                        game_pace = ((arg1 >> 2) & 0x03) % 3;
                        peer_civ = arg2 % NUM_CIVS;
                        peer_ready = 1;
                        draw_link_lobby();
                    } else if (!is_host && pkt_type == PKT_SEED_LO) {
                        link_seed_lo = rx & 0x0FFF;
                    } else if (!is_host && pkt_type == PKT_SEED_HI) {
                        link_seed_hi = rx & 0x0FFF;
                        start_new_game(1);
                    }
                } else if (link_mode) {
                    uint8_t enemy_id = (my_player_id == 1) ? 2 : 1;
                    if (pkt_type == PKT_HELLO) {
                        pending_rx_u = arg1;
                    } else if (pkt_type == PKT_MOVE) {
                        execute_unit_action(enemy_id, pending_rx_u, arg1, arg2);
                        refresh_visibility_and_map();
                        draw_hud();
                    } else if (pkt_type == PKT_FOUND_CITY) {
                        execute_found_city(enemy_id, arg1);
                        refresh_visibility_and_map();
                        draw_hud();
                    } else if (pkt_type == PKT_BUILD) {
                        execute_city_build(enemy_id, arg1, arg2, pending_rx_u);
                        refresh_visibility_and_map();
                        draw_hud();
                    } else if (pkt_type == PKT_TECH) {
                        execute_research_tech(enemy_id, arg1);
                        draw_hud();
                    } else if (pkt_type == PKT_END_TURN) {
                        end_turn_multiplayer(enemy_id);
                    }
                }
            }
        }

        // Fast Map Cursor Auto-Repeat (DAS: 12-frame delay, then 1 tile every 4 frames)
        if (ui_mode == 0 && !game_over) {
            uint16_t dir_held = held & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN);
            if (dir_held) {
                if (dir_held != dpad_hold_dir) {
                    dpad_hold_dir = dir_held;
                    dpad_hold_timer = 0;
                    move_map_cursor(dir_held);
                } else {
                    dpad_hold_timer++;
                    if (dpad_hold_timer >= 12 && ((dpad_hold_timer - 12) % 4) == 0) {
                        move_map_cursor(dir_held);
                    }
                }
            } else {
                dpad_hold_dir = 0;
                dpad_hold_timer = 0;
            }
        } else {
            dpad_hold_dir = 0;
            dpad_hold_timer = 0;
        }

        if (pressed) {
            if (ui_mode == 3) {
                uint8_t max_opt = has_save_file ? 5 : 4;
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    play_sfx(1);
                    draw_title_screen();
                } else if ((pressed & KEY_DOWN) && menu_idx < max_opt) {
                    menu_idx++;
                    play_sfx(1);
                    draw_title_screen();
                } else if (pressed & (KEY_A | KEY_START)) {
                    uint8_t opt = has_save_file ? menu_idx : (menu_idx + 1);
                    if (opt == 0) {
                        if (load_game_from_sram()) {
                            play_sfx(4);
                            enter_map_mode();
                        }
                    } else if (opt == 1) {
                        link_mode = 0;
                        tutorial_mode = 0;
                        ui_mode = 5;
                        menu_idx = player_civ;
                        play_sfx(2);
                        draw_civ_select_screen();
                    } else if (opt == 2) {
                        link_mode = 1;
                        tutorial_mode = 0;
                        ui_mode = 5;
                        menu_idx = player_civ;
                        play_sfx(2);
                        draw_civ_select_screen();
                    } else if (opt == 3) {
                        start_tutorial_game();
                    } else if (opt == 4) {
                        music_on = !music_on;
                        if (music_on) {
                            init_audio();
                            music_tick = 12;
                            play_sfx(2);
                        }
                        draw_title_screen();
                    } else {
                        ui_mode = 4;
                        play_sfx(2);
                        draw_help_screen();
                    }
                }
            }
            else if (ui_mode == 5) {
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    play_sfx(1);
                    draw_civ_select_screen();
                } else if ((pressed & KEY_DOWN) && menu_idx < NUM_CIVS - 1) {
                    menu_idx++;
                    play_sfx(1);
                    draw_civ_select_screen();
                } else if (pressed & (KEY_A | KEY_START)) {
                    player_civ = menu_idx;
                    if (link_mode) {
                        ui_mode = 8;
                        peer_ready = 0;
                        init_link_hardware();
                        play_sfx(2);
                        draw_link_lobby();
                    } else {
                        ui_mode = 6;
                        menu_idx = 0;
                        play_sfx(2);
                        draw_setup_screen();
                    }
                } else if (pressed & KEY_B) {
                    link_mode = 0;
                    ui_mode = 3;
                    menu_idx = 0;
                    play_sfx(1);
                    draw_title_screen();
                }
            }
            else if (ui_mode == 6) {
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    play_sfx(1);
                    draw_setup_screen();
                } else if ((pressed & KEY_DOWN) && menu_idx < 3) {
                    menu_idx++;
                    play_sfx(1);
                    draw_setup_screen();
                } else if (pressed & KEY_LEFT) {
                    if (menu_idx == 0) {
                        map_size_idx = (map_size_idx > 0) ? (map_size_idx - 1) : 2;
                        play_sfx(1);
                        draw_setup_screen();
                    } else if (menu_idx == 1) {
                        hard_mode = !hard_mode;
                        play_sfx(1);
                        draw_setup_screen();
                    } else if (menu_idx == 2) {
                        game_pace = (game_pace > 0) ? (game_pace - 1) : 2;
                        play_sfx(1);
                        draw_setup_screen();
                    }
                } else if (pressed & KEY_RIGHT) {
                    if (menu_idx == 0) {
                        map_size_idx = (map_size_idx + 1) % 3;
                        play_sfx(1);
                        draw_setup_screen();
                    } else if (menu_idx == 1) {
                        hard_mode = !hard_mode;
                        play_sfx(1);
                        draw_setup_screen();
                    } else if (menu_idx == 2) {
                        game_pace = (game_pace + 1) % 3;
                        play_sfx(1);
                        draw_setup_screen();
                    }
                } else if (pressed & (KEY_A | KEY_START)) {
                    if (menu_idx == 0) {
                        map_size_idx = (map_size_idx + 1) % 3;
                        play_sfx(2);
                        draw_setup_screen();
                    } else if (menu_idx == 1) {
                        hard_mode = !hard_mode;
                        play_sfx(2);
                        draw_setup_screen();
                    } else if (menu_idx == 2) {
                        game_pace = (game_pace + 1) % 3;
                        play_sfx(2);
                        draw_setup_screen();
                    } else if (menu_idx == 3) {
                        start_new_game(0);
                    }
                } else if (pressed & KEY_B) {
                    ui_mode = 5;
                    menu_idx = player_civ;
                    play_sfx(1);
                    draw_civ_select_screen();
                }
            }
            else if (ui_mode == 8) {
                uint8_t is_host = ((REG_SIOCNT_MP & 0x0004) == 0);
                if (is_host && (pressed & KEY_LEFT)) {
                    map_size_idx = (map_size_idx > 0) ? (map_size_idx - 1) : 2;
                    play_sfx(1);
                    draw_link_lobby();
                } else if (is_host && (pressed & KEY_RIGHT)) {
                    map_size_idx = (map_size_idx + 1) % 3;
                    play_sfx(1);
                    draw_link_lobby();
                } else if (is_host && (pressed & KEY_SELECT)) {
                    game_pace = (game_pace + 1) % 3;
                    play_sfx(1);
                    draw_link_lobby();
                } else if (is_host && peer_ready && (pressed & (KEY_A | KEY_START))) {
                    my_player_id = 1;
                    link_seed_lo = (uint16_t)(rng_state & 0x0FFF);
                    link_seed_hi = (uint16_t)((rng_state >> 12) & 0x0FFF);
                    if (link_seed_lo == 0) link_seed_lo = 0x123;
                    uint8_t cfg_packed = (map_size_idx & 0x03) | ((game_pace & 0x03) << 2);
                    queue_link_packet(make_pkt(PKT_CONFIG, cfg_packed, player_civ));
                    queue_link_packet(0x3000 | link_seed_lo);
                    queue_link_packet(0x4000 | link_seed_hi);
                    start_new_game(1);
                } else if (pressed & KEY_B) {
                    link_mode = 0;
                    ui_mode = 3;
                    menu_idx = 0;
                    play_sfx(1);
                    draw_title_screen();
                }
            }
            else if (ui_mode == 7) {
                uint8_t max_p = (link_mode || tutorial_mode) ? 2 : 3;
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    play_sfx(1);
                    draw_pause_menu();
                } else if ((pressed & KEY_DOWN) && menu_idx < max_p) {
                    menu_idx++;
                    play_sfx(1);
                    draw_pause_menu();
                } else if (pressed & (KEY_A | KEY_START)) {
                    if (menu_idx == 0) {
                        ui_mode = 0;
                        play_sfx(1);
                        enter_map_mode();
                    } else if (!link_mode && !tutorial_mode && menu_idx == 1) {
                        save_game_to_sram();
                        event_msg = 7;
                        ui_mode = 0;
                        play_sfx(4);
                        enter_map_mode();
                    } else if ((!link_mode && !tutorial_mode && menu_idx == 2) ||
                               ((link_mode || tutorial_mode) && menu_idx == 1)) {
                        music_on = !music_on;
                        if (music_on) {
                            init_audio();
                            music_tick = 12;
                            play_sfx(2);
                        }
                        draw_pause_menu();
                    } else {
                        if (!link_mode && !tutorial_mode) save_game_to_sram();
                        link_mode = 0;
                        tutorial_mode = 0;
                        ui_mode = 3;
                        menu_idx = 0;
                        play_sfx(4);
                        hide_all_sprites();
                        draw_title_screen();
                    }
                } else if (pressed & (KEY_B | KEY_L)) {
                    ui_mode = 0;
                    play_sfx(1);
                    enter_map_mode();
                }
            }
            else if (ui_mode == 4) {
                if (pressed & (KEY_B | KEY_A | KEY_START)) {
                    ui_mode = 3;
                    menu_idx = 0;
                    play_sfx(1);
                    draw_title_screen();
                }
            }
            else if (game_over) {
                if (pressed & (KEY_START | KEY_A)) {
                    link_mode = 0;
                    tutorial_mode = 0;
                    check_save_exists();
                    ui_mode = 3;
                    menu_idx = 0;
                    hide_all_sprites();
                    draw_title_screen();
                }
            }
            else if (ui_mode == 0) {
                uint8_t my_turn = (!link_mode || active_turn_id == my_player_id);

                if (pressed & KEY_R) {
                    inspect_open = !inspect_open;
                    if (tutorial_mode && tut_step == 2 && inspect_open && world[cur_y][cur_x] == 7) {
                        tut_step = 3;
                        play_sfx(4);
                    } else {
                        play_sfx(1);
                    }
                    draw_hud();
                } else if (pressed & KEY_L) {
                    inspect_open = 0;
                    ui_mode = 7;
                    menu_idx = 0;
                    play_sfx(2);
                    update_sprites();
                    draw_pause_menu();
                } else if (my_turn && (pressed & KEY_SELECT)) {
                    inspect_open = 0;
                    ui_mode = 1;
                    menu_idx = 0;
                    tech_scroll = 0;
                    play_sfx(2);
                    update_sprites();
                    draw_tech_menu();
                } else if (my_turn && (pressed & KEY_A)) {
                    int8_t target_u = unit_at(cur_x, cur_y);
                    if (selected_unit == -1) {
                        if (target_u != -1 && units[target_u].owner == my_player_id && units[target_u].moves > 0) {
                            selected_unit = target_u;
                            play_sfx(2);
                        }
                    } else {
                        uint8_t u_idx = (uint8_t)selected_unit;
                        execute_unit_action(my_player_id, u_idx, cur_x, cur_y);
                        if (link_mode) {
                            queue_link_packet(make_pkt(PKT_HELLO, u_idx, 0));
                            queue_link_packet(make_pkt(PKT_MOVE, cur_x, cur_y));
                        }
                        if (!units[u_idx].active || units[u_idx].moves == 0) {
                            selected_unit = -1;
                        }
                        refresh_visibility_and_map();
                    }
                    draw_hud();
                } else if (my_turn && (pressed & KEY_B)) {
                    int8_t hover_u = unit_at(cur_x, cur_y);
                    int8_t settler_idx = -1;
                    uint8_t my_city_tile = (my_player_id == 1) ? 5 : 6;

                    if (selected_unit != -1 && units[selected_unit].type == UNIT_SETTLER) {
                        settler_idx = selected_unit;
                    } else if (hover_u != -1 && units[hover_u].owner == my_player_id && units[hover_u].type == UNIT_SETTLER) {
                        settler_idx = hover_u;
                    }

                    if (settler_idx != -1) {
                        execute_found_city(my_player_id, (uint8_t)settler_idx);
                        if (link_mode) {
                            queue_link_packet(make_pkt(PKT_FOUND_CITY, (uint8_t)settler_idx, 0));
                        }
                        selected_unit = -1;
                        refresh_visibility_and_map();
                        draw_hud();
                    } else if (world[cur_y][cur_x] == my_city_tile) {
                        inspect_open = 0;
                        selected_unit = -1;
                        ui_mode = 2;
                        city_tab = 0;
                        menu_idx = 0;
                        city_scroll = 0;
                        play_sfx(2);
                        update_sprites();
                        draw_city_menu();
                    } else if (selected_unit != -1) {
                        selected_unit = -1;
                        play_sfx(1);
                        draw_hud();
                    } else if (inspect_open) {
                        inspect_open = 0;
                        play_sfx(1);
                        draw_hud();
                    }
                } else if (my_turn && (pressed & KEY_START)) {
                    inspect_open = 0;
                    if (link_mode) {
                        queue_link_packet(make_pkt(PKT_END_TURN, 0, 0));
                        end_turn_multiplayer(my_player_id);
                    } else {
                        end_turn_singleplayer();
                    }
                }
            }
            else if (ui_mode == 1) {
                uint8_t my_tech = tech_unlocked[my_player_id];
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    if (menu_idx < tech_scroll) tech_scroll = menu_idx;
                    play_sfx(1);
                }
                if ((pressed & KEY_DOWN) && menu_idx < NUM_TECHS - 1) {
                    menu_idx++;
                    if (menu_idx >= tech_scroll + 4) tech_scroll = menu_idx - 3;
                    play_sfx(1);
                }
                if (pressed & KEY_A) {
                    uint16_t t_cost = get_tech_cost(menu_idx);
                    if (menu_idx == my_tech && science[my_player_id] >= t_cost) {
                        execute_research_tech(my_player_id, menu_idx);
                        if (link_mode) {
                            queue_link_packet(make_pkt(PKT_TECH, menu_idx, 0));
                        }
                        play_sfx(4);
                    }
                }
                if ((pressed & KEY_B) || ui_mode == 0) {
                    ui_mode = 0;
                    play_sfx(1);
                    enter_map_mode();
                } else {
                    draw_tech_menu();
                }
            }
            else if (ui_mode == 2) {
                int8_t c_idx = city_at(cur_x, cur_y);
                uint8_t my_tech = tech_unlocked[my_player_id];
                uint8_t list_count = (city_tab == 0) ? NUM_UNIT_BUILD_ITEMS : NUM_BLDG_BUILD_ITEMS;

                if (pressed & (KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)) {
                    city_tab = !city_tab;
                    menu_idx = 0;
                    city_scroll = 0;
                    play_sfx(2);
                } else if (pressed & KEY_UP) {
                    if (menu_idx > 0) menu_idx--;
                    else menu_idx = list_count - 1;
                    if (menu_idx < city_scroll) city_scroll = menu_idx;
                    else if (menu_idx >= city_scroll + 4) city_scroll = menu_idx - 3;
                    play_sfx(1);
                } else if (pressed & KEY_DOWN) {
                    if (menu_idx < list_count - 1) menu_idx++;
                    else menu_idx = 0;
                    if (menu_idx < city_scroll) city_scroll = menu_idx;
                    else if (menu_idx >= city_scroll + 4) city_scroll = menu_idx - 3;
                    play_sfx(1);
                }

                if (pressed & KEY_A) {
                    uint8_t built = 0;
                    uint8_t build_code = menu_idx;

                    if (city_tab == 1) {
                        uint8_t bldgs = (c_idx != -1) ? cities[c_idx].buildings : 0;
                        uint16_t b_cost = get_bldg_prod_cost(menu_idx);
                        if (menu_idx == 0 && prod[my_player_id] >= b_cost && !(bldgs & BLDG_LIBRARY)) {
                            built = 1; build_code = 16;
                        } else if (menu_idx == 1 && prod[my_player_id] >= b_cost && !(bldgs & BLDG_GRANARY)) {
                            built = 1; build_code = 17;
                        } else if (menu_idx == 2 && prod[my_player_id] >= b_cost && !(bldgs & BLDG_WALLS)) {
                            built = 1; build_code = 18;
                        }
                    } else if (unit_at(cur_x, cur_y) == -1) {
                        uint16_t u_cost = get_unit_prod_cost(menu_idx, player_civ);
                        if (prod[my_player_id] >= u_cost) {
                            if (menu_idx == 0 || menu_idx == 1 || menu_idx == 4) built = 1;
                            else if ((menu_idx == 2 || menu_idx == 3) && my_tech >= 1) built = 1;
                            else if (menu_idx == 5 && my_tech >= 4) built = 1;
                            else if ((menu_idx == 6 || menu_idx == 7) && my_tech >= 5) built = 1;
                        }
                    }

                    if (built) {
                        execute_city_build(my_player_id, cur_x, cur_y, build_code);
                        if (link_mode) {
                            queue_link_packet(make_pkt(PKT_HELLO, build_code, 0));
                            queue_link_packet(make_pkt(PKT_BUILD, cur_x, cur_y));
                        }
                        play_sfx(4);
                        ui_mode = 0;
                    }
                }

                if ((pressed & KEY_B) || ui_mode == 0) {
                    ui_mode = 0;
                    play_sfx(1);
                    enter_map_mode();
                } else {
                    draw_city_menu();
                }
            }
        }
        if (ui_mode == 0) update_sprites();
    }
    return 0;
}
