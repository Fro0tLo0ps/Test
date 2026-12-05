#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>

#define MAP_W 10
#define MAP_H 8
#define MAX_UNITS 12
#define MAX_CITIES 5

// 28 Background Tiles (4 quadrants per 16x16 meta-tile: TL, TR, BL, BR)
// 0-3: Blank, 4-7: Plains, 8-11: Forest, 12-15: Mountain, 16-19: Water, 20-23: P1 City, 24-27: AI City
const uint8_t bg_tiles[] = {
    // 0-3: Blank
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,

    // 4-7: Plains (grass blades & rolling meadow)
    0x00,0x00,0x00,0x00,0x10,0x00,0x28,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x04,0x00,
    0x00,0x00,0x04,0x00,0x0A,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x40,0x00,0xA0,0x00,
    0x00,0x00,0x02,0x00,0x05,0x00,0x00,0x00, 0x00,0x00,0x20,0x00,0x50,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x08,0x00,0x14,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00,

    // 8-11: Forest (twin shaded pine trees)
    0x08,0x08,0x1C,0x14,0x3E,0x2A,0x1C,0x14, 0x3E,0x2A,0x7F,0x55,0x08,0x08,0x08,0x08,
    0x00,0x00,0x10,0x10,0x38,0x28,0x7C,0x54, 0x38,0x28,0x7C,0x54,0xFE,0xAA,0x10,0x10,
    0x00,0x00,0x20,0x20,0x70,0x50,0xF8,0xA8, 0x70,0x50,0xF8,0xA8,0x20,0x20,0x20,0x20,
    0x04,0x04,0x0E,0x0A,0x1F,0x15,0x0E,0x0A, 0x1F,0x15,0x3F,0x2B,0x04,0x04,0x00,0x00,

    // 12-15: Mountain (snow-capped twin peaks)
    0x02,0x02,0x07,0x05,0x0F,0x0B,0x1F,0x17, 0x3F,0x2F,0x7F,0x5F,0xFF,0xBF,0xFF,0xBF,
    0x80,0x80,0xE0,0xC0,0xF0,0xE0,0xF8,0xF0, 0xFC,0xF8,0xFE,0xFC,0xFF,0xFE,0xFF,0xFE,
    0xFF,0xBF,0xFF,0xBF,0xFF,0xDF,0xFF,0xEF, 0xFF,0xF7,0xFF,0xFB,0xFF,0xFD,0xFF,0xFF,
    0xFF,0xFE,0xFF,0xFE,0xFF,0xFD,0xFF,0xFB, 0xFF,0xF7,0xFF,0xEF,0xFF,0xDF,0xFF,0xFF,

    // 16-19: Water (layered ocean waves & whitecaps)
    0x00,0xFF,0x00,0xFF,0x38,0xC7,0x44,0xBB, 0x00,0xFF,0x00,0xFF,0x07,0xF8,0x08,0xF7,
    0x00,0xFF,0x00,0xFF,0x0E,0xF1,0x11,0xEE, 0x00,0xFF,0x00,0xFF,0x70,0x8F,0x88,0x77,
    0x00,0xFF,0x07,0xF8,0x08,0xF7,0x00,0xFF, 0x00,0xFF,0x38,0xC7,0x44,0xBB,0x00,0xFF,
    0x00,0xFF,0x70,0x8F,0x88,0x77,0x00,0xFF, 0x00,0xFF,0x0E,0xF1,0x11,0xEE,0x00,0xFF,

    // 20-23: Player City (twin-tower castle & gate)
    0x54,0x54,0x7C,0x44,0x7C,0x6C,0x7C,0x44, 0x7F,0x41,0x7F,0x55,0x7F,0x41,0x7F,0x41,
    0x2A,0x2A,0x3E,0x22,0x3E,0x36,0x3E,0x22, 0xFE,0x82,0xFE,0xAA,0xFE,0x82,0xFE,0x82,
    0x7F,0x41,0x7F,0x5D,0x7F,0x41,0x7F,0x47, 0x7F,0x4F,0x7F,0x4F,0x7F,0x4F,0xFF,0xFF,
    0xFE,0x82,0xFE,0xBA,0xFE,0x82,0xFE,0xE2, 0xFE,0xF2,0xFE,0xF2,0xFE,0xF2,0xFF,0xFF,

    // 24-27: AI City (dark spiked citadel)
    0x10,0x10,0x38,0x38,0x38,0x28,0x7C,0x7C, 0x7C,0x54,0xFE,0xFE,0xFE,0xBA,0xFF,0xFF,
    0x08,0x08,0x1C,0x1C,0x1C,0x14,0x3E,0x3E, 0x3E,0x2A,0x7F,0x7F,0x7F,0x5D,0xFF,0xFF,
    0xFF,0xD7,0xFF,0xFF,0xFF,0xEF,0xFF,0xE7, 0xFF,0xE7,0xFF,0xE7,0xFF,0xFF,0xFF,0xFF,
    0xFF,0xEB,0xFF,0xFF,0xFF,0xF7,0xFF,0xE7, 0xFF,0xE7,0xFF,0xE7,0xFF,0xFF,0xFF,0xFF
};

