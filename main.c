#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/font.h>
#include <stdint.h>
#include <stdio.h>

#define MAP_W 16
#define MAP_H 16
#define VIEW_W 10
#define VIEW_H 8
#define MAX_UNITS 16
#define MAX_CITIES 8
#define TILE_OFFSET 128

const palette_color_t bg_palettes[] = {
    // Palette 0: Text / HUD / Plains
    RGB_WHITE, RGB(22, 30, 18), RGB(10, 22, 10), RGB(3, 8, 4),
    // Palette 1: Forest
    RGB(22, 30, 18), RGB(8, 24, 10), RGB(2, 14, 5), RGB(2, 6, 3),
    // Palette 2: Mountain
    RGB_WHITE, RGB(22, 23, 25), RGB(12, 13, 15), RGB(4, 5, 7),
    // Palette 3: Water
    RGB_WHITE, RGB(12, 26, 31), RGB(3, 12, 26), RGB(1, 4, 14),
    // Palette 4: Player City
    RGB_WHITE, RGB(6, 14, 30), RGB(28, 22, 4), RGB(2, 5, 14),
    // Palette 5: AI Citadel
    RGB_WHITE, RGB(28, 5, 5), RGB(16, 2, 2), RGB(4, 2, 3),
    // Palette 6: Ancient Ruins
    RGB(22, 30, 18), RGB(30, 25, 10), RGB(20, 14, 4), RGB(8, 5, 2)
};

const palette_color_t spr_palettes[] = {
    // Sprite Palette 0: Cursor (Gold)
    RGB_WHITE, RGB(31, 28, 4), RGB(26, 16, 0), RGB_BLACK,
    // Sprite Palette 1: Player Units (Royal Blue)
    RGB_WHITE, RGB(14, 24, 31), RGB(4, 10, 28), RGB(1, 3, 10),
    // Sprite Palette 2: AI Units (Crimson Red)
    RGB_WHITE, RGB(31, 10, 8), RGB(20, 2, 2), RGB(4, 0, 0)
};

const uint8_t terrain_pal[] = { 0, 0, 1, 2, 3, 4, 5, 6 };

