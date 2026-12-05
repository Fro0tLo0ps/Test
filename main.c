#include <gba.h>
#include <stdint.h>
#include <stdio.h>

#define MAP_W 16
#define MAP_H 16
#define VIEW_W 15
#define VIEW_H 9
#define MAX_UNITS 24
#define MAX_CITIES 12
#define TILE_OFFSET 64
#define NUM_TECHS 6

// 4bpp (16 colors per tile) 8x8 font bitmaps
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

const uint8_t bg_tiles_2bpp[] = {
    // 0: Black/HUD
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    // 1: Plains
    0x00,0x00,0x00,0x00,0x10,0x00,0x28,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x04,0x00,
    0x00,0x00,0x04,0x00,0x0A,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x40,0x00,0xA0,0x00,
    0x00,0x00,0x02,0x00,0x05,0x00,0x00,0x00, 0x00,0x00,0x20,0x00,0x50,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x08,0x00,0x14,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00,
    // 2: Forest
    0x08,0x08,0x1C,0x14,0x3E,0x2A,0x1C,0x14, 0x3E,0x2A,0x7F,0x55,0x08,0x08,0x08,0x08,
    0x00,0x00,0x10,0x10,0x38,0x28,0x7C,0x54, 0x38,0x28,0x7C,0x54,0xFE,0xAA,0x10,0x10,
    0x00,0x00,0x20,0x20,0x70,0x50,0xF8,0xA8, 0x70,0x50,0xF8,0xA8,0x20,0x20,0x20,0x20,
    0x04,0x04,0x0E,0x0A,0x1F,0x15,0x0E,0x0A, 0x1F,0x15,0x3F,0x2B,0x04,0x04,0x00,0x00,
    // 3: Mountain
    0x02,0x02,0x07,0x05,0x0F,0x0B,0x1F,0x17, 0x3F,0x2F,0x7F,0x5F,0xFF,0xBF,0xFF,0xBF,
    0x80,0x80,0xE0,0xC0,0xF0,0xE0,0xF8,0xF0, 0xFC,0xF8,0xFE,0xFC,0xFF,0xFE,0xFF,0xFE,
    0xFF,0xBF,0xFF,0xBF,0xFF,0xDF,0xFF,0xEF, 0xFF,0xF7,0xFF,0xFB,0xFF,0xFD,0xFF,0xFF,
    0xFF,0xFE,0xFF,0xFE,0xFF,0xFD,0xFF,0xFB, 0xFF,0xF7,0xFF,0xEF,0xFF,0xDF,0xFF,0xFF,
    // 4: Water
    0x00,0xFF,0x00,0xFF,0x38,0xC7,0x44,0xBB, 0x00,0xFF,0x00,0xFF,0x07,0xF8,0x08,0xF7,
    0x00,0xFF,0x00,0xFF,0x0E,0xF1,0x11,0xEE, 0x00,0xFF,0x00,0xFF,0x70,0x8F,0x88,0x77,
    0x00,0xFF,0x07,0xF8,0x08,0xF7,0x00,0xFF, 0x00,0xFF,0x38,0xC7,0x44,0xBB,0x00,0xFF,
    0x00,0xFF,0x70,0x8F,0x88,0x77,0x00,0xFF, 0x00,0xFF,0x0E,0xF1,0x11,0xEE,0x00,0xFF,
    // 5: Player City
    0x54,0x54,0x7C,0x44,0x7C,0x6C,0x7C,0x44, 0x7F,0x41,0x7F,0x55,0x7F,0x41,0x7F,0x41,
    0x2A,0x2A,0x3E,0x22,0x3E,0x36,0x3E,0x22, 0xFE,0x82,0xFE,0xAA,0xFE,0x82,0xFE,0x82,
    0x7F,0x41,0x7F,0x5D,0x7F,0x41,0x7F,0x47, 0x7F,0x4F,0x7F,0x4F,0x7F,0x4F,0xFF,0xFF,
    0xFE,0x82,0xFE,0xBA,0xFE,0x82,0xFE,0xE2, 0xFE,0xF2,0xFE,0xF2,0xFE,0xF2,0xFF,0xFF,
    // 6: Enemy Citadel
    0x10,0x10,0x38,0x38,0x38,0x28,0x7C,0x7C, 0x7C,0x54,0xFE,0xFE,0xFE,0xBA,0xFF,0xFF,
    0x08,0x08,0x1C,0x1C,0x1C,0x14,0x3E,0x3E, 0x3E,0x2A,0x7F,0x7F,0x7F,0x5D,0xFF,0xFF,
    0xFF,0xD7,0xFF,0xFF,0xFF,0xEF,0xFF,0xE7, 0xFF,0xE7,0xFF,0xE7,0xFF,0xFF,0xFF,0xFF,
    0xFF,0xEB,0xFF,0xFF,0xFF,0xF7,0xFF,0xE7, 0xFF,0xE7,0xFF,0xE7,0xFF,0xFF,0xFF,0xFF,
    // 7: Ancient Ruins
    0x00,0x00,0x1F,0x1F,0x3F,0x20,0x1F,0x1F, 0x0E,0x0A,0x0E,0x0A,0x0E,0x0A,0x0E,0x0A,
    0x00,0x00,0xF8,0xF8,0xFC,0x04,0xF8,0xF8, 0x70,0x50,0x70,0x50,0x70,0x50,0x70,0x50,
    0x0E,0x0A,0x0E,0x0A,0x1F,0x1F,0x3F,0x20, 0x7F,0x40,0x00,0x00,0x04,0x00,0x0A,0x00,
    0x70,0x50,0x70,0x50,0xF8,0xF8,0xFC,0x04, 0xFE,0x02,0x00,0x00,0x20,0x00,0x50,0x00
};