// 8x16 Double-Height Sprites (2 tiles per sprite: top 8x8, bottom 8x8)
// 0-1: Cursor, 2-3: Settler, 4-5: Warrior, 6-7: Archer, 8-9: AI Warlord
const uint8_t spr_tiles[] = {
    // 0-1: Corner Bracket Cursor (top & bottom)
    0xF0,0xF0,0x80,0x80,0x80,0x80,0x00,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x80,0x80,0x80,0x80,0xF0,0xF0,

    // 2-3: Settler (Flag + Covered Wagon)
    0x1C,0x1C,0x14,0x1C,0x1C,0x1C,0x10,0x10, 0x10,0x10,0x3C,0x24,0x7E,0x42,0xFF,0x81,
    0xFF,0xBD,0xFF,0x81,0xFF,0xFF,0x7E,0x7E, 0x66,0x42,0x66,0x42,0x00,0x00,0x00,0x00,

    // 4-5: Player Warrior (Plumed Helm, Sword & Shield)
    0x18,0x18,0x3C,0x24,0x3C,0x3C,0x18,0x18, 0x40,0x40,0x7E,0x5A,0xFF,0xDB,0xFF,0xDB,
    0x7E,0x5A,0x3C,0x3C,0x3C,0x24,0x24,0x24, 0x24,0x24,0x66,0x66,0x00,0x00,0x00,0x00,

    // 6-7: Player Archer (Hooded Ranger & Longbow)
    0x18,0x18,0x3C,0x24,0x3C,0x3C,0x18,0x18, 0x3E,0x3E,0x7D,0x59,0x7D,0x7D,0xFF,0xD9,
    0x7D,0x7D,0x3E,0x3E,0x3C,0x24,0x24,0x24, 0x24,0x24,0x66,0x66,0x00,0x00,0x00,0x00,

    // 8-9: AI Warlord (Horned Helm & Battleaxe)
    0x81,0x81,0xC3,0x81,0x7E,0x3C,0x5A,0x7E, 0x3C,0x3C,0xFF,0xDB,0xFF,0xFF,0xDB,0xFF,
    0x7E,0x7E,0x3C,0x3C,0x3C,0x24,0x24,0x24, 0x66,0x66,0xE7,0xE7,0x00,0x00,0x00,0x00
};

typedef struct {
    uint8_t active, owner, type, x, y, hp, max_hp, moves;
} Unit;

typedef struct {
    uint8_t active, owner, x, y;
} City;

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
uint16_t prod = 6, science = 0;

uint8_t tech_unlocked = 0;
uint8_t ui_mode = 0;
uint8_t menu_idx = 0;
uint8_t game_over = 0;
uint8_t anim_timer = 0;

uint8_t iabs(int8_t v) { return (v < 0) ? -v : v; }

int8_t unit_at(uint8_t x, uint8_t y) {
    uint8_t i;
    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active && units[i].x == x && units[i].y == y) return i;
    }
    return -1;
}

void hide_all_sprites(void) {
    uint8_t i;
    for (i = 0; i < 20; i++) move_sprite(i, 0, 0);
}