const uint8_t bg_tiles[] = {
    // 0-3: Blank
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,

    // 4-7: Plains
    0x00,0x00,0x00,0x00,0x10,0x00,0x28,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x04,0x00,
    0x00,0x00,0x04,0x00,0x0A,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x40,0x00,0xA0,0x00,
    0x00,0x00,0x02,0x00,0x05,0x00,0x00,0x00, 0x00,0x00,0x20,0x00,0x50,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x08,0x00,0x14,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00,

    // 8-11: Forest
    0x08,0x08,0x1C,0x14,0x3E,0x2A,0x1C,0x14, 0x3E,0x2A,0x7F,0x55,0x08,0x08,0x08,0x08,
    0x00,0x00,0x10,0x10,0x38,0x28,0x7C,0x54, 0x38,0x28,0x7C,0x54,0xFE,0xAA,0x10,0x10,
    0x00,0x00,0x20,0x20,0x70,0x50,0xF8,0xA8, 0x70,0x50,0xF8,0xA8,0x20,0x20,0x20,0x20,
    0x04,0x04,0x0E,0x0A,0x1F,0x15,0x0E,0x0A, 0x1F,0x15,0x3F,0x2B,0x04,0x04,0x00,0x00,

    // 12-15: Mountain
    0x02,0x02,0x07,0x05,0x0F,0x0B,0x1F,0x17, 0x3F,0x2F,0x7F,0x5F,0xFF,0xBF,0xFF,0xBF,
    0x80,0x80,0xE0,0xC0,0xF0,0xE0,0xF8,0xF0, 0xFC,0xF8,0xFE,0xFC,0xFF,0xFE,0xFF,0xFE,
    0xFF,0xBF,0xFF,0xBF,0xFF,0xDF,0xFF,0xEF, 0xFF,0xF7,0xFF,0xFB,0xFF,0xFD,0xFF,0xFF,
    0xFF,0xFE,0xFF,0xFE,0xFF,0xFD,0xFF,0xFB, 0xFF,0xF7,0xFF,0xEF,0xFF,0xDF,0xFF,0xFF,

    // 16-19: Water
    0x00,0xFF,0x00,0xFF,0x38,0xC7,0x44,0xBB, 0x00,0xFF,0x00,0xFF,0x07,0xF8,0x08,0xF7,
    0x00,0xFF,0x00,0xFF,0x0E,0xF1,0x11,0xEE, 0x00,0xFF,0x00,0xFF,0x70,0x8F,0x88,0x77,
    0x00,0xFF,0x07,0xF8,0x08,0xF7,0x00,0xFF, 0x00,0xFF,0x38,0xC7,0x44,0xBB,0x00,0xFF,
    0x00,0xFF,0x70,0x8F,0x88,0x77,0x00,0xFF, 0x00,0xFF,0x0E,0xF1,0x11,0xEE,0x00,0xFF,

    // 20-23: Player City
    0x54,0x54,0x7C,0x44,0x7C,0x6C,0x7C,0x44, 0x7F,0x41,0x7F,0x55,0x7F,0x41,0x7F,0x41,
    0x2A,0x2A,0x3E,0x22,0x3E,0x36,0x3E,0x22, 0xFE,0x82,0xFE,0xAA,0xFE,0x82,0xFE,0x82,
    0x7F,0x41,0x7F,0x5D,0x7F,0x41,0x7F,0x47, 0x7F,0x4F,0x7F,0x4F,0x7F,0x4F,0xFF,0xFF,
    0xFE,0x82,0xFE,0xBA,0xFE,0x82,0xFE,0xE2, 0xFE,0xF2,0xFE,0xF2,0xFE,0xF2,0xFF,0xFF,

    // 24-27: AI City
    0x10,0x10,0x38,0x38,0x38,0x28,0x7C,0x7C, 0x7C,0x54,0xFE,0xFE,0xFE,0xBA,0xFF,0xFF,
    0x08,0x08,0x1C,0x1C,0x1C,0x14,0x3E,0x3E, 0x3E,0x2A,0x7F,0x7F,0x7F,0x5D,0xFF,0xFF,
    0xFF,0xD7,0xFF,0xFF,0xFF,0xEF,0xFF,0xE7, 0xFF,0xE7,0xFF,0xE7,0xFF,0xFF,0xFF,0xFF,
    0xFF,0xEB,0xFF,0xFF,0xFF,0xF7,0xFF,0xE7, 0xFF,0xE7,0xFF,0xE7,0xFF,0xFF,0xFF,0xFF,

    // 28-31: Ancient Ruins
    0x00,0x00,0x1F,0x1F,0x3F,0x20,0x1F,0x1F, 0x0E,0x0A,0x0E,0x0A,0x0E,0x0A,0x0E,0x0A,
    0x00,0x00,0xF8,0xF8,0xFC,0x04,0xF8,0xF8, 0x70,0x50,0x70,0x50,0x70,0x50,0x70,0x50,
    0x0E,0x0A,0x0E,0x0A,0x1F,0x1F,0x3F,0x20, 0x7F,0x40,0x00,0x00,0x04,0x00,0x0A,0x00,
    0x70,0x50,0x70,0x50,0xF8,0xF8,0xFC,0x04, 0xFE,0x02,0x00,0x00,0x20,0x00,0x50,0x00
};