const uint8_t spr_tiles_2bpp[] = {
    // 0: Cursor (16x16 brackets)
    0xF0,0xF0,0x80,0x80,0x80,0x80,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x0F,0x0F,0x01,0x01,0x01,0x01,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x80,0x80,0x80,0x80,0xF0,0xF0,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x01,0x01,0x01,0x01,0x0F,0x0F,
    // 1: Settler (16x16)
    0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01, 0x01,0x01,0x03,0x02,0x07,0x04,0x0F,0x08,
    0xC0,0xC0,0x40,0xC0,0xC0,0xC0,0x00,0x00, 0x00,0x00,0xC0,0x40,0xE0,0x20,0xF0,0x10,
    0x0F,0x0B,0x0F,0x08,0x0F,0x0F,0x07,0x07, 0x06,0x04,0x06,0x04,0x00,0x00,0x00,0x00,
    0xF0,0xD0,0xF0,0x10,0xF0,0xF0,0xE0,0xE0, 0x60,0x20,0x60,0x20,0x00,0x00,0x00,0x00,
    // 2: Warrior (16x16)
    0x01,0x01,0x03,0x02,0x03,0x03,0x01,0x01, 0x04,0x04,0x07,0x05,0x0F,0x0D,0x0F,0x0D,
    0x80,0x80,0xC0,0x40,0xC0,0xC0,0x80,0x80, 0x00,0x00,0xE0,0xA0,0xF0,0xB0,0xF0,0xB0,
    0x07,0x05,0x03,0x03,0x03,0x02,0x02,0x02, 0x02,0x02,0x06,0x06,0x00,0x00,0x00,0x00,
    0xE0,0xA0,0xC0,0xC0,0xC0,0x40,0x40,0x40, 0x40,0x40,0x60,0x60,0x00,0x00,0x00,0x00,
    // 3: Archer (16x16)
    0x01,0x01,0x03,0x02,0x03,0x03,0x01,0x01, 0x03,0x03,0x07,0x05,0x07,0x07,0x0F,0x0D,
    0x80,0x80,0xC0,0x40,0xC0,0xC0,0x80,0x80, 0xE0,0xE0,0xD0,0x90,0xD0,0xD0,0x90,0x90,
    0x07,0x07,0x03,0x03,0x03,0x02,0x02,0x02, 0x02,0x02,0x06,0x06,0x00,0x00,0x00,0x00,
    0xD0,0xD0,0xE0,0xE0,0xC0,0x40,0x40,0x40, 0x40,0x40,0x60,0x60,0x00,0x00,0x00,0x00,
    // 4: Enemy Warlord (16x16)
    0x08,0x08,0x0C,0x08,0x07,0x03,0x05,0x07, 0x03,0x03,0x0F,0x0D,0x0F,0x0F,0x0D,0x0F,
    0x10,0x10,0x30,0x10,0xE0,0xC0,0xA0,0xE0, 0xC0,0xC0,0xF0,0xB0,0xF0,0xF0,0xB0,0xF0,
    0x07,0x07,0x03,0x03,0x03,0x02,0x02,0x02, 0x06,0x06,0x0E,0x0E,0x00,0x00,0x00,0x00,
    0xE0,0xE0,0xC0,0xC0,0xC0,0x40,0x40,0x40, 0x60,0x60,0x70,0x70,0x00,0x00,0x00,0x00
};

const uint8_t terrain_pal[] = { 0, 0, 1, 2, 3, 4, 5, 6 };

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
    "+1 ARCHER ATK & +6 LIB",
    "LAUNCH SPACE VICTORY!"
};

