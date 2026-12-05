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

// GBA SRAM Save Address (8-bit bus only!)
#define SRAM_ADDR ((volatile uint8_t *)0x0E000000)

// Civilization IDs
#define CIV_ROME    0
#define CIV_GREECE  1
#define CIV_VIKINGS 2
#define CIV_EGYPT   3

// Unit Types: 1=Settler, 2=Warrior, 3=Archer, 4=Catapult
#define UNIT_SETTLER  1
#define UNIT_WARRIOR  2
#define UNIT_ARCHER   3
#define UNIT_CATAPULT 4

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
    "+1 WARRIOR ATK & +1 HP",
    "+3 SCIENCE PER CITY/TRN",
    "STARTS W/ SAILING TECH",
    "+3 PROD PER CITY/TURN"
};

const char *civ_bonus2[NUM_CIVS] = {
    "+1 PROD PER CITY/TURN",
    "+2 EXTRA LIB SCIENCE",
    "+4 STARTING PROD & +1 ATK",
    "SETTLERS 8P & +1 CITY DEF"
};

const char *map_size_names[3] = {
    "SMALL  (16X16)",
    "MEDIUM (24X24)",
    "LARGE  (32X32)"
};

const uint8_t map_dims[3] = { 16, 24, 32 };

// 8x8 1bpp font bitmaps
const uint8_t font_1bpp[48][8] = {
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
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}  // 47: .
};

// High-Contrast 16x16 ASCII Pixel Art
// Entry 0 = Textured Fog-of-War Clouds (uses Palette 15 on map)
const char *terrain_art[8][16] = {
    {
        "..1111..........",".1222211...111..","122222221.12221.",".1222221.1222221",
        "..11111..122221.","..3..3....1111..","................",".......11111....",
        "......1222221...","..11.122222221..",".122122222221...","122222221111....",
        ".1222221....3..3","..11111.........","................","...3........3..."
    },
    {
        "1...............","................","....2...........","...121..........",
        "................","................","............2...","...........121..",
        "................","................","..2.............",".121............",
        "................","................","..........2.....",".........121...."
    },
    {
        "....3......3....","...323....323...","..32123..32123..",".32111233211123.",
        "3211111221111123",".333333..333333.","...33......33...","...33..33..33...",
        "......3223......",".....321123.....","....32111123....","...3211111123...",
        "..321111111123..","...3333333333...","......3333......","......3333......"
    },
    {
        ".......33.......","......3223......",".....322223.....","....32211223....",
        "...3211331123...","..311133331113..",".31113333331113.","3111333333331113",
        "...33......33...","..3223....3223..",".321123..321123.","3113311331133113",
        "1133331113333111","1333333133333311","3333333333333333","3333333333333333"
    },
    {
        "................","..222......222..",".21112....21112.","................",
        "................","......2222......",".....211112.....","................",
        "................",".2222......2222.","211112....21112.","................",
        "................",".....222222.....","....21111112....","................"
    },
    {
        "......3223......","......3223......","..33..3113..33..",".3223.3113.3223.",
        ".31133333333113.",".31111122111113.",".31331122113313.",".31331111113313.",
        "3311111111111133","3111113333111113","3133113223113313","3133113223113313",
        "3111113223111113","3111113333111113","3333333333333333","................"
    },
    {
        ".33..........33.","323....33....323","313...3223...313","3133..3113..3313",
        "3111333113331113","3111111111111113",".31331122113313.",".31331122113313.",
        ".31111111111113.","3311113333111133","3111113223111113","3133113223113313",
        "3111113223111113","3111113333111113","3333333333333333","................"
    },
    {
        "................","..333333333333..",".32222222222223.","3211111111111123",
        "3333333333333333","..3213....3123..","..3213....3123..","..3213.33.3123..",
        "..321332233123..","..321331133123..","..3213....3123..",".333333..333333.",
        "3222222332222223","3333333333333333","................","................"
    }
};