const uint8_t spr_tiles[] = {
    // 0-1: Corner Bracket Cursor
    0xF0,0xF0,0x80,0x80,0x80,0x80,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x80,0x80,0x80,0x80,0xF0,0xF0,

    // 2-3: Settler
    0x1C,0x1C,0x14,0x1C,0x1C,0x1C,0x10,0x10, 0x10,0x10,0x3C,0x24,0x7E,0x42,0xFF,0x81,
    0xFF,0xBD,0xFF,0x81,0xFF,0xFF,0x7E,0x7E, 0x66,0x42,0x66,0x42,0x00,0x00,0x00,0x00,

    // 4-5: Player Warrior
    0x18,0x18,0x3C,0x24,0x3C,0x3C,0x18,0x18, 0x40,0x40,0x7E,0x5A,0xFF,0xDB,0xFF,0xDB,
    0x7E,0x5A,0x3C,0x3C,0x3C,0x24,0x24,0x24, 0x24,0x24,0x66,0x66,0x00,0x00,0x00,0x00,

    // 6-7: Player Archer
    0x18,0x18,0x3C,0x24,0x3C,0x3C,0x18,0x18, 0x3E,0x3E,0x7D,0x59,0x7D,0x7D,0xFF,0xD9,
    0x7D,0x7D,0x3E,0x3E,0x3C,0x24,0x24,0x24, 0x24,0x24,0x66,0x66,0x00,0x00,0x00,0x00,

    // 8-9: AI Warlord
    0x81,0x81,0xC3,0x81,0x7E,0x3C,0x5A,0x7E, 0x3C,0x3C,0xFF,0xDB,0xFF,0xFF,0xDB,0xFF,
    0x7E,0x7E,0x3C,0x3C,0x3C,0x24,0x24,0x24, 0x66,0x66,0xE7,0xE7,0x00,0x00,0x00,0x00
};

typedef struct {
    uint8_t active, owner, type, x, y, hp, max_hp, moves;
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

uint8_t tech_unlocked = 0;
uint8_t hard_mode = 0;
uint8_t ui_mode = 3;
uint8_t menu_idx = 0;
uint8_t game_over = 0;
uint8_t anim_timer = 0;
uint8_t move_repeat = 0;
uint8_t event_msg = 0;

uint8_t iabs(int8_t v) { return (v < 0) ? -v : v; }

void print_at(uint8_t sx, uint8_t sy, const char *str) {
    uint8_t vx = (cam_x * 2 + sx) & 31;
    uint8_t vy = (cam_y * 2 + sy) & 31;
    uint8_t zero = 0;
    while (*str) {
        uint8_t raw = (uint8_t)(*str++);
        uint8_t ch = (raw >= 32) ? (raw - 32) : 0;
        set_bkg_tiles(vx, vy, 1, 1, &ch);
        if (_cpu == CGB_TYPE) {
            VBK_REG = 1;
            set_bkg_tiles(vx, vy, 1, 1, &zero);
            VBK_REG = 0;
        }
        vx = (vx + 1) & 31;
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

uint8_t count_player_cities(void) {
    uint8_t i, count = 0;
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == 1) count++;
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
    for (i = 0; i < 24; i++) move_sprite(i, 0, 0);
}

void draw_meta_tile(uint8_t tile_id, uint8_t sx, uint8_t sy) {
    uint8_t base = TILE_OFFSET + (tile_id * 4);
    uint8_t t0 = base, t1 = base + 1, t2 = base + 2, t3 = base + 3;
    set_bkg_tiles(sx,     sy,     1, 1, &t0);
    set_bkg_tiles(sx + 1, sy,     1, 1, &t1);
    set_bkg_tiles(sx,     sy + 1, 1, 1, &t2);
    set_bkg_tiles(sx + 1, sy + 1, 1, 1, &t3);

    if (_cpu == CGB_TYPE) {
        uint8_t pal = terrain_pal[tile_id];
        VBK_REG = 1;
        set_bkg_tiles(sx,     sy,     1, 1, &pal);
        set_bkg_tiles(sx + 1, sy,     1, 1, &pal);
        set_bkg_tiles(sx,     sy + 1, 1, 1, &pal);
        set_bkg_tiles(sx + 1, sy + 1, 1, 1, &pal);
        VBK_REG = 0;
    }
}

void draw_map(void) {
    uint8_t x, y;
    DISPLAY_OFF;
    for (y = 0; y < MAP_H; y++) {
        for (x = 0; x < MAP_W; x++) {
            draw_meta_tile(world[y][x], x * 2, y * 2);
        }
    }
    DISPLAY_ON;
}

void update_camera(void) {
    uint8_t old_cam_x = cam_x;
    uint8_t old_cam_y = cam_y;

    if (cur_x < 4) cam_x = 0;
    else if (cur_x > MAP_W - 6) cam_x = MAP_W - VIEW_W;
    else cam_x = cur_x - 4;

    if (cur_y < 4) cam_y = 0;
    else if (cur_y > MAP_H - 5) cam_y = MAP_H - VIEW_H;
    else cam_y = cur_y - 4;

    if (ui_mode == 0) {
        if (old_cam_x != cam_x || old_cam_y != cam_y) {
            uint8_t x;
            for (x = 0; x < MAP_W; x++) {
                draw_meta_tile(world[old_cam_y][x], x * 2, old_cam_y * 2);
            }
        }
        move_bkg(cam_x * 16, cam_y * 16);
    } else {
        cam_x = 0;
        cam_y = 0;
        move_bkg(0, 0);
    }
}

void update_sprites(void) {
    uint8_t i;
    if (ui_mode != 0) {
        hide_all_sprites();
        return;
    }

    if ((anim_timer & 16) == 0 && cur_y > cam_y) {
        uint8_t sx = (cur_x - cam_x) * 16 + 8;
        uint8_t sy = (cur_y - cam_y) * 16 + 16;
        set_sprite_tile(0, 0);
        set_sprite_prop(0, 0);
        move_sprite(0, sx, sy);

        set_sprite_tile(1, 0);
        set_sprite_prop(1, S_FLIPX);
        move_sprite(1, sx + 8, sy);
    } else {
        move_sprite(0, 0, 0);
        move_sprite(1, 0, 0);
    }

    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active &&
            units[i].x >= cam_x && units[i].x < cam_x + VIEW_W &&
            units[i].y > cam_y && units[i].y < cam_y + VIEW_H + 1) {
            uint8_t tile = (units[i].owner == 1) ? (units[i].type * 2) : 8;
            uint8_t pal = (units[i].owner == 1) ? 1 : 2;
            uint8_t ux = (units[i].x - cam_x) * 16 + 12;
            uint8_t uy = (units[i].y - cam_y) * 16 + 16;
            set_sprite_tile(i + 2, tile);
            set_sprite_prop(i + 2, pal);
            move_sprite(i + 2, ux, uy);
        } else {
            move_sprite(i + 2, 0, 0);
        }
    }
}