// Unit types: 1=Settler, 2=Warrior, 3=Archer
typedef struct {
    uint8_t active, owner, type, x, y, hp, max_hp, moves, dest_x, dest_y;
} Unit;

typedef struct {
    uint8_t active, owner, x, y, has_library;
} City;

const uint8_t base_world[MAP_H][MAP_W] = {
    {4,4,4,1,7,2,3,4,4,3,3,2,1,7,4,4},
    {4,4,1,1,2,3,3,4,1,1,2,2,1,1,1,4},
    {4,1,1,2,1,1,4,4,1,7,1,4,4,1,2,1},
    {1,1,2,1,1,1,4,1,1,2,1,4,1,1,1,1},
    {1,2,1,1,2,1,1,1,2,1,1,1,1,2,3,1},
    {3,1,1,1,1,4,4,1,1,1,4,4,1,1,3,3},
    {3,3,2,1,4,4,4,4,2,1,4,4,1,2,1,1},
    {4,1,1,1,4,4,1,7,1,4,4,1,1,1,2,1},
    {4,1,2,2,1,4,1,2,1,4,1,1,2,1,1,4},
    {1,1,3,3,1,1,1,1,1,1,1,2,3,1,1,4},
    {1,2,3,1,1,2,4,4,2,1,4,4,3,2,1,1},
    {1,1,1,1,2,1,4,4,1,1,4,4,1,1,1,1},
    {4,1,7,1,1,1,4,1,1,2,1,1,1,2,1,4},
    {4,4,1,2,1,4,4,1,2,3,1,4,1,1,1,4},
    {4,4,4,1,1,4,4,4,3,3,4,4,4,1,4,4},
    {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4}
};

uint8_t world[MAP_H][MAP_W];
Unit units[MAX_UNITS];
City cities[MAX_CITIES];

uint8_t cur_x = 2, cur_y = 3;
uint8_t cam_x = 0, cam_y = 0;
int8_t selected_unit = -1;
uint16_t turn = 1;
uint16_t prod = 6, science = 4;
uint16_t ai_prod = 4;

uint8_t tech_unlocked = 0;
uint8_t hard_mode = 0;
uint8_t music_on = 1;
uint8_t ui_mode = 3; // 0=Map, 1=Tech, 2=City, 3=Title, 4=Help
uint8_t menu_idx = 0;
uint8_t tech_scroll = 0;
uint8_t game_over = 0;
uint8_t anim_timer = 0;
uint8_t event_msg = 0;

uint8_t music_step = 0;
uint8_t music_tick = 12;
uint8_t sfx_hold = 0;

uint8_t iabs(int8_t v) { return (v < 0) ? -v : v; }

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
    uint8_t step_len = (ui_mode == 3) ? 12 : 16;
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

void load_2bpp_to_4bpp(uint32_t *dst_tile, const uint8_t *src_2bpp) {
    uint8_t row, col;
    for (row = 0; row < 8; row++) {
        uint8_t lo = src_2bpp[row * 2];
        uint8_t hi = src_2bpp[row * 2 + 1];
        uint32_t packed_row = 0;
        for (col = 0; col < 8; col++) {
            uint8_t bit = 7 - col;
            uint32_t px = (((hi >> bit) & 1) << 1) | ((lo >> bit) & 1);
            packed_row |= (px << (col * 4));
        }
        dst_tile[row] = packed_row;
    }
}