// High-Contrast 16x16 Sprite Art
const char *sprite_art[6][16] = {
    {
        "333333....333333","322223....322223","323333....333323","323..........323",
        "323..........323","333..........333","................","................",
        "................","................","333..........333","323..........323",
        "323..........323","323333....333323","322223....322223","333333....333333"
    },
    {
        "......3333......",".....322223.....","....32222223....","....32211223....",
        "....32111123....","...3333333333...","..311111111113..","..312211112213..",
        "..311111111113..","..333333333333..","...3223..3223...","...3223..3223...",
        "....33....33....","................","................","................"
    },
    {
        "......3333......",".....322223.....",".....313313.....","......3113......",
        "..33.311113.33..",".32233122133223.",".32133111133123.",".32133111133123.",
        "..33..3113..33..",".....313313.....",".....313313.....","....32233223....",
        "....333..333....","................","................","................"
    },
    {
        ".....3333.......","....322223..33..","....313313.323..",".....3113.323...",
        "....31111323....","...312211323....","...311111323....","....31111323....",
        ".....3113.323...","....313313.323..","....313313..33..","...32233223.....",
        "...333..333.....","................","................","................"
    },
    {
        "..........3333..",".........322223.","........32211223",".......33333333.",
        "......3113......",".....3113..33...","....3113..3113..","..3333333331133.",
        ".311111111111113",".312211111122113",".333333333333333","..3223....3223..",
        "..3213....3213..","...33......33...","................","................"
    },
    {
        "..33........33..",".323..3333..323.",".313.311113.313.","..333132231333..",
        "....31111113....",".33331211213333.","3222311111132223","3212311111132123",
        ".333..3113..333.",".....313313.....","....31133113....","...3223..3223...",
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

const uint16_t tech_costs[NUM_TECHS] = { 15, 25, 30, 40, 55, 80 };
const char *tech_names[NUM_TECHS] = {
    "1. ARCHERY (15S)",
    "2. SAILING (25S)",
    "3. MASONRY (30S)",
    "4. IRONWRK (40S)",
    "5. MATH    (55S)",
    "6. SCI WIN (80S)"
};
const char *tech_descs[NUM_TECHS] = {
    "UNLOCKS RANGED ARCHER",
    "UNITS CROSS WATER TILES",
    "+2 PROD/TRN & CITY DEF",
    "+1 ATK & +1 HP ALL UNITS",
    "CATAPULT SIEGE & +6 LIB",
    "LAUNCH SPACE VICTORY!"
};

typedef struct {
    uint8_t active, owner, type, x, y, hp, max_hp, moves, dest_x, dest_y;
} Unit;

typedef struct {
    uint8_t active, owner, x, y, has_library;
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
uint8_t cur_map_w = 16;
uint8_t cur_map_h = 16;

uint8_t cur_x = 2, cur_y = 3;
uint8_t cam_x = 0, cam_y = 0;
int8_t selected_unit = -1;
uint16_t turn = 1;
uint16_t prod = 6, science = 4;
uint16_t ai_prod = 4;

uint8_t player_civ = CIV_ROME;
uint8_t ai_civ = CIV_VIKINGS;

uint8_t tech_unlocked = 0;
uint8_t hard_mode = 0;
uint8_t music_on = 1;
// ui_mode: 0=Map, 1=Tech, 2=City, 3=Title, 4=Help, 5=CivSelect, 6=GameSetup, 7=PauseMenu
uint8_t ui_mode = 3;
uint8_t menu_idx = 0;
uint8_t tech_scroll = 0;
uint8_t game_over = 0;
uint8_t anim_timer = 0;
uint8_t event_msg = 0;

uint8_t has_save_file = 0;
uint8_t saved_civ_preview = 0;
uint8_t saved_size_preview = 0;
uint16_t saved_turn_preview = 1;

uint8_t music_step = 0;
uint8_t music_tick = 12;
uint8_t sfx_hold = 0;

uint32_t rng_state = 0x12345678u;

uint8_t iabs(int8_t v) { return (v < 0) ? -v : v; }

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

// Byte-by-byte GBA SRAM helper routines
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
        sd.magic[3] != 'V' || sd.magic[4] != '2' || sd.magic[5] != '6') {
        has_save_file = 0;
        return 0;
    }
    if (compute_save_checksum(&sd) != sd.checksum) {
        has_save_file = 0;
        return 0;
    }
    if (sd.map_size_idx > 2 || sd.player_civ >= NUM_CIVS) {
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
    SaveData sd;
    uint16_t x, y, i;

    sd.magic[0] = 'P'; sd.magic[1] = 'C'; sd.magic[2] = 'I'; sd.magic[3] = 'V';
    sd.magic[4] = '2'; sd.magic[5] = '6'; sd.magic[6] = 0;   sd.magic[7] = 0;
    sd.map_size_idx = map_size_idx;
    sd.cur_map_w = cur_map_w;
    sd.cur_map_h = cur_map_h;
    sd.cur_x = cur_x;
    sd.cur_y = cur_y;
    sd.turn = turn;
    sd.prod = prod;
    sd.science = science;
    sd.ai_prod = ai_prod;
    sd.player_civ = player_civ;
    sd.ai_civ = ai_civ;
    sd.tech_unlocked = tech_unlocked;
    sd.hard_mode = hard_mode;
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
    map_size_idx = sd.map_size_idx;
    cur_map_w = sd.cur_map_w;
    cur_map_h = sd.cur_map_h;
    cur_x = sd.cur_x;
    cur_y = sd.cur_y;
    turn = sd.turn;
    prod = sd.prod;
    science = sd.science;
    ai_prod = sd.ai_prod;
    player_civ = sd.player_civ;
    ai_civ = sd.ai_civ;
    tech_unlocked = sd.tech_unlocked;
    hard_mode = sd.hard_mode;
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
    game_over = 0;
    event_msg = 6;
    ui_mode = 0;
    return 1;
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

void generate_random_map(void) {
    uint8_t temp[MAX_MAP_H][MAX_MAP_W];
    uint8_t x, y;

    rng_state ^= ((uint32_t)anim_timer << 16) ^ ((uint32_t)REG_VCOUNT << 8) ^ (uint32_t)turn;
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
        if (iabs((int8_t)rx - (int8_t)c2x) <= 2 && iabs((int8_t)ry - (int8_t)c2y) <= 2) continue;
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
    if (c == '1') return 1;
    if (c == '2') return 2;
    if (c == '3') return 3;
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

    // Palette 0: HUD Font & World Border Void
    BG_PALETTE[0]  = RGB5(2, 3, 7);
    BG_PALETTE[1]  = RGB5(12, 16, 24);
    BG_PALETTE[2]  = RGB5(31, 27, 8);
    BG_PALETTE[3]  = RGB5(31, 31, 31);

    // Palette 1: Plains
    BG_PALETTE[16 + 0] = RGB5(16, 25, 10);
    BG_PALETTE[16 + 1] = RGB5(12, 20, 7);
    BG_PALETTE[16 + 2] = RGB5(24, 30, 14);
    BG_PALETTE[16 + 3] = RGB5(7, 13, 4);

    // Palette 2: Forest
    BG_PALETTE[32 + 0] = RGB5(13, 22, 9);
    BG_PALETTE[32 + 1] = RGB5(3, 15, 6);
    BG_PALETTE[32 + 2] = RGB5(9, 25, 11);
    BG_PALETTE[32 + 3] = RGB5(2, 6, 3);

    // Palette 3: Mountain
    BG_PALETTE[48 + 0] = RGB5(14, 21, 10);
    BG_PALETTE[48 + 1] = RGB5(15, 16, 19);
    BG_PALETTE[48 + 2] = RGB5(31, 31, 31);
    BG_PALETTE[48 + 3] = RGB5(5, 6, 8);

    // Palette 4: Water
    BG_PALETTE[64 + 0] = RGB5(2, 10, 24);
    BG_PALETTE[64 + 1] = RGB5(6, 18, 30);
    BG_PALETTE[64 + 2] = RGB5(18, 29, 31);
    BG_PALETTE[64 + 3] = RGB5(1, 5, 14);

    // Palette 5: Player City
    BG_PALETTE[80 + 0] = RGB5(16, 25, 10);
    BG_PALETTE[80 + 1] = RGB5(5, 13, 31);
    BG_PALETTE[80 + 2] = RGB5(31, 26, 4);
    BG_PALETTE[80 + 3] = RGB5(1, 2, 6);

    // Palette 6: Enemy Citadel
    BG_PALETTE[96 + 0] = RGB5(16, 25, 10);
    BG_PALETTE[96 + 1] = RGB5(27, 4, 4);
    BG_PALETTE[96 + 2] = RGB5(31, 17, 5);
    BG_PALETTE[96 + 3] = RGB5(2, 1, 2);

    // Palette 7: Ruins
    BG_PALETTE[112 + 0] = RGB5(16, 25, 10);
    BG_PALETTE[112 + 1] = RGB5(25, 19, 7);
    BG_PALETTE[112 + 2] = RGB5(31, 29, 18);
    BG_PALETTE[112 + 3] = RGB5(7, 5, 2);

    // Dimmed Fog-of-War Explored Terrain Palettes (Palettes 8..14)
    uint8_t p, c;
    for (p = 1; p <= 7; p++) {
        for (c = 0; c < 4; c++) {
            uint16_t orig = BG_PALETTE[p * 16 + c];
            uint16_t r = ((orig & 0x1F) * 3) >> 2;
            uint16_t g5 = (((orig >> 5) & 0x1F) * 3) >> 2;
            uint16_t b = (((orig >> 10) & 0x1F) * 3) >> 2;
            BG_PALETTE[(p + 7) * 16 + c] = RGB5(r, g5, b);
        }
    }

    // Palette 15: Unexplored Fog-of-War Cloud Shroud
    BG_PALETTE[15 * 16 + 0] = RGB5(3, 5, 11);
    BG_PALETTE[15 * 16 + 1] = RGB5(6, 9, 17);
    BG_PALETTE[15 * 16 + 2] = RGB5(10, 14, 23);
    BG_PALETTE[15 * 16 + 3] = RGB5(1, 2, 5);

    SPRITE_PALETTE[1] = RGB5(28, 18, 0);
    SPRITE_PALETTE[2] = RGB5(31, 30, 6);
    SPRITE_PALETTE[3] = RGB5(0, 0, 0);

    SPRITE_PALETTE[16 + 1] = RGB5(6, 16, 31);
    SPRITE_PALETTE[16 + 2] = RGB5(31, 31, 31);
    SPRITE_PALETTE[16 + 3] = RGB5(0, 0, 0);

    SPRITE_PALETTE[32 + 1] = RGB5(30, 5, 5);
    SPRITE_PALETTE[32 + 2] = RGB5(31, 24, 6);
    SPRITE_PALETTE[32 + 3] = RGB5(0, 0, 0);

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

    for (t = 0; t < 8; t++) {
        upload_16x16_art(bg_vram, TILE_OFFSET + t * 4, terrain_art[t]);
    }

    for (t = 0; t < 6; t++) {
        upload_16x16_art(obj_vram, t * 4, sprite_art[t]);
    }

    for (t = 0; t < 128; t++) {
        OAM[t].attr0 = OBJ_DISABLE;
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

void clear_hud_layer(void) {
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(27);
    uint16_t i;
    for (i = 0; i < 32 * 32; i++) hud_map[i] = 0;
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

void draw_meta_tile(uint8_t tile_id, uint8_t sx, uint8_t sy) {
    draw_meta_tile_pal(tile_id, terrain_pal[tile_id], sx, sy);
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
        if (cities[i].active && cities[i].owner == 1) {
            reveal_area(cities[i].x, cities[i].y, 2);
        }
    }
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].owner == 1) {
            uint8_t sight = (units[i].type == UNIT_ARCHER) ? 2 : 1;
            reveal_area(units[i].x, units[i].y, sight);
        }
    }
}

void draw_map(void) {
    uint8_t x, y;
    for (y = 0; y < MAX_MAP_H; y++) {
        for (x = 0; x < MAX_MAP_W; x++) {
            if (x >= cur_map_w || y >= cur_map_h) {
                // Out-of-bounds area beyond map dimensions stays solid dark void
                set_bg1_tile(x * 2,     y * 2,     0);
                set_bg1_tile(x * 2 + 1, y * 2,     0);
                set_bg1_tile(x * 2,     y * 2 + 1, 0);
                set_bg1_tile(x * 2 + 1, y * 2 + 1, 0);
            } else if (fog[y][x] == FOG_UNEXPLORED) {
                // Textured Fog-of-War cloud shroud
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

    if ((anim_timer & 16) == 0) {
        int16_t sx = ((int16_t)cur_x - cam_x) * 16;
        int16_t sy = ((int16_t)cur_y - cam_y) * 16 + 16;
        set_oam_16x16(0, sx, sy, 0, 0);
    } else {
        OAM[0].attr0 = OBJ_DISABLE;
    }

    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active) {
            if (units[i].owner == 2 && fog[units[i].y][units[i].x] != FOG_VISIBLE) {
                OAM[i + 1].attr0 = OBJ_DISABLE;
                continue;
            }
            uint16_t tile;
            if (units[i].owner == 1) {
                tile = units[i].type * 4;
            } else {
                if (units[i].type == UNIT_SETTLER) tile = 4;
                else if (units[i].type == UNIT_CATAPULT) tile = 16;
                else tile = 20;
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

void draw_title_screen(void) {
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(5, 2,  "====================");
    print_at(5, 3,  "*    POCKET CIV    *");
    print_at(5, 4,  "====================");

    if (has_save_file) {
        print_at(7, 7,  (menu_idx == 0) ? "> CONTINUE GAME" : "  CONTINUE GAME");
        sprintf(buf, "(%s %UX%U T%u)", civ_names[saved_civ_preview],
                map_dims[saved_size_preview], map_dims[saved_size_preview], saved_turn_preview);
        print_at(7, 8, buf);

        print_at(7, 10, (menu_idx == 1) ? "> NEW GAME" : "  NEW GAME");
        print_at(7, 12, (menu_idx == 2) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                        : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
        print_at(7, 14, (menu_idx == 3) ? "> HOW TO PLAY" : "  HOW TO PLAY");
    } else {
        print_at(8, 8,  (menu_idx == 0) ? "> NEW GAME" : "  NEW GAME");
        print_at(8, 10, (menu_idx == 1) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                        : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
        print_at(8, 12, (menu_idx == 2) ? "> HOW TO PLAY" : "  HOW TO PLAY");
    }

    print_at(5, 17, "4-CIV 4X GBA EDITION");
}

void draw_civ_select_screen(void) {
    uint8_t c;
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(3, 1, "=== SELECT CIVILIZATION ===");

    for (c = 0; c < NUM_CIVS; c++) {
        uint8_t y = 3 + c * 3;
        sprintf(buf, "%c%s", (menu_idx == c) ? '>' : ' ', civ_titles[c]);
        print_at(2, y, buf);
        print_at(5, y + 1, civ_bonus1[c]);
    }

    sprintf(buf, "BONUS 2: %s", civ_bonus2[menu_idx]);
    print_at(2, 16, buf);
    print_at(2, 18, "A:NEXT SETUP    B:BACK TO MENU");
}

void draw_setup_screen(void) {
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(4, 1, "===== WORLD SETUP =====");
    sprintf(buf, "CIVILIZATION: %s", civ_names[player_civ]);
    print_at(4, 3, buf);

    sprintf(buf, "%cMAP SIZE: %s", (menu_idx == 0) ? '>' : ' ', map_size_names[map_size_idx]);
    print_at(3, 6, buf);
    if (map_size_idx == 0) print_at(5, 7, "2 AI CITADELS / FAST GAME");
    else if (map_size_idx == 1) print_at(5, 7, "3 AI CITADELS / BALANCED");
    else print_at(5, 7, "4 AI CITADELS / EPIC WAR");

    sprintf(buf, "%cDIFFICULTY: %s", (menu_idx == 1) ? '>' : ' ', hard_mode ? "HARD  " : "NORMAL");
    print_at(3, 10, buf);
    print_at(5, 11, hard_mode ? "STRONGER AI UNITS & PROD" : "STANDARD AI OPPONENT");

    print_at(3, 14, (menu_idx == 2) ? "> LAUNCH CAMPAIGN!" : "  LAUNCH CAMPAIGN!");

    print_at(2, 18, "L/R OR A:CHANGE   B:CIV SELECT");
}

void draw_pause_menu(void) {
    char buf[48];
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(5, 2, "===== SYSTEM MENU =====");
    sprintf(buf, "%s  TURN %u  (%UX%U)", civ_names[player_civ], turn, cur_map_w, cur_map_h);
    print_at(4, 4, buf);

    print_at(6, 7,  (menu_idx == 0) ? "> RESUME GAME" : "  RESUME GAME");
    print_at(6, 9,  (menu_idx == 1) ? "> SAVE GAME TO SRAM" : "  SAVE GAME TO SRAM");
    print_at(6, 11, (menu_idx == 2) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                    : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
    print_at(6, 13, (menu_idx == 3) ? "> SAVE & QUIT TO TITLE" : "  SAVE & QUIT TO TITLE");

    print_at(4, 17, "A:SELECT       B:BACK TO MAP");
}

void draw_help_screen(void) {
    clear_hud_layer();
    print_at(3, 2,  "====== HOW TO PLAY ======");
    print_at(3, 4,  "A: SELECT / MOVE / ATTACK");
    print_at(3, 5,  "B ON SETTLER: FOUND CITY");
    print_at(3, 6,  "B ON CITY: BUILD UNITS");
    print_at(3, 7,  "SELECT: TECH TREE   L/R: SAVE");
    print_at(3, 8,  "START: END TURN");

    print_at(3, 10, "-VICTORY CONDITIONS-");
    print_at(3, 11, "1. CAPTURE ALL AI CITIES");
    print_at(3, 12, "   (EXPLORE FOG TO FIND THEM)");
    print_at(3, 13, "2. RESEARCH TECH 6 (80S)");

    print_at(3, 17, "PRESS B TO RETURN");
}

void draw_hud(void) {
    int8_t hover_u = unit_at(cur_x, cur_y);
    uint8_t ai_cities = count_cities(2);
    uint8_t tile_fog = fog[cur_y][cur_x];
    char line0[48];

    sprintf(line0, "T%u P%u S%u AI:%u (%u,%u)        ", turn, prod, science, ai_cities, cur_x, cur_y);
    line0[30] = '\0';
    print_at(0, 0, line0);

    if (game_over == 1) {
        print_at(0, 1, "DOMINATION WIN! START=MENU    ");
    } else if (game_over == 3) {
        print_at(0, 1, "SCIENCE VICTORY! START=MENU   ");
    } else if (game_over == 2) {
        print_at(0, 1, "DEFEAT! PRESS START TO MENU   ");
    } else if (event_msg == 1) {
        print_at(0, 1, "RUINS EXPLORED! +10S +5P!     ");
    } else if (event_msg == 2) {
        print_at(0, 1, "NEW CITY FOUNDED!             ");
    } else if (event_msg == 3) {
        print_at(0, 1, "ENEMY CITADEL CAPTURED!       ");
    } else if (event_msg == 4) {
        print_at(0, 1, "ENEMY FOUNDED A NEW CITADEL!  ");
    } else if (event_msg == 5) {
        char vs_buf[48];
        sprintf(vs_buf, "%s VS %s (%UX%U)!      ", civ_names[player_civ], civ_names[ai_civ], cur_map_w, cur_map_h);
        vs_buf[30] = '\0';
        print_at(0, 1, vs_buf);
    } else if (event_msg == 6) {
        print_at(0, 1, "CAMPAIGN LOADED FROM SRAM!    ");
    } else if (event_msg == 7) {
        print_at(0, 1, "GAME SAVED TO SRAM!           ");
    } else if (selected_unit != -1) {
        Unit *u = &units[selected_unit];
        if (u->type == UNIT_SETTLER) print_at(0, 1, "SETTLER: A=MOVE  B=FOUND CITY ");
        else if (u->type == UNIT_WARRIOR) print_at(0, 1, "WARRIOR: A=MOVE/ATTACK  B=CNCL");
        else if (u->type == UNIT_ARCHER) print_at(0, 1, "ARCHER: RANGE 2  A=ATK  B=CNCL");
        else print_at(0, 1, "CATAPULT: SIEGE RNG 2   B=CNCL");
    } else if (tile_fog == FOG_UNEXPLORED) {
        print_at(0, 1, "UNCHARTED FOG OF WAR          ");
    } else if (hover_u != -1 && units[hover_u].owner == 1 && units[hover_u].type == UNIT_SETTLER) {
        print_at(0, 1, "SETTLER: A=SELECT  B=NEW CITY ");
    } else if (hover_u != -1 && units[hover_u].owner == 2 && tile_fog == FOG_VISIBLE && units[hover_u].type == UNIT_SETTLER) {
        print_at(0, 1, "ENEMY SETTLER! STOP IT!       ");
    } else if (world[cur_y][cur_x] == 5) {
        print_at(0, 1, "CITY: B=BUILD  SEL:TECH L:SAVE");
    } else if (world[cur_y][cur_x] == 6) {
        print_at(0, 1, "AI CITADEL: CAPTURE ALL TO WIN");
    } else if (world[cur_y][cur_x] == 7) {
        print_at(0, 1, "RUINS: MOVE UNIT FOR +10 SCI  ");
    } else if (world[cur_y][cur_x] == 3) {
        print_at(0, 1, "MOUNTAIN: +3 SCI TO ADJ CITY  ");
    } else {
        print_at(0, 1, "A:SEL  SEL:TECH  L:SAVE ST:END");
    }
}

void draw_tech_menu(void) {
    char buf[48];
    uint8_t row_idx, t;
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    sprintf(buf, "%s TECH TREE (1-6)", civ_names[player_civ]);
    print_at(3, 1, buf);
    sprintf(buf, "SCIENCE: %u   TIER: %u/6", science, tech_unlocked);
    print_at(3, 2, buf);

    for (row_idx = 0; row_idx < 4; row_idx++) {
        t = tech_scroll + row_idx;
        if (t >= NUM_TECHS) break;
        uint8_t y = 4 + row_idx * 3;
        sprintf(buf, "%c%s %s", (menu_idx == t) ? '>' : ' ',
                tech_names[t], (tech_unlocked > t) ? "[DONE]" : "");
        print_at(2, y, buf);
        print_at(5, y + 1, tech_descs[t]);
    }

    print_at(2, 17, "UP/DN:SCROLL  A:RESEARCH B:MAP");
}

void draw_city_menu(void) {
    int8_t c_idx = city_at(cur_x, cur_y);
    uint8_t has_lib = (c_idx != -1) ? cities[c_idx].has_library : 0;
    uint8_t lib_sci = ((tech_unlocked >= 5) ? 6 : 4) + ((player_civ == CIV_GREECE) ? 2 : 0);
    uint8_t settler_cost = (player_civ == CIV_EGYPT) ? 8 : 10;
    uint8_t w_hp = 3 + ((tech_unlocked >= 4) ? 1 : 0) + ((player_civ == CIV_ROME) ? 1 : 0);
    uint8_t w_atk = 2 + ((tech_unlocked >= 4) ? 1 : 0) + ((player_civ == CIV_ROME) ? 1 : 0)
                      + ((player_civ == CIV_VIKINGS) ? 1 : 0);
    uint8_t cat_atk = 4 + ((tech_unlocked >= 4) ? 1 : 0) + ((player_civ == CIV_VIKINGS) ? 1 : 0);
    char buf[48];

    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    sprintf(buf, "%s CITY (PROD: %u)", civ_names[player_civ], prod);
    print_at(3, 1, buf);

    sprintf(buf, "%c1. WARRIOR (6P) HP:%u ATK:%u", (menu_idx == 0) ? '>' : ' ', w_hp, w_atk);
    print_at(2, 3, buf);

    sprintf(buf, "%c2. ARCHER  (8P) %s", (menu_idx == 1) ? '>' : ' ',
            (tech_unlocked >= 1) ? "RNG:2" : "[ARCHERY]");
    print_at(2, 6, buf);

    sprintf(buf, "%c3. SETTLER (%uP) NEW CITY", (menu_idx == 2) ? '>' : ' ', settler_cost);
    print_at(2, 9, buf);

    sprintf(buf, "%c4. LIBRARY (8P) +%u SCI %s", (menu_idx == 3) ? '>' : ' ',
            lib_sci, has_lib ? "[OK]" : "");
    print_at(2, 12, buf);

    if (tech_unlocked >= 5) {
        sprintf(buf, "%c5. CATAPULT(12P) SIEGE ATK:%u", (menu_idx == 4) ? '>' : ' ', cat_atk);
    } else {
        sprintf(buf, "%c5. CATAPULT(12P) [MATH TECH]", (menu_idx == 4) ? '>' : ' ');
    }
    print_at(2, 15, buf);

    print_at(3, 18, "A: BUILD        B: BACK TO MAP");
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
            cities[i].has_library = 0;
            world[y][x] = (owner == 1) ? 5 : 6;
            return 1;
        }
    }
    return 0;
}

void spawn_unit(uint8_t owner, uint8_t type, uint8_t x, uint8_t y) {
    uint8_t i;
    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) {
            units[i].active = 1;
            units[i].owner = owner;
            units[i].type = type;
            units[i].x = x;
            units[i].y = y;
            units[i].moves = 1;
            units[i].dest_x = x;
            units[i].dest_y = y;
            if (owner == 1) {
                uint8_t tech_bonus = (tech_unlocked >= 4) ? 1 : 0;
                uint8_t rome_bonus = (player_civ == CIV_ROME && type == UNIT_WARRIOR) ? 1 : 0;
                if (type == UNIT_SETTLER) units[i].max_hp = 2;
                else if (type == UNIT_WARRIOR) units[i].max_hp = 3 + tech_bonus + rome_bonus;
                else if (type == UNIT_CATAPULT) units[i].max_hp = 3 + tech_bonus;
                else units[i].max_hp = 2 + tech_bonus;
            } else {
                uint8_t ai_rome_bonus = (ai_civ == CIV_ROME && type == UNIT_WARRIOR) ? 1 : 0;
                if (type == UNIT_SETTLER) units[i].max_hp = 2;
                else if (type == UNIT_CATAPULT) units[i].max_hp = 3;
                else units[i].max_hp = (hard_mode ? 3 : 2) + ai_rome_bonus;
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
                    uint8_t city_def = ((tech_unlocked >= 3) ? 1 : 0)
                                     + ((player_civ == CIV_EGYPT) ? 1 : 0);
                    if (world[ny][nx] == 5 && city_def > 0) {
                        dmg = (dmg > city_def) ? (dmg - city_def) : 1;
                    }
                    play_sfx(3);
                    if (units[target].hp <= dmg) units[target].active = 0;
                    else units[target].hp -= dmg;
                    return;
                }
                if (target == -1 && world[ny][nx] == 5) {
                    units[u_idx].x = (uint8_t)nx;
                    units[u_idx].y = (uint8_t)ny;
                    int8_t cap_c = city_at((uint8_t)nx, (uint8_t)ny);
                    if (cap_c != -1) {
                        cities[cap_c].owner = 2;
                        cities[cap_c].has_library = 0;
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
}

void enter_map_mode(void) {
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(27);
    uint16_t i;
    clear_hud_layer();
    for (i = 0; i < 64; i++) hud_map[i] = 0;
    REG_DISPCNT = MODE_0 | BG0_ENABLE | BG1_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;
    refresh_visibility_and_map();
    update_camera();
    draw_hud();
    update_sprites();
}

void start_new_game(void) {
    uint8_t i;

    cur_map_w = map_dims[map_size_idx];
    cur_map_h = map_dims[map_size_idx];

    generate_random_map();

    uint8_t offset = 1 + rand_range(NUM_CIVS - 1);
    ai_civ = (player_civ + offset) % NUM_CIVS;

    for (i = 0; i < MAX_UNITS; i++) units[i].active = 0;
    for (i = 0; i < MAX_CITIES; i++) cities[i].active = 0;

    cur_x = 2;
    cur_y = 3;
    cam_x = 0;
    cam_y = 0;
    selected_unit = -1;
    menu_idx = 0;
    turn = 1;

    prod = (player_civ == CIV_VIKINGS) ? 10 : 6;
    science = 4;
    ai_prod = (ai_civ == CIV_VIKINGS) ? 8 : 4;
    tech_unlocked = (player_civ == CIV_VIKINGS) ? 2 : 0;
    tech_scroll = 0;
    game_over = 0;
    event_msg = 5;
    ui_mode = 0;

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

    play_sfx(4);
    enter_map_mode();
}

void check_ruins(uint8_t x, uint8_t y) {
    if (world[y][x] == 7) {
        world[y][x] = 1;
        science += 10;
        prod += 5;
        event_msg = 1;
        play_sfx(4);
    }
}

void end_turn(void) {
    uint8_t i, c;
    uint8_t ai_atk = (hard_mode ? 3 : 2)
                   + ((ai_civ == CIV_ROME || ai_civ == CIV_VIKINGS) ? 1 : 0);
    uint8_t ai_can_sail = (ai_civ == CIV_VIKINGS || turn >= 8);
    uint8_t masonry_bonus = (tech_unlocked >= 3) ? 2 : 0;
    uint8_t civ_prod_bonus = (player_civ == CIV_ROME) ? 1 : ((player_civ == CIV_EGYPT) ? 3 : 0);
    uint8_t civ_sci_bonus = (player_civ == CIV_GREECE) ? 3 : 0;
    uint8_t lib_sci = ((tech_unlocked >= 5) ? 6 : 4) + ((player_civ == CIV_GREECE) ? 2 : 0);

    turn++;
    event_msg = 0;
    play_sfx(2);

    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == 1) {
            uint8_t mtn_bonus = count_adj_terrain(cities[i].x, cities[i].y, 3) * 3;
            uint8_t for_bonus = count_adj_terrain(cities[i].x, cities[i].y, 2) * 2;
            uint8_t lib_bonus = cities[i].has_library ? lib_sci : 0;
            prod += 4 + for_bonus + masonry_bonus + civ_prod_bonus;
            science += 4 + mtn_bonus + lib_bonus + civ_sci_bonus;
        }
    }

    uint8_t ai_city_count = count_cities(2);
    uint8_t ai_civ_prod = (ai_civ == CIV_ROME) ? 1 : ((ai_civ == CIV_EGYPT) ? 2 : 0);
    ai_prod += ai_city_count * ((hard_mode ? 4 : 3) + ai_civ_prod);

    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) continue;
        units[i].moves = 1;

        if (units[i].owner == 1) {
            if (world[units[i].y][units[i].x] == 5 && units[i].hp < units[i].max_hp) {
                units[i].hp++;
            }
        } else if (units[i].type == UNIT_SETTLER) {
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

            ai_step_toward(i, tx, ty, ai_can_sail, 1, ai_atk);
        }
    }

    uint8_t dummy_x, dummy_y;
    uint8_t max_ai_cities = 5 + map_size_idx;
    uint8_t ai_settler_cost = (ai_civ == CIV_EGYPT) ? 10 : 12;
    uint8_t can_expand = (count_cities(2) < max_ai_cities && count_units(2, UNIT_SETTLER) == 0 &&
                          find_ai_city_site(cur_map_w - 4, cur_map_h / 2, &dummy_x, &dummy_y));

    if (can_expand && ai_prod >= ai_settler_cost) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && world[cities[c].y][cities[c].x] == 6) {
                if (unit_at(cities[c].x, cities[c].y) == -1) {
                    ai_prod -= ai_settler_cost;
                    spawn_unit(2, UNIT_SETTLER, cities[c].x, cities[c].y);
                    break;
                }
            }
        }
    } else if (ai_prod >= 8) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && world[cities[c].y][cities[c].x] == 6) {
                if (unit_at(cities[c].x, cities[c].y) == -1) {
                    ai_prod -= 8;
                    spawn_unit(2, UNIT_WARRIOR, cities[c].x, cities[c].y);
                    break;
                }
            }
        }
    }

    selected_unit = -1;
    refresh_visibility_and_map();
    draw_hud();
    update_sprites();
}