void clear_screen(void) {
    uint8_t y, x;
    uint8_t blank = 0;
    cam_x = 0;
    cam_y = 0;
    move_bkg(0, 0);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            set_bkg_tiles(x, y, 1, 1, &blank);
            if (_cpu == CGB_TYPE) {
                VBK_REG = 1;
                set_bkg_tiles(x, y, 1, 1, &blank);
                VBK_REG = 0;
            }
        }
    }
}

void draw_title_screen(void) {
    DISPLAY_OFF;
    clear_screen();
    print_at(1, 1, "==================");
    print_at(1, 2, "*   POCKET CIV   *");
    print_at(1, 3, "==================");

    draw_meta_tile(3, 3, 5);
    draw_meta_tile(5, 7, 5);
    draw_meta_tile(7, 11, 5);
    draw_meta_tile(6, 15, 5);

    print_at(3, 9,  (menu_idx == 0) ? "> START GAME" : "  START GAME");
    print_at(3, 11, (menu_idx == 1) ? (hard_mode ? "> MODE: HARD  " : "> MODE: NORMAL")
                                    : (hard_mode ? "  MODE: HARD  " : "  MODE: NORMAL"));
    print_at(3, 13, (menu_idx == 2) ? "> HOW TO PLAY" : "  HOW TO PLAY");

    print_at(1, 16, "16X16 GBC EDITION");
    DISPLAY_ON;
}