void init_graphics(void) {
    uint8_t g, row, col, t;
    uint32_t *bg_vram = (uint32_t *)CHAR_BASE_BLOCK(0);
    uint32_t *obj_vram = (uint32_t *)OBJ_BASE_ADR;

    BG_PALETTE[0]  = RGB5(0, 0, 0);
    BG_PALETTE[1]  = RGB5(22, 30, 18);
    BG_PALETTE[2]  = RGB5(10, 22, 10);
    BG_PALETTE[3]  = RGB5(31, 31, 31);

    BG_PALETTE[16 + 0] = RGB5(22, 30, 18);
    BG_PALETTE[16 + 1] = RGB5(8, 24, 10);
    BG_PALETTE[16 + 2] = RGB5(2, 14, 5);
    BG_PALETTE[16 + 3] = RGB5(2, 6, 3);

    BG_PALETTE[32 + 0] = RGB5(22, 30, 18);
    BG_PALETTE[32 + 1] = RGB5(22, 23, 25);
    BG_PALETTE[32 + 2] = RGB5(12, 13, 15);
    BG_PALETTE[32 + 3] = RGB5(4, 5, 7);

    BG_PALETTE[48 + 0] = RGB5(31, 31, 31);
    BG_PALETTE[48 + 1] = RGB5(12, 26, 31);
    BG_PALETTE[48 + 2] = RGB5(3, 12, 26);
    BG_PALETTE[48 + 3] = RGB5(1, 4, 14);

    BG_PALETTE[64 + 0] = RGB5(22, 30, 18);
    BG_PALETTE[64 + 1] = RGB5(6, 14, 30);
    BG_PALETTE[64 + 2] = RGB5(28, 22, 4);
    BG_PALETTE[64 + 3] = RGB5(2, 5, 14);

    BG_PALETTE[80 + 0] = RGB5(22, 30, 18);
    BG_PALETTE[80 + 1] = RGB5(28, 5, 5);
    BG_PALETTE[80 + 2] = RGB5(16, 2, 2);
    BG_PALETTE[80 + 3] = RGB5(4, 2, 3);

    BG_PALETTE[96 + 0] = RGB5(22, 30, 18);
    BG_PALETTE[96 + 1] = RGB5(30, 25, 10);
    BG_PALETTE[96 + 2] = RGB5(20, 14, 4);
    BG_PALETTE[96 + 3] = RGB5(8, 5, 2);

    SPRITE_PALETTE[1] = RGB5(31, 28, 4);
    SPRITE_PALETTE[2] = RGB5(26, 16, 0);
    SPRITE_PALETTE[3] = RGB5(0, 0, 0);

    SPRITE_PALETTE[16 + 1] = RGB5(14, 24, 31);
    SPRITE_PALETTE[16 + 2] = RGB5(4, 10, 28);
    SPRITE_PALETTE[16 + 3] = RGB5(1, 3, 10);

    SPRITE_PALETTE[32 + 1] = RGB5(31, 10, 8);
    SPRITE_PALETTE[32 + 2] = RGB5(20, 2, 2);
    SPRITE_PALETTE[32 + 3] = RGB5(4, 0, 0);

    for (g = 0; g < 48; g++) {
        for (row = 0; row < 8; row++) {
            uint8_t bits = font_1bpp[g][row];
            uint32_t packed = 0;
            for (col = 0; col < 8; col++) {
                if ((bits >> (7 - col)) & 1) packed |= (3u << (col * 4));
            }
            bg_vram[g * 8 + row] = packed;
        }
    }

    for (t = 0; t < 32; t++) {
        load_2bpp_to_4bpp(&bg_vram[(TILE_OFFSET + t) * 8], &bg_tiles_2bpp[t * 16]);
    }

    for (t = 0; t < 20; t++) {
        load_2bpp_to_4bpp(&obj_vram[t * 8], &spr_tiles_2bpp[t * 16]);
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
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(30);
    while (*str && sx < 30) {
        hud_map[sy * 32 + sx] = char_to_tile(*str++);
        sx++;
    }
}

void clear_hud_layer(void) {
    uint16_t *hud_map = (uint16_t *)SCREEN_BASE_BLOCK(30);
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

uint8_t count_adj_terrain(uint8_t cx, uint8_t cy, uint8_t terrain) {
    uint8_t count = 0;
    int8_t dx, dy;
    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            int8_t nx = (int8_t)cx + dx;
            int8_t ny = (int8_t)cy + dy;
            if (nx >= 0 && nx < MAP_W && ny >= 0 && ny < MAP_H) {
                if (world[ny][nx] == terrain) count++;
            }
        }
    }
    return count;
}

void hide_all_sprites(void) {
    uint8_t i;
    for (i = 0; i < 32; i++) OAM[i].attr0 = OBJ_DISABLE;
}

void draw_meta_tile(uint8_t tile_id, uint8_t sx, uint8_t sy) {
    uint16_t *map = (uint16_t *)SCREEN_BASE_BLOCK(31);
    uint16_t base = TILE_OFFSET + (tile_id * 4);
    uint16_t pal = (uint16_t)terrain_pal[tile_id] << 12;

    map[sy * 32 + sx]           = base | pal;
    map[sy * 32 + (sx + 1)]     = (base + 1) | pal;
    map[(sy + 1) * 32 + sx]     = (base + 2) | pal;
    map[(sy + 1) * 32 + (sx + 1)] = (base + 3) | pal;
}

void draw_map(void) {
    uint8_t x, y;
    for (y = 0; y < MAP_H; y++) {
        for (x = 0; x < MAP_W; x++) {
            draw_meta_tile(world[y][x], x * 2, y * 2);
        }
    }
}

