// GBA Sound Hardware (PSG Channels 1, 2, 4 + SOUNDBIAS for HLE emulators)
void init_audio(void) {
    REG_SOUNDCNT_X = 0x0080; // 1. Master sound ON FIRST (unlocks 0x60-0x81)
    REG_SOUNDBIAS  = 0x0200; // 2. Center DC bias (required when running without gba_bios.bin)
    REG_SOUNDCNT_L = 0xFF77; // 3. Enable all PSG channels L&R at max volume (7/7)
    REG_SOUNDCNT_H = 0x0002; // 4. PSG 100% volume ratio

    // Immediate startup chime on Channel 1 (A4)
    REG_SOUND1CNT_L = 0x0000;
    REG_SOUND1CNT_H = 0xF380; // Vol 15, decay 3, 50% duty
    REG_SOUND1CNT_X = 0x8000 | (N_A4 & 0x07FF);
}

void play_sfx(uint8_t id) {
    if (!music_on) return;
    sfx_hold = 10;
    if (id == 1) {
        // Cursor blip (CH2)
        REG_SOUND2CNT_L = 0xD280;
        REG_SOUND2CNT_H = 0x8700;
    } else if (id == 2) {
        // Select chime (CH2)
        REG_SOUND2CNT_L = 0xF380;
        REG_SOUND2CNT_H = 0x8660;
    } else if (id == 3) {
        // Combat noise (CH4)
        REG_SOUND4CNT_L = 0xF300;
        REG_SOUND4CNT_H = 0x8055;
    } else if (id == 4) {
        // Fanfare (CH2)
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

    // Channel 1: Lead Melody (50% square duty, vol 14)
    uint16_t m_freq = melody_notes[music_step];
    if (m_freq != N_REST) {
        REG_SOUND1CNT_L = 0x0000;
        REG_SOUND1CNT_H = 0xE380;
        REG_SOUND1CNT_X = 0x8000 | (m_freq & 0x07FF);
    }

    // Channel 2: Bassline (25% square duty, vol 11)
    if (sfx_hold == 0) {
        uint16_t b_freq = bass_notes[music_step];
        if (b_freq != N_REST) {
            REG_SOUND2CNT_L = 0xB340;
            REG_SOUND2CNT_H = 0x8000 | (b_freq & 0x07FF);
        }
    }
    music_step = (music_step + 1) & 31;
}