void draw_help_screen(void) {
    DISPLAY_OFF;
    clear_screen();
    print_at(0, 1,  "=== HOW TO PLAY ===");
    print_at(0, 3,  "A: SELECT / MOVE");
    print_at(0, 4,  "B ON SETTLER: CITY");
    print_at(0, 5,  "B ON CITY: BUILD");
    print_at(0, 6,  "SEL: TECH TREE");
    print_at(0, 7,  "START: END TURN");

    print_at(0, 9,  "-TIPS-");
    print_at(0, 10, "16X16 WORLD SCROLLS");
    print_at(0, 11, "SAILING CROSSES SEA");
    print_at(0, 12, "CAPTURE AI CITADEL");
    print_at(0, 13, "OR REACH TECH 3!");

    print_at(0, 16, "B: BACK TO TITLE");
    DISPLAY_ON;
}

void draw_hud(void) {
    int8_t hover_u = unit_at(cur_x, cur_y);
    char line0[22];

    sprintf(line0, "T%u P%u S%u (%u,%u)     ", turn, prod, science, cur_x, cur_y);
    line0[20] = '\0';
    print_at(0, 0, line0);

    if (game_over == 1) {
        print_at(0, 1, "VICTORY! PRESS START");
    } else if (game_over == 2) {
        print_at(0, 1, "DEFEAT!  PRESS START");
    } else if (event_msg == 1) {
        print_at(0, 1, "RUINS! +10S +5P!    ");
    } else if (event_msg == 2) {
        print_at(0, 1, "CITY FOUNDED!       ");
    } else if (event_msg == 3) {
        print_at(0, 1, "OUTPOST CAPTURED!   ");
    } else if (selected_unit != -1) {
        Unit *u = &units[selected_unit];
        if (u->type == 1) print_at(0, 1, "SETTLER: A=MV B=CITY");
        else if (u->type == 2) print_at(0, 1, "WARRIOR: A=MV/AT B=X");
        else print_at(0, 1, "ARCHER: RNG2 A=AT   ");
    } else if (hover_u != -1 && units[hover_u].owner == 1 && units[hover_u].type == 1) {
        print_at(0, 1, "SETTLER: A=SEL B=CTY");
    } else if (world[cur_y][cur_x] == 5) {
        print_at(0, 1, "CITY: B=BUILD SEL=TC");
    } else if (world[cur_y][cur_x] == 7) {
        print_at(0, 1, "RUINS: MOVE FOR +10S");
    } else if (world[cur_y][cur_x] == 3) {
        print_at(0, 1, "MTN: +3 SCI IF NEXT ");
    } else {
        print_at(0, 1, "A:SEL SEL:TECH ST:EN");
    }
}

void draw_tech_menu(void) {
    char buf[22];
    DISPLAY_OFF;
    clear_screen();
    print_at(0, 1, "=== TECH TREE ===");
    sprintf(buf, "SCIENCE: %u", science);
    print_at(0, 2, buf);

    sprintf(buf, "%c1.ARCHERY (15S) %s", (menu_idx==0)?'>':' ', (tech_unlocked>=1)?"[OK]":"");
    print_at(0, 4, buf);
    print_at(2, 5, "UNLOCKS RANGED ARCHR");

    sprintf(buf, "%c2.SAILING (25S) %s", (menu_idx==1)?'>':' ', (tech_unlocked>=2)?"[OK]":"");
    print_at(0, 7, buf);
    print_at(2, 8, "UNITS CROSS WATER");

    sprintf(buf, "%c3.IRONWRK (40S) %s", (menu_idx==2)?'>':' ', (tech_unlocked>=3)?"[OK]":"");
    print_at(0, 10, buf);
    print_at(2, 11, "+1 ATK/HP + SCI WIN");

    sprintf(buf, "%c4.SCI VICTORY (60S)", (menu_idx==3)?'>':' ');
    print_at(0, 13, buf);

    print_at(0, 16, "A:RESEARCH  B:BACK");
    DISPLAY_ON;
}