void update_camera(void) {
    if (cur_x < 7) cam_x = 0;
    else if (cur_x > MAP_W - 8) cam_x = MAP_W - VIEW_W;
    else cam_x = cur_x - 7;

    if (cur_y < 4) cam_y = 0;
    else if (cur_y > MAP_H - 5) cam_y = MAP_H - VIEW_H;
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
            uint16_t tile;
            if (units[i].owner == 1) {
                tile = units[i].type * 4;
            } else {
                // Enemy Settler uses tile 4 (Settler sprite) in Red palette!
                tile = (units[i].type == 1) ? 4 : 16;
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
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(5, 2,  "====================");
    print_at(5, 3,  "*    POCKET CIV    *");
    print_at(5, 4,  "====================");

    print_at(8, 7,  (menu_idx == 0) ? "> START GAME" : "  START GAME");
    print_at(8, 9,  (menu_idx == 1) ? (hard_mode ? "> MODE: HARD  " : "> MODE: NORMAL")
                                    : (hard_mode ? "  MODE: HARD  " : "  MODE: NORMAL"));
    print_at(8, 11, (menu_idx == 2) ? (music_on ? "> MUSIC: ON " : "> MUSIC: OFF")
                                    : (music_on ? "  MUSIC: ON " : "  MUSIC: OFF"));
    print_at(8, 13, (menu_idx == 3) ? "> HOW TO PLAY" : "  HOW TO PLAY");

    print_at(5, 17, "6-TECH 4X GBA EDITION");
}

void draw_help_screen(void) {
    clear_hud_layer();
    print_at(3, 2,  "====== HOW TO PLAY ======");
    print_at(3, 4,  "A: SELECT / MOVE / ATTACK");
    print_at(3, 5,  "B ON SETTLER: FOUND CITY");
    print_at(3, 6,  "B ON CITY: BUILD UNITS");
    print_at(3, 7,  "SELECT: 6-TIER TECH TREE");
    print_at(3, 8,  "START: END TURN");

    print_at(3, 10, "-VICTORY CONDITIONS-");
    print_at(3, 11, "1. CAPTURE ALL AI CITIES");
    print_at(3, 12, "   (AI SETTLES NEW CITIES!)");
    print_at(3, 13, "2. RESEARCH TECH 6 (80S)");

    print_at(3, 17, "PRESS B TO RETURN");
}

void draw_hud(void) {
    int8_t hover_u = unit_at(cur_x, cur_y);
    uint8_t ai_cities = count_cities(2);
    char line0[32];

    sprintf(line0, "T%u P%u S%u AI:%u (%u,%u)     ", turn, prod, science, ai_cities, cur_x, cur_y);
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
    } else if (selected_unit != -1) {
        Unit *u = &units[selected_unit];
        if (u->type == 1) print_at(0, 1, "SETTLER: A=MOVE  B=FOUND CITY ");
        else if (u->type == 2) print_at(0, 1, "WARRIOR: A=MOVE/ATTACK  B=CNCL");
        else print_at(0, 1, "ARCHER: RANGE 2  A=ATK  B=CNCL");
    } else if (hover_u != -1 && units[hover_u].owner == 1 && units[hover_u].type == 1) {
        print_at(0, 1, "SETTLER: A=SELECT  B=NEW CITY ");
    } else if (hover_u != -1 && units[hover_u].owner == 2 && units[hover_u].type == 1) {
        print_at(0, 1, "ENEMY SETTLER! STOP IT!       ");
    } else if (world[cur_y][cur_x] == 5) {
        print_at(0, 1, "CITY: B=BUILD  SELECT=TECH    ");
    } else if (world[cur_y][cur_x] == 6) {
        print_at(0, 1, "AI CITADEL: CAPTURE ALL TO WIN");
    } else if (world[cur_y][cur_x] == 7) {
        print_at(0, 1, "RUINS: MOVE UNIT FOR +10 SCI  ");
    } else if (world[cur_y][cur_x] == 3) {
        print_at(0, 1, "MOUNTAIN: +3 SCI TO ADJ CITY  ");
    } else {
        print_at(0, 1, "A:SELECT  SEL:TECH  START:END ");
    }
}

