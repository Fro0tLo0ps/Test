#include <gba_console.h>
#include <gba_video.h>
#include <gba_interrupt.h>
#include <gba_systemcalls.h>
#include <gba_input.h>
#include <gba_sprites.h>
#include <gba_dma.h>
#include <string.h>

// Map dimensions (32x32 tiles = 256x256 pixels, fits 1 GBA screenblock)
#define MAP_W 32
#define MAP_H 32

// Tile IDs
enum {
    TILE_GRASS = 0,
    TILE_TILLED,
    TILE_WATERED,
    TILE_SEED,
    TILE_SEED_WATERED,
    TILE_GROWING,
    TILE_GROWING_WATERED,
    TILE_RIPE,
    TILE_BED,
    TILE_SHIPPING_BIN,
    TILE_FENCE
};

// Tools
enum {
    TOOL_HOE = 0,
    TOOL_SEEDS,
    TOOL_WATERING_CAN,
    TOOL_HAND, // Harvest
    TOOL_COUNT
};

// Game State
u8 farm_map[MAP_H][MAP_W];
u8 crop_days[MAP_H][MAP_W];

int player_x = 120;
int player_y = 80;
int player_dir = 0; // 0:Down, 1:Up, 2:Left, 3:Right
int current_tool = TOOL_HOE;
int gold = 500;
int seeds = 10;
int day = 1;
int stamina = 100;

// Solid 8x8 tile generator for clean color-coded blocks without external art assets yet
void make_solid_tile(u16* tile_mem, int tile_id, u8 color_idx) {
    u16 pair = (color_idx << 8) | color_idx;
    for (int i = 0; i < 32; i++) {
        tile_mem[tile_id * 32 + i] = pair;
    }
}

// Add a simple border to a tile so grid cells are readable
void make_bordered_tile(u16* tile_mem, int tile_id, u8 fill_idx, u8 border_idx) {
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 4; x++) {
            u8 left = (y == 0 || y == 7 || x == 0) ? border_idx : fill_idx;
            u8 right = (y == 0 || y == 7 || x == 3) ? border_idx : fill_idx;
            tile_mem[tile_id * 32 + y * 4 + x] = (right << 8) | left;
        }
    }
}

void init_graphics(void) {
    // Palette setup (256-color mode for simple direct indexing)
    BG_PALETTE[0]  = RGB5(0, 0, 0);       // Black
    BG_PALETTE[1]  = RGB5(10, 22, 8);     // Grass green
    BG_PALETTE[2]  = RGB5(8, 19, 6);      // Grass grid border
    BG_PALETTE[3]  = RGB5(18, 12, 6);     // Dry tilled dirt
    BG_PALETTE[4]  = RGB5(10, 6, 3);      // Watered dark dirt
    BG_PALETTE[5]  = RGB5(26, 22, 10);    // Seeds (yellowish)
    BG_PALETTE[6]  = RGB5(6, 26, 10);     // Growing sprout (bright green)
    BG_PALETTE[7]  = RGB5(30, 8, 8);      // Ripe crop (red turnip/tomato)
    BG_PALETTE[8]  = RGB5(28, 28, 31);    // Bed (white)
    BG_PALETTE[9]  = RGB5(22, 14, 4);     // Shipping bin (wood)
    BG_PALETTE[10] = RGB5(14, 14, 16);    // Fence (stone gray)

    u16* tile_mem = (u16*)CHAR_BASE_BLOCK(0);
    make_bordered_tile(tile_mem, TILE_GRASS,           1, 2);
    make_bordered_tile(tile_mem, TILE_TILLED,          3, 2);
    make_bordered_tile(tile_mem, TILE_WATERED,         4, 2);
    make_bordered_tile(tile_mem, TILE_SEED,            5, 3);
    make_bordered_tile(tile_mem, TILE_SEED_WATERED,    5, 4);
    make_bordered_tile(tile_mem, TILE_GROWING,         6, 3);
    make_bordered_tile(tile_mem, TILE_GROWING_WATERED, 6, 4);
    make_bordered_tile(tile_mem, TILE_RIPE,            7, 4);
    make_solid_tile(tile_mem,    TILE_BED,             8);
    make_solid_tile(tile_mem,    TILE_SHIPPING_BIN,    9);
    make_solid_tile(tile_mem,    TILE_FENCE,          10);

    // Player Sprite Palette & Tile (16x16 sprite = four 8x8 tiles in 256-color mode)
    SPRITE_PALETTE[1] = RGB5(31, 24, 18); // Skin/hat
    SPRITE_PALETTE[2] = RGB5(4, 12, 28);  // Overalls blue
    u16* obj_mem = (u16*)OBJ_BASE_ADR;
    for (int t = 0; t < 8; t++) {
        make_solid_tile(obj_mem, t, (t < 4) ? 1 : 2);
    }

    // Hide all OAM sprites initially
    for (int i = 0; i < 128; i++) {
        OAM[i].attr0 = ATTR0_DISABLED;
    }

    // BG0: 32x32 map, 256-color, CharBase 0, ScreenBase 28
    REG_BG0CNT = BG_SIZE_0 | BG_256_COLOR | CHAR_BASE(0) | SCREEN_BASE(28);
    SetMode(MODE_0 | BG0_ON | OBJ_ON | OBJ_1D_MAP);
}