void update_sprites(void) {
    uint8_t i;
    if (ui_mode != 0) {
        hide_all_sprites();
        return;
    }

    if ((anim_timer & 16) == 0) {
        set_sprite_tile(0, 0);
        set_sprite_prop(0, 0);
        move_sprite(0, cur_x * 16 + 8, cur_y * 16 + 32);

        set_sprite_tile(1, 0);
        set_sprite_prop(1, S_FLIPX);
        move_sprite(1, cur_x * 16 + 16, cur_y * 16 + 32);
    } else {
        move_sprite(0, 0, 0);
        move_sprite(1, 0, 0);
    }

    for (i = 0; i < MAX_UNITS; i++) {
        if (units[i].active) {
            uint8_t tile = (units[i].owner == 1) ? (units[i].type * 2) : 8;
            set_sprite_tile(i + 2, tile);
            set_sprite_prop(i + 2, 0);
            move_sprite(i + 2, units[i].x * 16 + 12, units[i].y * 16 + 32);
        } else {
            move_sprite(i + 2, 0, 0);
        }
    }
}

void draw_map(void) {
    uint8_t x, y;
    for (y = 0; y < MAP_H; y++) {
        for (x = 0; x < MAP_W; x++) {
            uint8_t base = world[y][x] * 4;
            uint8_t t0 = base, t1 = base + 1, t2 = base + 2, t3 = base + 3;
            uint8_t sx = x * 2;
            uint8_t sy = y * 2 + 2;
            set_bkg_tiles(sx,     sy,     1, 1, &t0);
            set_bkg_tiles(sx + 1, sy,     1, 1, &t1);
            set_bkg_tiles(sx,     sy + 1, 1, 1, &t2);
            set_bkg_tiles(sx + 1, sy + 1, 1, 1, &t3);
        }
    }
}

void clear_screen(void) {
    uint8_t y;
    for (y = 0; y < 18; y++) {
        gotoxy(0, y);
        printf("                    ");
    }
}

void draw_hud(void) {
    gotoxy(0, 0);
    printf("T:%u P:%u S:%u T%u/3   ", turn, prod, science, tech_unlocked);
    gotoxy(0, 1);
    if (game_over == 1) {
        printf("VICTORY! EMPIRE WON ");
    } else if (game_over == 2) {
        printf("DEFEAT! CAPITAL LOST");
    } else if (selected_unit != -1) {
        Unit *u = &units[selected_unit];
        if (u->type == 1) printf("SETTLER HP:%u B=City ", u->hp);
        else if (u->type == 2) printf("WARRIOR HP:%u A=Mv/At", u->hp);
        else printf("ARCHER HP:%u Rng:2   ", u->hp);
    } else if (world[cur_y][cur_x] == 5) {
        printf("CITY: B=Build SEL=Tc");
    } else {
        printf("A:Sel SEL:Tech ST:En");
    }
}

void draw_tech_menu(void) {
    clear_screen();
    gotoxy(0, 1); printf("=== TECH TREE ===");
    gotoxy(0, 2); printf("Science: %u", science);

    gotoxy(0, 4);
    printf("%c1.Archery (15S) %s", (menu_idx==0)?'>':' ', (tech_unlocked>=1)?"[OK]":"");
    gotoxy(2, 5); printf("Unlocks Ranged Archr");

    gotoxy(0, 7);
    printf("%c2.Sailing (25S) %s", (menu_idx==1)?'>':' ', (tech_unlocked>=2)?"[OK]":"");
    gotoxy(2, 8); printf("Units cross Water");

    gotoxy(0, 10);
    printf("%c3.IronWrk (40S) %s", (menu_idx==2)?'>':' ', (tech_unlocked>=3)?"[OK]":"");
    gotoxy(2, 11); printf("+1 ATK/HP + Sci Win");

    gotoxy(0, 13);
    printf("%c4.Sci Victory (60S)", (menu_idx==3)?'>':' ');

    gotoxy(0, 16); printf("A:Research  B:Back");
}