void draw_tech_menu(void) {
    char buf[32];
    uint8_t row_idx, t;
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(3, 1, "====== TECH TREE (1-6) ======");
    sprintf(buf, "SCIENCE: %u   TIER: %u/6", science, tech_unlocked);
    print_at(3, 2, buf);

    // Show 4 visible techs at a time based on tech_scroll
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
    uint8_t lib_sci = (tech_unlocked >= 5) ? 6 : 4;
    char buf[32];

    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;

    print_at(4, 2, "=== CITY PRODUCTION ===");
    sprintf(buf, "AVAILABLE PRODUCTION: %u", prod);
    print_at(4, 3, buf);

    sprintf(buf, "%c1. WARRIOR (6P)", (menu_idx==0)?'>':' ');
    print_at(4, 5, buf);
    sprintf(buf, "MELEE HP:%u ATK:%u", (tech_unlocked>=4)?4:3, (tech_unlocked>=4)?3:2);
    print_at(7, 6, buf);

    sprintf(buf, "%c2. ARCHER  (8P)", (menu_idx==1)?'>':' ');
    print_at(4, 8, buf);
    print_at(7, 9, (tech_unlocked>=1)?"RANGED 2-TILE ATTACK":"REQUIRES ARCHERY TECH");

    sprintf(buf, "%c3. SETTLER (10P)", (menu_idx==2)?'>':' ');
    print_at(4, 11, buf);
    print_at(7, 12, "FOUNDS A NEW CITY");

    sprintf(buf, "%c4. LIBRARY (8P) %s", (menu_idx==3)?'>':' ', has_lib ? "[BUILT]" : "");
    print_at(4, 14, buf);
    sprintf(buf, "+%u SCIENCE EVERY TURN!", lib_sci);
    print_at(7, 15, buf);

    print_at(4, 17, "A: BUILD        B: BACK TO MAP");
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
                uint8_t bonus = (tech_unlocked >= 4) ? 1 : 0;
                if (type == 1) units[i].max_hp = 2;
                else if (type == 2) units[i].max_hp = 3 + bonus;
                else units[i].max_hp = 2 + bonus;
            } else {
                if (type == 1) units[i].max_hp = 2;
                else units[i].max_hp = hard_mode ? 3 : 2;
            }
            units[i].hp = units[i].max_hp;
            break;
        }
    }
}

