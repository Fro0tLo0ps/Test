#include <gb/gb.h>
#include <stdint.h>

const uint8_t smiley[] = {
    0x3C,0x3C,0x42,0x42,0xA5,0x81,0xA5,0x81,
    0x81,0x81,0xA5,0x99,0x42,0x7E,0x3C,0x3C
};

void main(void) {
    uint8_t x = 80, y = 72;

    set_sprite_data(0, 1, smiley);
    set_sprite_tile(0, 0);
    move_sprite(0, x, y);
    SHOW_SPRITES;

    while(1) {
        uint8_t keys = joypad();
        if (keys & J_LEFT)  x--;
        if (keys & J_RIGHT) x++;
        if (keys & J_UP)    y--;
        if (keys & J_DOWN)  y++;

        move_sprite(0, x, y);
        vsync();
    }
}