int main(void) {
    uint8_t i;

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
        anim_timer++;
        rng_state = (rng_state << 1) ^ (rng_state >> 31) ^ (uint32_t)pressed ^ (uint32_t)REG_VCOUNT;
        update_music();

        if (pressed) {
            if (ui_mode == 3) {
                uint8_t max_opt = has_save_file ? 3 : 2;
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    play_sfx(1);
                    draw_title_screen();
                } else if ((pressed & KEY_DOWN) && menu_idx < max_opt) {
                    menu_idx++;
                    play_sfx(1);
                    draw_title_screen();
                } else if (pressed & (KEY_A | KEY_START)) {
                    if (has_save_file && menu_idx == 0) {
                        if (load_game_from_sram()) {
                            play_sfx(4);
                            enter_map_mode();
                        }
                    } else if ((!has_save_file && menu_idx == 0) || (has_save_file && menu_idx == 1)) {
                        ui_mode = 5;
                        menu_idx = player_civ;
                        play_sfx(2);
                        draw_civ_select_screen();
                    } else if ((!has_save_file && menu_idx == 1) || (has_save_file && menu_idx == 2)) {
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
                    ui_mode = 6;
                    menu_idx = 0;
                    play_sfx(2);
                    draw_setup_screen();
                } else if (pressed & KEY_B) {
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
                } else if ((pressed & KEY_DOWN) && menu_idx < 2) {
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
                        start_new_game();
                    }
                } else if (pressed & KEY_B) {
                    ui_mode = 5;
                    menu_idx = player_civ;
                    play_sfx(1);
                    draw_civ_select_screen();
                }
            }
            else if (ui_mode == 7) {
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    play_sfx(1);
                    draw_pause_menu();
                } else if ((pressed & KEY_DOWN) && menu_idx < 3) {
                    menu_idx++;
                    play_sfx(1);
                    draw_pause_menu();
                } else if (pressed & (KEY_A | KEY_START)) {
                    if (menu_idx == 0) {
                        ui_mode = 0;
                        play_sfx(1);
                        enter_map_mode();
                    } else if (menu_idx == 1) {
                        save_game_to_sram();
                        event_msg = 7;
                        ui_mode = 0;
                        play_sfx(4);
                        enter_map_mode();
                    } else if (menu_idx == 2) {
                        music_on = !music_on;
                        if (music_on) {
                            init_audio();
                            music_tick = 12;
                            play_sfx(2);
                        }
                        draw_pause_menu();
                    } else if (menu_idx == 3) {
                        save_game_to_sram();
                        ui_mode = 3;
                        menu_idx = 0;
                        play_sfx(4);
                        hide_all_sprites();
                        draw_title_screen();
                    }
                } else if (pressed & (KEY_B | KEY_L | KEY_R)) {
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
                    check_save_exists();
                    ui_mode = 3;
                    menu_idx = 0;
                    hide_all_sprites();
                    draw_title_screen();
                }
            }
            else if (ui_mode == 0) {
                if (pressed & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN)) {
                    event_msg = 0;
                    if ((pressed & KEY_LEFT) && cur_x > 0) cur_x--;
                    if ((pressed & KEY_RIGHT) && cur_x < cur_map_w - 1) cur_x++;
                    if ((pressed & KEY_UP) && cur_y > 0) cur_y--;
                    if ((pressed & KEY_DOWN) && cur_y < cur_map_h - 1) cur_y++;
                    play_sfx(1);
                    update_camera();
                    draw_hud();
                }

                if (pressed & (KEY_L | KEY_R)) {
                    ui_mode = 7;
                    menu_idx = 0;
                    play_sfx(2);
                    update_sprites();
                    draw_pause_menu();
                } else if (pressed & KEY_SELECT) {
                    ui_mode = 1;
                    menu_idx = 0;
                    tech_scroll = 0;
                    play_sfx(2);
                    update_sprites();
                    draw_tech_menu();
                } else if (pressed & KEY_A) {
                    int8_t target_u = unit_at(cur_x, cur_y);
                    if (selected_unit == -1) {
                        if (target_u != -1 && units[target_u].owner == 1 && units[target_u].moves > 0) {
                            selected_unit = target_u;
                            play_sfx(2);
                        }
                    } else {
                        Unit *u = &units[selected_unit];
                        uint8_t dist_x = iabs((int8_t)cur_x - (int8_t)u->x);
                        uint8_t dist_y = iabs((int8_t)cur_y - (int8_t)u->y);
                        uint8_t max_dist = (dist_x > dist_y) ? dist_x : dist_y;

                        uint8_t atk = (u->type == UNIT_CATAPULT) ? 4 : 2;
                        if (tech_unlocked >= 4) atk++;
                        if (u->type == UNIT_WARRIOR && player_civ == CIV_ROME) atk++;
                        if (player_civ == CIV_VIKINGS && u->type > UNIT_SETTLER) atk++;
                        if (u->type == UNIT_CATAPULT && world[cur_y][cur_x] == 6) atk++;

                        if ((u->type == UNIT_ARCHER || u->type == UNIT_CATAPULT) &&
                            max_dist >= 1 && max_dist <= 2 && target_u != -1 && units[target_u].owner == 2 &&
                            fog[cur_y][cur_x] == FOG_VISIBLE) {
                            if (units[target_u].hp <= atk) units[target_u].active = 0;
                            else units[target_u].hp -= atk;
                            u->moves = 0;
                            play_sfx(3);
                        }
                        else if (max_dist == 1) {
                            uint8_t passable = (world[cur_y][cur_x] != 4 || tech_unlocked >= 2);
                            if (passable) {
                                if (target_u != -1 && units[target_u].owner == 2) {
                                    play_sfx(3);
                                    if (units[target_u].hp <= atk) {
                                        units[target_u].active = 0;
                                        u->x = cur_x;
                                        u->y = cur_y;
                                        check_ruins(cur_x, cur_y);
                                    } else {
                                        units[target_u].hp -= atk;
                                        if (u->hp > 1) u->hp -= 1;
                                    }
                                    u->moves = 0;
                                } else if (target_u == -1) {
                                    u->x = cur_x;
                                    u->y = cur_y;
                                    u->moves = 0;
                                    play_sfx(2);
                                    check_ruins(cur_x, cur_y);
                                    if (world[cur_y][cur_x] == 6) {
                                        int8_t cap_c = city_at(cur_x, cur_y);
                                        if (cap_c != -1) cities[cap_c].owner = 1;
                                        world[cur_y][cur_x] = 5;
                                        event_msg = 3;
                                        play_sfx(4);
                                        if (count_cities(2) == 0) game_over = 1;
                                    }
                                }
                            }
                        }
                        selected_unit = -1;
                        refresh_visibility_and_map();
                    }
                    draw_hud();
                } else if (pressed & KEY_B) {
                    int8_t hover_u = unit_at(cur_x, cur_y);
                    int8_t settler_idx = -1;

                    if (selected_unit != -1 && units[selected_unit].type == UNIT_SETTLER) {
                        settler_idx = selected_unit;
                    } else if (hover_u != -1 && units[hover_u].owner == 1 && units[hover_u].type == UNIT_SETTLER) {
                        settler_idx = hover_u;
                    }

                    if (settler_idx != -1) {
                        if (found_city(1, units[settler_idx].x, units[settler_idx].y)) {
                            units[settler_idx].active = 0;
                            selected_unit = -1;
                            event_msg = 2;
                            play_sfx(4);
                            refresh_visibility_and_map();
                        }
                        draw_hud();
                    } else if (world[cur_y][cur_x] == 5) {
                        selected_unit = -1;
                        ui_mode = 2;
                        menu_idx = 0;
                        play_sfx(2);
                        update_sprites();
                        draw_city_menu();
                    } else if (selected_unit != -1) {
                        selected_unit = -1;
                        play_sfx(1);
                        draw_hud();
                    }
                } else if (pressed & KEY_START) {
                    end_turn();
                }
            }
            else if (ui_mode == 1) {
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
                    if (menu_idx == tech_unlocked && science >= tech_costs[menu_idx]) {
                        science -= tech_costs[menu_idx];
                        tech_unlocked++;
                        play_sfx(4);

                        if (tech_unlocked == 4) {
                            for (i = 0; i < MAX_UNITS; i++) {
                                if (units[i].active && units[i].owner == 1 && units[i].type > UNIT_SETTLER) {
                                    units[i].max_hp++;
                                    units[i].hp++;
                                }
                            }
                        }
                        if (tech_unlocked == NUM_TECHS) {
                            game_over = 3;
                            ui_mode = 0;
                        }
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
                uint8_t settler_cost = (player_civ == CIV_EGYPT) ? 8 : 10;

                if (pressed & KEY_UP) {
                    if (menu_idx > 0) menu_idx--;
                    else menu_idx = 4;
                    play_sfx(1);
                } else if (pressed & KEY_DOWN) {
                    if (menu_idx < 4) menu_idx++;
                    else menu_idx = 0;
                    play_sfx(1);
                }

                if (pressed & KEY_A) {
                    if (menu_idx == 0 && prod >= 6 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 6; spawn_unit(1, UNIT_WARRIOR, cur_x, cur_y);
                        play_sfx(4); ui_mode = 0;
                    } else if (menu_idx == 1 && tech_unlocked >= 1 && prod >= 8 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 8; spawn_unit(1, UNIT_ARCHER, cur_x, cur_y);
                        play_sfx(4); ui_mode = 0;
                    } else if (menu_idx == 2 && prod >= settler_cost && unit_at(cur_x, cur_y) == -1) {
                        prod -= settler_cost; spawn_unit(1, UNIT_SETTLER, cur_x, cur_y);
                        play_sfx(4); ui_mode = 0;
                    } else if (menu_idx == 3 && prod >= 8 && c_idx != -1 && !cities[c_idx].has_library) {
                        prod -= 8; cities[c_idx].has_library = 1;
                        play_sfx(4); ui_mode = 0;
                    } else if (menu_idx == 4 && tech_unlocked >= 5 && prod >= 12 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 12; spawn_unit(1, UNIT_CATAPULT, cur_x, cur_y);
                        play_sfx(4); ui_mode = 0;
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
