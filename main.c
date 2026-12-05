#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>

#define MAP_W 10
#define MAP_H 8
#define MAX_UNITS 8
#define MAX_CITIES 4

// Tile IDs: 0=Blank, 1=Plains, 2=Forest, 3=Mountain, 4=Water, 5=CityP1, 6=CityAI, 7=Cursor
const uint8_t bg_tiles[] = {
    // 0: Blank
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    // 1: Plains (light grass dots)
    0x00,0x00,0x22,0x00,0x00,0x00,0x88,0x00, 0x00,0x00,0x22,0x00,0x00,0x00,0x00,0x00,
    // 2: Forest (trees)
    0x18,0x18,0x3C,0x3C,0x7E,0x7E,0x18,0x18, 0x18,0x18,0x3C,0x3C,0x7E,0x7E,0x18,0x18,
    // 3: Mountain (peaks)
    0x18,0x18,0x3C,0x24,0x7E,0x42,0xFF,0x81, 0x18,0x18,0x3C,0x24,0x7E,0x42,0xFF,0x81,
    // 4: Water (waves)
    0x00,0x00,0x66,0x66,0x99,0x99,0x00,0x00, 0x00,0x00,0x66,0x66,0x99,0x99,0x00,0x00,
    // 5: Player City (castle)
    0xAA,0xAA,0xFE,0x82,0xFE,0xBA,0xFE,0x82, 0xFE,0xEE,0xFE,0xEE,0xFE,0x82,0xFF,0xFF,
    // 6: AI City (dark fortress)
    0x55,0xFF,0x7F,0xFF,0x5D,0xFF,0x7F,0xFF, 0x6B,0xFF,0x6B,0xFF,0x7F,0xFF,0xFF,0xFF
};

// Sprite tiles: 0=Cursor, 1=P1 Settler, 2=P1 Warrior, 3=AI Warrior
const uint8_t spr_tiles[] = {
    // 0: Selection Cursor box
    0xE7,0xE7,0x81,0x81,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x81,0x81,0xE7,0xE7,
    // 1: Settler (flag/wagon)
    0x3C,0x3C,0x24,0x3C,0x3C,0x3C,0x20,0x20, 0x7E,0x7E,0xFF,0x81,0x66,0x66,0x00,0x00,
    // 2: Player Warrior (shield/sword)
    0x18,0x18,0x3C,0x3C,0x18,0x18,0x7E,0x5A, 0x5A,0x5A,0x18,0x18,0x24,0x24,0x66,0x66,
    // 3: AI Warrior (horned helm)
    0x42,0x42,0x7E,0x3C,0x5A,0x7E,0x3C,0x3C, 0x7E,0xFF,0x5A,0xDB,0x24,0x24,0x66,0x66
};

typedef struct {
    uint8_t active, owner, type, x, y, moves;
} Unit;

typedef struct {
    uint8_t active, owner, x, y, pop;
} City;

// 10x8 starter map
uint8_t world[MAP_H][MAP_W] = {
    {4,4,1,1,2,2,3,3,4,4},
    {4,1,1,2,1,1,2,3,1,4},
    {1,1,2,1,1,4,1,1,1,1},
    {1,2,1,1,4,4,1,2,1,3},
    {3,1,2,1,1,1,1,1,2,1},
    {1,1,1,1,4,1,2,1,1,1},
    {4,1,3,2,1,1,1,2,1,4},
    {4,4,3,3,2,1,1,1,4,4}
};

Unit units[MAX_UNITS];
City cities[MAX_CITIES];

uint8_t cur_x = 2, cur_y = 2;
int8_t selected_unit = -1;
uint16_t turn = 1;
uint16_t gold = 10, prod = 0, science = 0;
uint8_t tech_lvl = 1;
uint8_t game_over = 0;

void draw_hud(void) {
    gotoxy(0, 0);
    printf("T:%u G:%u P:%u S:%u/20 ", turn, gold, prod, science);
    gotoxy(0, 1);
    if (game_over == 1) {
        printf("VICTORY! EMPIRE WON ");
    } else if (game_over == 2) {
        printf("DEFEAT! CAPITAL LOST");
    } else if (selected_unit != -1) {
        if (units[selected_unit].type == 1)
            printf("SETTLER: B=City A=Mv");
        else
            printf("WARRIOR: A=Move/Atk ");
    } else {
        printf("A:Sel B:Build ST:End");
    }
}

void draw_map(void) {
    uint8_t x, y;
    for (y = 0; y < MAP_H; y++) {
        for (x = 0; x < MAP_W; x++) {
            uint8_t tile = world[y][x];
            // Draw 2x2 block per map cell starting at row 2
            uint8_t sx = x * 2;
            uint8_t sy = y * 2 + 2;
            set_bkg_tiles(sx, sy, 1, 1, &tile);
            set_bkg_tiles(sx + 1, sy, 1, 1, &tile);
            set_bkg_tiles(sx, sy + 1, 1, 1, &tile);
            set_bkg_tiles(sx + 1, sy + 1, 1, 1, &tile);
        }
    }
}