void draw_city_menu(void) {
    int8_t c_idx = city_at(cur_x, cur_y);
    uint8_t has_lib = (c_idx != -1) ? cities[c_idx].has_library : 0;
    char buf[22];

    DISPLAY_OFF;
    clear_screen();
    print_at(0, 1, "== CITY PRODUCTION ==");
    sprintf(buf, "PRODUCTION: %u", prod);
    print_at(0, 2, buf);

    sprintf(buf, "%c1.WARRIOR (6P)", (menu_idx==0)?'>':' ');
    print_at(0, 4, buf);
    sprintf(buf, "MELEE HP:%u ATK:%u", (tech_unlocked>=3)?4:3, (tech_unlocked>=3)?3:2);
    print_at(2, 5, buf);

    sprintf(buf, "%c2.ARCHER  (8P)", (menu_idx==1)?'>':' ');
    print_at(0, 7, buf);
    print_at(2, 8, (tech_unlocked>=1)?"RANGED 2-TILE ATK":"[NEEDS ARCHERY]");

    sprintf(buf, "%c3.SETTLER (10P)", (menu_idx==2)?'>':' ');
    print_at(0, 10, buf);
    print_at(2, 11, "FOUNDS A NEW CITY");

    sprintf(buf, "%c4.LIBRARY (8P) %s", (menu_idx==3)?'>':' ', has_lib ? "[OK]" : "");
    print_at(0, 13, buf);
    print_at(2, 14, "+4 SCIENCE/TURN!");

    print_at(0, 16, "A:BUILD     B:BACK");
    DISPLAY_ON;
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
            if (owner == 1) {
                uint8_t bonus = (tech_unlocked >= 3) ? 1 : 0;
                if (type == 1) units[i].max_hp = 2;
                else if (type == 2) units[i].max_hp = 3 + bonus;
                else units[i].max_hp = 2 + bonus;
            } else {
                units[i].max_hp = hard_mode ? 3 : 2;
            }
            units[i].hp = units[i].max_hp;
            break;
        }
    }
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
    tech_unlocked = 0;
    game_over = 0;
    event_msg = 0;
    ui_mode = 0;

    found_city(2, 13, 11);
    found_city(2, 12, 3);
    spawn_unit(2, 2, 12, 10);
    spawn_unit(2, 2, 11, 3);

    spawn_unit(1, 1, 2, 3);
    spawn_unit(1, 2, 3, 3);

    draw_map();
    update_camera();
    draw_hud();
    update_sprites();
}

void check_ruins(uint8_t x, uint8_t y) {
    if (world[y][x] == 7) {
        world[y][x] = 1;
        science += 10;
        prod += 5;
        event_msg = 1;
        draw_meta_tile(1, x * 2, y * 2);
    }
}