void draw_city_menu(void) {
    clear_screen();
    gotoxy(0, 1); printf("== CITY PRODUCTION ==");
    gotoxy(0, 2); printf("Production: %u", prod);

    gotoxy(0, 5);
    printf("%c1.Warrior (6P)", (menu_idx==0)?'>':' ');
    gotoxy(2, 6); printf("Melee HP:%u ATK:%u", (tech_unlocked>=3)?4:3, (tech_unlocked>=3)?3:2);

    gotoxy(0, 8);
    printf("%c2.Archer  (8P)", (menu_idx==1)?'>':' ');
    gotoxy(2, 9); printf("%s", (tech_unlocked>=1)?"Ranged 2-Tile Atk":"[Needs Archery]");

    gotoxy(0, 11);
    printf("%c3.Settler (10P)", (menu_idx==2)?'>':' ');
    gotoxy(2, 12); printf("Founds a New City");

    gotoxy(0, 16); printf("A:Build     B:Back");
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
            uint8_t bonus = (owner == 1 && tech_unlocked >= 3) ? 1 : 0;
            if (type == 1) units[i].max_hp = 2;
            else if (type == 2) units[i].max_hp = 3 + bonus;
            else units[i].max_hp = 2 + bonus;
            units[i].hp = units[i].max_hp;
            break;
        }
    }
}

void end_turn(void) {
    uint8_t i;
    turn++;

    for (i = 0; i < MAX_CITIES; i++) {
        if (cities[i].active && cities[i].owner == 1) {
            prod += 4;
            science += 4;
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
                    if (units[target].hp <= 2) units[target].active = 0;
                    else units[target].hp -= 2;
                } else if (target == -1) {
                    units[i].x = nx;
                    units[i].y = ny;
                    if (world[ny][nx] == 5) game_over = 2;
                }
            }
        }
    }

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
    uint8_t i;

    SPRITES_8x16;
    set_bkg_data(0, 28, bg_tiles);
    set_sprite_data(0, 10, spr_tiles);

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
        anim_timer++;

        if (pressed && !game_over) {
            if (ui_mode == 0) {
                if ((pressed & J_LEFT) && cur_x > 0) cur_x--;
                if ((pressed & J_RIGHT) && cur_x < MAP_W - 1) cur_x++;
                if ((pressed & J_UP) && cur_y > 0) cur_y--;
                if ((pressed & J_DOWN) && cur_y < MAP_H - 1) cur_y++;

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
                                    } else {
                                        units[target_u].hp -= atk;
                                        if (u->hp > 1) u->hp -= 1;
                                    }
                                    u->moves = 0;
                                } else if (target_u == -1) {
                                    u->x = cur_x;
                                    u->y = cur_y;
                                    u->moves = 0;
                                    if (world[cur_y][cur_x] == 6) game_over = 1;
                                }
                            }
                        }
                        selected_unit = -1;
                    }
                    draw_hud();
                } else if (pressed & J_B) {
                    if (selected_unit != -1 && units[selected_unit].type == 1) {
                        found_city(1, units[selected_unit].x, units[selected_unit].y);
                        units[selected_unit].active = 0;
                        selected_unit = -1;
                        draw_map();
                        draw_hud();
                    } else if (world[cur_y][cur_x] == 5) {
                        ui_mode = 2;
                        menu_idx = 0;
                        update_sprites();
                        draw_city_menu();
                    }
                } else if (pressed & J_START) {
                    end_turn();
                } else {
                    draw_hud();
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
                    draw_hud();
                } else {
                    draw_tech_menu();
                }
            }
            else if (ui_mode == 2) {
                if ((pressed & J_UP) && menu_idx > 0) menu_idx--;
                if ((pressed & J_DOWN) && menu_idx < 2) menu_idx++;
                if (pressed & J_A && unit_at(cur_x, cur_y) == -1) {
                    if (menu_idx == 0 && prod >= 6) {
                        prod -= 6; spawn_unit(1, 2, cur_x, cur_y);
                        ui_mode = 0;
                    } else if (menu_idx == 1 && tech_unlocked >= 1 && prod >= 8) {
                        prod -= 8; spawn_unit(1, 3, cur_x, cur_y);
                        ui_mode = 0;
                    } else if (menu_idx == 2 && prod >= 10) {
                        prod -= 10; spawn_unit(1, 1, cur_x, cur_y);
                        ui_mode = 0;
                    }
                }
                if (pressed & J_B || ui_mode == 0) {
                    ui_mode = 0;
                    draw_map();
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