void update_sprites(void) {
    uint8_t i;
    // Sprite 0 is cursor
    move_sprite(0, cur_x * 16 + 12, cur_y * 16 + 36);

    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active) {
            uint8_t tile = (units[i].owner == 1) ? units[i].type : 3;
            set_sprite_tile(i + 1, tile);
            move_sprite(i + 1, units[i].x * 16 + 12, units[i].y * 16 + 36);
        } else {
            move_sprite(i + 1, 0, 0);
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

void found_city(uint8_t owner, uint8_t x, uint8_t y) {
    uint8_t i;
    if (world[y][x] == 4) return;
    for (i = 0; i < MAX_CITIES; i++) {
        if (!cities[i].active) {
            cities[i].active = 1;
            cities[i].owner = owner;
            cities[i].x = x;
            cities[i].y = y;
            cities[i].pop = 1;
            world[y][x] = (owner == 1) ? 5 : 6;
            break;
        }
    }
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
            break;
        }
    }
}

void end_turn(void) {
    uint8_t i;
    turn++;

    // Collect yields from player cities
    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == 1) {
            gold += 3;
            prod += 4;
            science += 3 * tech_lvl;
        }
    }

    if (science >= 20) {
        science = 0;
        tech_lvl++;
        if (tech_lvl >= 4) game_over = 1; // Science victory!
    }

    // Refresh moves & run simple AI turn
    for (i = 0; i < MAX_UNITS; i++) {
        if (!units[i].active) continue;
        units[i].moves = 1;

        if (units[i].owner == 2) {
            // AI moves toward player's first city
            uint8_t tx = cities[0].active ? cities[0].x : 2;
            uint8_t ty = cities[0].active ? cities[0].y : 2;
            uint8_t nx = units[i].x;
            uint8_t ny = units[i].y;

            if (nx > tx) nx--;
            else if (nx < tx) nx++;
            else if (ny > ty) ny--;
            else if (ny < ty) ny++;

            if (world[ny][nx] != 4) {
                int8_t target = unit_at(nx, ny);
                if (target != -1 && units[target].owner == 1) {
                    units[target].active = 0; // AI defeats player unit
                } else if (target == -1) {
                    units[i].x = nx;
                    units[i].y = ny;
                    if (world[ny][nx] == 5) game_over = 2; // AI captured player city
                }
            }
        }
    }

    // AI spawns a warrior every 4 turns
    if (turn % 4 == 0 && cities[1].active && unit_at(cities[1].x, cities[1].y) == -1) {
        spawn_unit(2, 2, cities[1].x, cities[1].y);
    }

    selected_unit = -1;
    draw_map();
    draw_hud();
    update_sprites();
}

void main(void) {
    uint8_t prev_keys = 0;

    set_bkg_data(0, 7, bg_tiles);
    set_sprite_data(0, 4, spr_tiles);
    set_sprite_tile(0, 0);

    // Player starts with Settler + Warrior; AI starts with City + Warrior
    spawn_unit(1, 1, 2, 2);
    spawn_unit(1, 2, 2, 3);
    found_city(2, 7, 5);
    spawn_unit(2, 2, 7, 4);

    SHOW_BKG;
    SHOW_SPRITES;

    draw_map();
    draw_hud();
    update_sprites();

    while (1) {
        uint8_t keys = joypad();
        uint8_t pressed = keys & ~prev_keys;
        prev_keys = keys;

        if (!game_over && pressed) {
            if ((pressed & J_LEFT) && cur_x > 0) cur_x--;
            if ((pressed & J_RIGHT) && cur_x < MAP_W - 1) cur_x++;
            if ((pressed & J_UP) && cur_y > 0) cur_y--;
            if ((pressed & J_DOWN) && cur_y < MAP_H - 1) cur_y++;

            if (pressed & J_A) {
                int8_t u = unit_at(cur_x, cur_y);
                if (selected_unit == -1) {
                    if (u != -1 && units[u].owner == 1 && units[u].moves > 0) {
                        selected_unit = u;
                    }
                } else {
                    // Move 1 tile adjacent if passable
                    int8_t dx = (int8_t)cur_x - (int8_t)units[selected_unit].x;
                    int8_t dy = (int8_t)cur_y - (int8_t)units[selected_unit].y;
                    if (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1 && (dx != 0 || dy != 0)) {
                        if (world[cur_y][cur_x] != 4) {
                            if (u != -1 && units[u].owner == 2) {
                                units[u].active = 0; // Attack & defeat AI unit
                                units[selected_unit].x = cur_x;
                                units[selected_unit].y = cur_y;
                                units[selected_unit].moves = 0;
                            } else if (u == -1) {
                                units[selected_unit].x = cur_x;
                                units[selected_unit].y = cur_y;
                                units[selected_unit].moves = 0;
                                if (world[cur_y][cur_x] == 6) game_over = 1; // Captured AI capital!
                            }
                        }
                    }
                    selected_unit = -1;
                }
            }

            if (pressed & J_B) {
                if (selected_unit != -1 && units[selected_unit].type == 1) {
                    // Settler founds a city
                    found_city(1, units[selected_unit].x, units[selected_unit].y);
                    units[selected_unit].active = 0;
                    selected_unit = -1;
                    draw_map();
                } else if (world[cur_y][cur_x] == 5 && prod >= 8 && unit_at(cur_x, cur_y) == -1) {
                    // Spend 8 Production on your city to train a Warrior
                    prod -= 8;
                    spawn_unit(1, 2, cur_x, cur_y);
                }
            }

            if (pressed & J_START) {
                end_turn();
            }

            draw_hud();
            update_sprites();
        }
        vsync();
    }
}