void init_farm(void) {
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            crop_days[y][x] = 0;
            if (x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1) {
                farm_map[y][x] = TILE_FENCE;
            } else {
                farm_map[y][x] = TILE_GRASS;
            }
        }
    }
    // Place Bed (top-left) and Shipping Bin (next to it)
    farm_map[2][2] = TILE_BED;
    farm_map[2][3] = TILE_BED;
    farm_map[2][5] = TILE_SHIPPING_BIN;
}

void render_map(void) {
    u16* map_mem = (u16*)SCREEN_BASE_BLOCK(28);
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            map_mem[y * 32 + x] = farm_map[y][x];
        }
    }
}

void advance_day(void) {
    day++;
    stamina = 100;
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            u8 t = farm_map[y][x];
            if (t == TILE_WATERED) {
                farm_map[y][x] = TILE_TILLED; // Dries out overnight
            } else if (t == TILE_SEED_WATERED) {
                crop_days[y][x]++;
                farm_map[y][x] = TILE_GROWING;
            } else if (t == TILE_GROWING_WATERED) {
                crop_days[y][x]++;
                if (crop_days[y][x] >= 3) {
                    farm_map[y][x] = TILE_RIPE;
                } else {
                    farm_map[y][x] = TILE_GROWING;
                }
            }
        }
    }
}

void use_tool_at(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return;
    u8 target = farm_map[ty][tx];

    // Interact with Bed regardless of tool
    if (target == TILE_BED) {
        advance_day();
        return;
    }

    if (stamina <= 0) return;

    switch (current_tool) {
        case TOOL_HOE:
            if (target == TILE_GRASS) {
                farm_map[ty][tx] = TILE_TILLED;
                stamina -= 2;
            }
            break;
        case TOOL_SEEDS:
            if ((target == TILE_TILLED || target == TILE_WATERED) && seeds > 0) {
                farm_map[ty][tx] = (target == TILE_WATERED) ? TILE_SEED_WATERED : TILE_SEED;
                crop_days[ty][tx] = 0;
                seeds--;
            }
            break;
        case TOOL_WATERING_CAN:
            if (target == TILE_TILLED) {
                farm_map[ty][tx] = TILE_WATERED;
                stamina -= 2;
            } else if (target == TILE_SEED) {
                farm_map[ty][tx] = TILE_SEED_WATERED;
                stamina -= 2;
            } else if (target == TILE_GROWING) {
                farm_map[ty][tx] = TILE_GROWING_WATERED;
                stamina -= 2;
            }
            break;
        case TOOL_HAND:
            if (target == TILE_RIPE) {
                farm_map[ty][tx] = TILE_TILLED;
                crop_days[ty][tx] = 0;
                gold += 80; // Instant sell for prototype; can route to inventory later
            }
            break;
    }
}

bool is_walkable(int px, int py) {
    // Check center point of 8x8 tile
    int tx = (px + 4) / 8;
    int ty = (py + 4) / 8;
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return false;
    u8 t = farm_map[ty][tx];
    return (t != TILE_FENCE && t != TILE_BED && t != TILE_SHIPPING_BIN);
}

int main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);

    init_graphics();
    init_farm();
    render_map();

    while (1) {
        VBlankIntrWait();
        scanKeys();
        u16 held = keysHeld();
        u16 down = keysDown();

        // Movement (1px per frame)
        int nx = player_x;
        int ny = player_y;
        if (held & KEY_UP)    { ny--; player_dir = 1; }
        if (held & KEY_DOWN)  { ny++; player_dir = 0; }
        if (held & KEY_LEFT)  { nx--; player_dir = 2; }
        if (held & KEY_RIGHT) { nx++; player_dir = 3; }

        if (is_walkable(nx, ny)) {
            player_x = nx;
            player_y = ny;
        }

        // Cycle Tools with L / R
        if (down & KEY_R) current_tool = (current_tool + 1) % TOOL_COUNT;
        if (down & KEY_L) current_tool = (current_tool + TOOL_COUNT - 1) % TOOL_COUNT;

        // Use Tool on tile in front of player with A
        if (down & KEY_A) {
            int tx = (player_x + 4) / 8;
            int ty = (player_y + 4) / 8;
            if (player_dir == 0) ty++;
            if (player_dir == 1) ty--;
            if (player_dir == 2) tx--;
            if (player_dir == 3) tx++;
            use_tool_at(tx, ty);
            render_map();
        }

        // Camera follow (clamped to 256x256 map vs 240x160 screen)
        int cam_x = player_x - 116;
        int cam_y = player_y - 76;
        if (cam_x < 0) cam_x = 0;
        if (cam_y < 0) cam_y = 0;
        if (cam_x > 16) cam_x = 16;   // 256 - 240
        if (cam_y > 96) cam_y = 96;   // 256 - 160

        REG_BG0HOFS = cam_x;
        REG_BG0VOFS = cam_y;

        // Update Player Sprite (Sprite 0)
        int screen_x = player_x - cam_x;
        int screen_y = player_y - cam_y;
        OAM[0].attr0 = OBJ_Y(screen_y) | ATTR0_COLOR_256 | ATTR0_SQUARE;
        OAM[0].attr1 = OBJ_X(screen_x) | ATTR1_SIZE_8;
        OAM[0].attr2 = OBJ_CHAR(current_tool * 2); // Changes color slightly per tool!
    }
    return 0;
}