void end_turn(void) {
    uint8_t i, c;
    uint8_t ai_atk = hard_mode ? 3 : 2;
    uint8_t ai_spawn_rate = hard_mode ? 3 : 4;
    turn++;
    event_msg = 0;

    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == 1) {
            uint8_t mtn_bonus = count_adj_terrain(cities[i].x, cities[i].y, 3) * 3;
            uint8_t for_bonus = count_adj_terrain(cities[i].x, cities[i].y, 2) * 2;
            uint8_t lib_bonus = cities[i].has_library ? 4 : 0;
            prod += 4 + for_bonus;
            science += 4 + mtn_bonus + lib_bonus;
        }
    }

    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) continue;
        units[i].moves = 1;

        if (units[i].owner == 1) {
            if (world[units[i].y][units[i].x] == 5 && units[i].hp < units[i].max_hp) {
                units[i].hp++;
            }
        } else {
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
                    if (units[target].hp <= ai_atk) units[target].active = 0;
                    else units[target].hp -= ai_atk;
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
                        if (count_player_cities() == 0) game_over = 2;
                    }
                }
            }
        }
    }

    if (turn % ai_spawn_rate == 0) {
        for (c = 0; c < MAX_CITIES; c++) {
            if (cities[c].active && cities[c].owner == 2 && world[cities[c].y][cities[c].x] == 6) {
                if (unit_at(cities[c].x, cities[c].y) == -1) {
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

void main(void) {
    uint8_t prev_keys = 0;
    uint8_t i;

    font_init();
    font_load(font_ibm);

    SPRITES_8x16;
    if (_cpu == CGB_TYPE) {
        set_bkg_palette(0, 7, bg_palettes);
        set_sprite_palette(0, 3, spr_palettes);
    }

    set_bkg_data(TILE_OFFSET, 32, bg_tiles);
    set_sprite_data(0, 10, spr_tiles);

    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;

    ui_mode = 3;
    menu_idx = 0;
    hide_all_sprites();
    draw_title_screen();

    while (1) {
        uint8_t keys = joypad();
        uint8_t pressed = keys & ~prev_keys;
        uint8_t dpad_step = 0;
        prev_keys = keys;
        anim_timer++;

        // Smooth hold-to-move D-pad on the world map (repeats every 8 frames)
        if (ui_mode == 0 && (keys & (J_LEFT | J_RIGHT | J_UP | J_DOWN))) {
            if (pressed & (J_LEFT | J_RIGHT | J_UP | J_DOWN)) {
                dpad_step = keys;
                move_repeat = 14;
            } else if (move_repeat > 0) {
                move_repeat--;
            } else {
                dpad_step = keys;
                move_repeat = 6;
            }
        } else {
            move_repeat = 0;
        }

        if (pressed || dpad_step) {
            if (ui_mode == 3) {
                if ((pressed & J_UP) && menu_idx > 0) {
                    menu_idx--;
                    draw_title_screen();
                } else if ((pressed & J_DOWN) && menu_idx < 2) {
                    menu_idx++;
                    draw_title_screen();
                } else if (pressed & (J_A | J_START)) {
                    if (menu_idx == 0) {
                        start_new_game();
                    } else if (menu_idx == 1) {
                        hard_mode = !hard_mode;
                        draw_title_screen();
                    } else if (menu_idx == 2) {
                        ui_mode = 4;
                        draw_help_screen();
                    }
                }
            }
            else if (ui_mode == 4) {
                if (pressed & (J_B | J_A | J_START)) {
                    ui_mode = 3;
                    draw_title_screen();
                }
            }
            else if (game_over) {
                if (pressed & (J_START | J_A)) {
                    ui_mode = 3;
                    menu_idx = 0;
                    hide_all_sprites();
                    draw_title_screen();
                }
            }
            else if (ui_mode == 0) {
                if (dpad_step) {
                    event_msg = 0;
                    if ((dpad_step & J_LEFT) && cur_x > 0) cur_x--;
                    if ((dpad_step & J_RIGHT) && cur_x < MAP_W - 1) cur_x++;
                    if ((dpad_step & J_UP) && cur_y > 1) cur_y--;
                    if ((dpad_step & J_DOWN) && cur_y < MAP_H - 1) cur_y++;
                    update_camera();
                    draw_hud();
                }

                if (pressed & J_SELECT) {
                    ui_mode = 1;
                    menu_idx = 0;
                    update_sprites();
                    draw_tech_menu();
                } else if (pressed & J_A) {
                    int8_t target_u = unit_at(cur_x, cur_y);
                    if (selected_unit == -1) {
                        if (target_u != -1 && units[target_u].owner == 1 && units[target_u].moves > 0) {
                            selected_unit = target_u;
                        }
                    } else {
                        Unit *u = &units[selected_unit];
                        uint8_t dist_x = iabs((int8_t)cur_x - (int8_t)u->x);
                        uint8_t dist_y = iabs((int8_t)cur_y - (int8_t)u->y);
                        uint8_t max_dist = (dist_x > dist_y) ? dist_x : dist_y;
                        uint8_t atk = (tech_unlocked >= 3) ? 3 : 2;

                        if (u->type == 3 && max_dist >= 1 && max_dist <= 2 && target_u != -1 && units[target_u].owner == 2) {
                            if (units[target_u].hp <= atk) units[target_u].active = 0;
                            else units[target_u].hp -= atk;
                            u->moves = 0;
                        }
                        else if (max_dist == 1) {
                            uint8_t passable = (world[cur_y][cur_x] != 4 || tech_unlocked >= 2);
                            if (passable) {
                                if (target_u != -1 && units[target_u].owner == 2) {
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
                                    check_ruins(cur_x, cur_y);
                                    if (world[cur_y][cur_x] == 6) {
                                        int8_t cap_c = city_at(cur_x, cur_y);
                                        uint8_t ai_left = 0;
                                        if (cap_c != -1) cities[cap_c].owner = 1;
                                        world[cur_y][cur_x] = 5;
                                        draw_meta_tile(5, cur_x * 2, cur_y * 2);
                                        event_msg = 3;
                                        for (i = 0; i < MAX_CITIES; i++) {
                                            if (cities[i].active && cities[i].owner == 2) ai_left++;
                                        }
                                        if (ai_left == 0) game_over = 1;
                                    }
                                }
                            }
                        }
                        selected_unit = -1;
                    }
                    draw_hud();
                } else if (pressed & J_B) {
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
                            draw_meta_tile(5, cx * 2, cy * 2);
                        }
                        draw_hud();
                    } else if (world[cur_y][cur_x] == 5) {
                        selected_unit = -1;
                        ui_mode = 2;
                        menu_idx = 0;
                        update_sprites();
                        draw_city_menu();
                    } else if (selected_unit != -1) {
                        selected_unit = -1;
                        draw_hud();
                    }
                } else if (pressed & J_START) {
                    end_turn();
                }
            }
            else if (ui_mode == 1) {
                if ((pressed & J_UP) && menu_idx > 0) menu_idx--;
                if ((pressed & J_DOWN) && menu_idx < 3) menu_idx++;
                if (pressed & J_A) {
                    if (menu_idx == 0 && tech_unlocked == 0 && science >= 15) {
                        science -= 15; tech_unlocked = 1;
                    } else if (menu_idx == 1 && tech_unlocked == 1 && science >= 25) {
                        science -= 25; tech_unlocked = 2;
                    } else if (menu_idx == 2 && tech_unlocked == 2 && science >= 40) {
                        science -= 40; tech_unlocked = 3;
                        for (i = 0; i < MAX_UNITS; i++) {
                            if (units[i].active && units[i].owner == 1 && units[i].type > 1) {
                                units[i].max_hp++; units[i].hp++;
                            }
                        }
                    } else if (menu_idx == 3 && tech_unlocked >= 3 && science >= 60) {
                        science -= 60; game_over = 1;
                    }
                }
                if (pressed & J_B) {
                    ui_mode = 0;
                    draw_map();
                    update_camera();
                    draw_hud();
                } else {
                    draw_tech_menu();
                }
            }
            else if (ui_mode == 2) {
                int8_t c_idx = city_at(cur_x, cur_y);
                if ((pressed & J_UP) && menu_idx > 0) menu_idx--;
                if ((pressed & J_DOWN) && menu_idx < 3) menu_idx++;
                if (pressed & J_A) {
                    if (menu_idx == 0 && prod >= 6 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 6; spawn_unit(1, 2, cur_x, cur_y);
                        ui_mode = 0;
                    } else if (menu_idx == 1 && tech_unlocked >= 1 && prod >= 8 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 8; spawn_unit(1, 3, cur_x, cur_y);
                        ui_mode = 0;
                    } else if (menu_idx == 2 && prod >= 10 && unit_at(cur_x, cur_y) == -1) {
                        prod -= 10; spawn_unit(1, 1, cur_x, cur_y);
                        ui_mode = 0;
                    } else if (menu_idx == 3 && prod >= 8 && c_idx != -1 && !cities[c_idx].has_library) {
                        prod -= 8; cities[c_idx].has_library = 1;
                        ui_mode = 0;
                    }
                }
                if (pressed & J_B || ui_mode == 0) {
                    ui_mode = 0;
                    draw_map();
                    update_camera();
                    draw_hud();
                } else {
                    draw_city_menu();
                }
            }
        }
        if (ui_mode == 0) update_sprites();
        vsync();
    }
}