// Pick a good open land tile at least 4 tiles away from all existing cities
uint8_t find_ai_city_site(uint8_t sx, uint8_t sy, uint8_t *out_x, uint8_t *out_y) {
    uint8_t x, y, c, best_dist = 99, found = 0;
    for (y = 1; y < MAP_H - 1; y++) {
        for (x = 1; x < MAP_W - 1; x++) {
            uint8_t t = world[y][x];
            if (t != 1 && t != 2) continue; // Plains or Forest only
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

void enter_map_mode(void) {
    clear_hud_layer();
    REG_DISPCNT = MODE_0 | BG0_ENABLE | BG1_ENABLE | OBJ_ENABLE | OBJ_1D_MAP;
    draw_map();
    update_camera();
    draw_hud();
    update_sprites();
}

void start_new_game(void) {
    uint8_t x, y, i;
    for (y = 0; y < MAP_H; y++) {
        for (x = 0; x < MAP_W; x++) {
            world[y][x] = base_world[y][x];
        }
    }
    for (i = 0; i < MAX_UNITS; i++) units[i].active = 0;
    for (i = 0; i < MAX_CITIES; i++) cities[i].active = 0;

    cur_x = 2;
    cur_y = 3;
    cam_x = 0;
    cam_y = 0;
    selected_unit = -1;
    turn = 1;
    prod = 6;
    science = 4;
    ai_prod = 4;
    tech_unlocked = 0;
    tech_scroll = 0;
    game_over = 0;
    event_msg = 0;
    ui_mode = 0;

    found_city(2, 13, 11);
    found_city(2, 12, 3);
    spawn_unit(2, 2, 12, 10);
    spawn_unit(2, 2, 11, 3);

    spawn_unit(1, 1, 2, 3);
    spawn_unit(1, 2, 3, 3);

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
        draw_meta_tile(1, x * 2, y * 2);
    }
}

void end_turn(void) {
    uint8_t i, c;
    uint8_t ai_atk = hard_mode ? 3 : 2;
    uint8_t masonry_bonus = (tech_unlocked >= 3) ? 2 : 0;
    uint8_t lib_sci = (tech_unlocked >= 5) ? 6 : 4;
    turn++;
    event_msg = 0;
    play_sfx(2);

    // Player City Yields
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == 1) {
            uint8_t mtn_bonus = count_adj_terrain(cities[i].x, cities[i].y, 3) * 3;
            uint8_t for_bonus = count_adj_terrain(cities[i].x, cities[i].y, 2) * 2;
            uint8_t lib_bonus = cities[i].has_library ? lib_sci : 0;
            prod += 4 + for_bonus + masonry_bonus;
            science += 4 + mtn_bonus + lib_bonus;
        }
    }

    // AI Economy: AI cities generate Production to train Settlers & Warlords
    uint8_t ai_city_count = count_cities(2);
    ai_prod += ai_city_count * (hard_mode ? 4 : 3);

    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) continue;
        units[i].moves = 1;

        if (units[i].owner == 1) {
            if (world[units[i].y][units[i].x] == 5 && units[i].hp < units[i].max_hp) {
                units[i].hp++;
            }
        } else if (units[i].type == 1) {
            // AI Settler Logic: Find valid site & found a new Enemy Citadel!
            uint8_t gx = 0, gy = 0;
            if (find_ai_city_site(units[i].x, units[i].y, &gx, &gy)) {
                uint8_t nx = units[i].x;
                uint8_t ny = units[i].y;
                if (nx > gx) nx--;
                else if (nx < gx) nx++;
                else if (ny > gy) ny--;
                else if (ny < gy) ny++;

                if (world[ny][nx] != 4 && unit_at(nx, ny) == -1) {
                    units[i].x = nx;
                    units[i].y = ny;
                }

                // Check if current tile is valid to settle now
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
                        draw_meta_tile(6, cx * 2, cy * 2);
                        event_msg = 4;
                        play_sfx(3);
                    }
                }
            }
        } else {
            // AI Warlord Logic: Hunt nearest player city or unit
            uint8_t tx = 2, ty = 3, best_d = 99;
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

            uint8_t nx = units[i].x;
            uint8_t ny = units[i].y;
            if (nx > tx) nx--;
            else if (nx < tx) nx++;
            else if (ny > ty) ny--;
            else if (ny < ty) ny++;

            if (world[ny][nx] != 4) {
                int8_t target = unit_at(nx, ny);
                if (target != -1 && units[target].owner == 1) {
                    uint8_t dmg = ai_atk;
                    // Masonry gives +1 defense inside player cities
                    if (world[ny][nx] == 5 && tech_unlocked >= 3 && dmg > 1) dmg--;
                    play_sfx(3);
                    if (units[target].hp <= dmg) units[target].active = 0;
                    else units[target].hp -= dmg;
                } else if (target == -1) {
                    units[i].x = nx;
                    units[i].y = ny;
                    if (world[ny][nx] == 5) {
                        int8_t cap_c = city_at(nx, ny);
                        if (cap_c != -1) {
                            cities[cap_c].owner = 2;
                            cities[cap_c].has_library = 0;
                        }
                        world[ny][nx] = 6;
                        draw_meta_tile(6, nx * 2, ny * 2);
                        event_msg = 3;
                        play_sfx(3);
                        if (count_cities(1) == 0) game_over = 2;
                    }
                }
            }
        }
    }

    // AI City Production: Spawns AI Settlers (when < 5 AI cities) or Warlords
    uint8_t dummy_x, dummy_y;
    uint8_t can_expand = (count_cities(2) < 5 && count_units(2, 1) == 0 &&
                          find_ai_city_site(12, 7, &dummy_x, &dummy_y));

    if (can_expand && ai_prod >= 12) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && world[cities[c].y][cities[c].x] == 6) {
                if (unit_at(cities[c].x, cities[c].y) == -1) {
                    ai_prod -= 12;
                    spawn_unit(2, 1, cities[c].x, cities[c].y);
                    break;
                }
            }
        }
    } else if (ai_prod >= 8) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && world[cities[c].y][cities[c].x] == 6) {
                if (unit_at(cities[c].x, cities[c].y) == -1) {
                    ai_prod -= 8;
                    spawn_unit(2, 2, cities[c].x, cities[c].y);
                    break;
                }
            }
        }
    }

    selected_unit = -1;
    draw_hud();
    update_sprites();
}

int main(void) {
    uint8_t i;

    irqInit();
    irqEnable(IRQ_VBLANK);

    REG_BG0CNT = BG_PRIORITY(0) | CHAR_BASE(0) | BG_16_COLOR | SCREEN_BASE(30) | TEXTBG_SIZE_256x256;
    REG_BG1CNT = BG_PRIORITY(2) | CHAR_BASE(0) | BG_16_COLOR | SCREEN_BASE(31) | TEXTBG_SIZE_256x256;

    init_graphics();
    init_audio();

    ui_mode = 3;
    menu_idx = 0;
    hide_all_sprites();
    draw_title_screen();

    while (1) {
        VBlankIntrWait();
        scanKeys();
        uint16_t pressed = keysDown();
        anim_timer++;
        update_music();

        if (pressed) {
            if (ui_mode == 3) {
                if ((pressed & KEY_UP) && menu_idx > 0) {
                    menu_idx--;
                    play_sfx(1);
                    draw_title_screen();
                } else if ((pressed & KEY_DOWN) && menu_idx < 3) {
                    menu_idx++;
                    play_sfx(1);
                    draw_title_screen();
                } else if (pressed & (KEY_A | KEY_START)) {
                    if (menu_idx == 0) {
                        start_new_game();
                    } else if (menu_idx == 1) {
                        hard_mode = !hard_mode;
                        play_sfx(2);
                        draw_title_screen();
                    } else if (menu_idx == 2) {
                        music_on = !music_on;
                        if (music_on) {
                            init_audio();
                            music_tick = 12;
                            play_sfx(2);
                        }
                        draw_title_screen();
                    } else if (menu_idx == 3) {
                        ui_mode = 4;
                        play_sfx(2);
                        draw_help_screen();
                    }
                }
            }
            else if (ui_mode == 4) {
                if (pressed & (KEY_B | KEY_A | KEY_START)) {
                    ui_mode = 3;
                    play_sfx(1);
                    draw_title_screen();
                }
            }
            else if (game_over) {
                if (pressed & (KEY_START | KEY_A)) {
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
                    if ((pressed & KEY_RIGHT) && cur_x < MAP_W - 1) cur_x++;
                    if ((pressed & KEY_UP) && cur_y > 0) cur_y--;
                    if ((pressed & KEY_DOWN) && cur_y < MAP_H - 1) cur_y++;
                    play_sfx(1);
                    update_camera();
                    draw_hud();
                }

                if (pressed & KEY_SELECT) {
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
                        uint8_t atk = (tech_unlocked >= 4) ? 3 : 2;
                        if (u->type == 3 && tech_unlocked >= 5) atk++; // Mathematics archer bonus

                        if (u->type == 3 && max_dist >= 1 && max_dist <= 2 && target_u != -1 && units[target_u].owner == 2) {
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
                                        draw_meta_tile(5, cur_x * 2, cur_y * 2);
                                        event_msg = 3;
                                        play_sfx(4);
                                        if (count_cities(2) == 0) game_over = 1;
                                    }
                                }
                            }
                        }
                        selected_unit = -1;
                    }
                    draw_hud();
                } else if (pressed & KEY_B) {
                    int8_t hover_u = unit_at(cur_x, cur_y);
                    int8_t settler_idx = -1;

                    if (selected_unit != -1 && units[selected_unit].type == 1) {
                        settler_idx = selected_unit;
                    } else if (hover_u != -1 && units[hover_u].owner == 1 && units[hover_u].type == 1) {
                        settler_idx = hover_u;
                    }

                    if (settler_idx != -1) {
                        if (found_city(1, units[settler_idx].x, units[settler_idx].y)) {
                            uint8_t cx = units[settler_idx].x;
                            uint8_t cy = units[settler_idx].y;
                            units[settler_idx].active = 0;
                            selected_unit = -1;
                            event_msg = 2;
                            play_sfx(4);
                            draw_meta_tile(5, cx * 2, cy * 2);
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

                        // Ironworking immediate unit HP boost
                        if (tech_unlocked == 4) {
                            for (i = 0; i < MAX_UNITS; i++) {
                                if (units[i].active && units[i].owner == 1 && units[i].type > 1) {
                                    units[i].max_hp++;
                                    units[i].hp++;
                                }
                            }
                        }
                        // Tech 6 triggers Science Victory!
                        if (tech_unlocked == NUM_TECHS) {
                            game_over = 3;
                            ui_mode = 0;
                        }
                    }
                }
                if (pressed & KEY_B || ui_mode == 0) {
                    ui_mode = 0;
                    play_sfx(1);
                    enter_map_mode();
                } else {
                    draw_tech_menu();
                }
            }
            else if (ui_mode == 2) {
                int8_t c_idx = city_at(cur_x, cur_y);
                if ((pressed & KEY_UP) && menu_idx > 0) { menu_idx--; play_sfx(1); }
                if ((pressed & KEY_DOWN) && menu_idx < 3) { menu_idx++; play_sfx(1); }
                if (pressed & KEY_A) {
                    if (menu_idx == 0 && prod >= 6 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 6; spawn_unit(1, 2, cur_x, cur_y);
                        play_sfx(4); ui_mode = 0;
                    } else if (menu_idx == 1 && tech_unlocked >= 1 && prod >= 8 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 8; spawn_unit(1, 3, cur_x, cur_y);
                        play_sfx(4); ui_mode = 0;
                    } else if (menu_idx == 2 && prod >= 10 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 10; spawn_unit(1, 1, cur_x, cur_y);
                        play_sfx(4); ui_mode = 0;
                    } else if (menu_idx == 3 && prod >= 8 && c_idx != -1 && !cities[c_idx].has_library) {
                        prod -= 8; cities[c_idx].has_library = 1;
                        play_sfx(4); ui_mode = 0;
                    }
                }
                if (pressed & KEY_B || ui_mode == 0) {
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
