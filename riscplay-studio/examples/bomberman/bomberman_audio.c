#include "bomberman_audio.h"

/* Frequências em Hz (0 = pausa/silêncio) */
#define R    0

#define F2   87
#define G2   98
#define A2   110
#define C3   131
#define D3   147
#define E3   165
#define G3   196
#define A3   220
#define B3   247

#define C4   262
#define D4   294
#define E4   330
#define F4   349
#define G4   392
#define A4   440
#define B4   494

#define C5   523
#define D5   587
#define E5   659
#define F5   698
#define G5   784
#define A5   880

#define ARRAY_LEN(arr) ((uint16_t)(sizeof(arr) / sizeof((arr)[0])))

typedef struct {
    uint16_t frequency_hz;
    uint16_t duration_ms;
    uint8_t volume;
} AudioCueTone;

static const AudioCueTone stage_start_cue[] = {
    {523, 80, 7},
    {784, 100, 8},
    {1047, 200, 9}
};

static const AudioCueTone player_death_cue[] = {
    {784, 75, 8},
    {587, 85, 8},
    {392, 95, 8},
    {262, 170, 9}
};

static const AudioCueTone game_over_cue[] = {
    {659, 100, 7},
    {523, 100, 7},
    {392, 110, 8},
    {262, 160, 9}
};

static const AudioCueTone victory_cue[] = {
    {523, 90, 8},
    {659, 90, 8},
    {784, 90, 8},
    {1047, 220, 9}
};

static const AudioCueTone enemy_death_cue[] = {
    {784, 45, 7},
    {1175, 90, 9}
};

static const AudioCueTone bomb_placement_cue[] = {
    {294, 45, 6},
    {220, 70, 7}
};

static const AudioCueTone *active_cue;
static uint8_t active_cue_count;
static uint8_t active_cue_index;
static uint16_t active_cue_remaining_ms;
static uint16_t explosion_sfx_remaining_ms;
static const AudioCueTone *pending_death_cue;
static uint8_t pending_death_cue_count;

static void audio_clearCue(void)
{
    active_cue = 0;
    active_cue_count = 0;
    active_cue_index = 0;
    active_cue_remaining_ms = 0;
}

static void audio_startCueStep(void)
{
    const AudioCueTone *tone;

    if (active_cue == 0 || active_cue_index >= active_cue_count)
    {
        audio_clearCue();
        return;
    }

    tone = &active_cue[active_cue_index];
    active_cue_remaining_ms = tone->duration_ms;
    riscplay_audio_sfx_tone(
        tone->frequency_hz,
        tone->duration_ms,
        tone->volume
    );
}

static void audio_playCue(const AudioCueTone *cue, uint8_t count)
{
    explosion_sfx_remaining_ms = 0;
    pending_death_cue = 0;
    pending_death_cue_count = 0;
    audio_clearCue();
    active_cue = cue;
    active_cue_count = count;
    audio_startCueStep();
}

/*
 * rp_note_t = {{RP_PULSE1 (melodia), RP_PULSE2 (harmonia), RP_TRIANGLE (baixo)}, noise, units}
 * units = duração em semicolcheias (16 units = 1 compasso 4/4)
 */
static const rp_note_t pattern_a_notes[] = {
    /* Compasso 1: C */
    {{E5, C4, C3}, 0, 2},
    {{G5, E4, R }, 0, 2},
    {{C5, G3, G2}, 1, 2},
    {{E5, C4, R }, 0, 2},
    {{G5, E4, C3}, 0, 2},
    {{E5, C4, R }, 0, 2},
    {{D5, B3, G2}, 1, 2},
    {{C5, G3, R }, 0, 2},

    /* Compasso 2: F -> G */
    {{F5, A3, F2}, 0, 2},
    {{A5, C4, R }, 0, 2},
    {{G5, B3, G2}, 1, 2},
    {{F5, A3, R }, 0, 2},
    {{E5, G3, C3}, 0, 2},
    {{D5, B3, R }, 0, 2},
    {{G5, D4, G2}, 1, 3},
    {{R,  R,  R }, 0, 1},

    /* Compasso 3: C -> Am */
    {{E5, C4, C3}, 0, 2},
    {{G5, E4, R }, 0, 2},
    {{A5, E4, A2}, 1, 2},
    {{G5, C4, R }, 0, 2},
    {{E5, C4, A2}, 0, 2},
    {{C5, A3, R }, 0, 2},
    {{D5, A3, D3}, 1, 2},
    {{E5, C4, R }, 0, 2},

    /* Compasso 4: Dm -> G -> C */
    {{F5, A3, D3}, 0, 2},
    {{D5, B3, G2}, 0, 2},
    {{E5, C4, C3}, 1, 2},
    {{C5, G3, R }, 0, 2},
    {{D5, B3, G2}, 0, 2},
    {{B4, G3, R }, 0, 2},
    {{C5, E3, C3}, 1, 3},
    {{R,  R,  R }, 0, 1}
};

static const rp_note_t pattern_b_notes[] = {
    /* Compasso 1: F -> C */
    {{A5, F4, F2}, 0, 2},
    {{G5, C4, R }, 0, 2},
    {{F5, A3, F2}, 1, 2},
    {{A5, C4, R }, 0, 2},
    {{G5, E4, C3}, 0, 2},
    {{E5, C4, R }, 0, 2},
    {{C5, G3, G2}, 1, 4},

    /* Compasso 2: Dm -> G7 (volta para o Padrão A) */
    {{F5, D4, D3}, 0, 2},
    {{E5, A3, R }, 0, 2},
    {{D5, F4, D3}, 1, 2},
    {{F5, A3, R }, 0, 2},
    {{G5, D4, G2}, 0, 2},
    {{F5, B3, R }, 0, 2},
    {{D5, B3, G2}, 1, 2},
    {{B4, G3, D3}, 0, 2}
};

static const rp_pattern_t bomberman_patterns[] = {
    {pattern_a_notes, ARRAY_LEN(pattern_a_notes)},
    {pattern_b_notes, ARRAY_LEN(pattern_b_notes)}
};

/* Ordem da música: A -> A -> B em loop */
static const uint8_t bomberman_order[] = {0, 0, 1};

static const rp_song_t bomberman_song = {
    bomberman_patterns,
    ARRAY_LEN(bomberman_patterns),
    bomberman_order,
    ARRAY_LEN(bomberman_order),
    148, /* BPM */
    1    /* loop = 1 */
};

void bomberman_audio_init(void) {
    audio_clearCue();
    explosion_sfx_remaining_ms = 0;
    pending_death_cue = 0;
    pending_death_cue_count = 0;
    riscplay_audio_init();
    riscplay_audio_all_off();

    riscplay_audio_set_volume(RP_PULSE1, 8);
    riscplay_audio_set_volume(RP_PULSE2, 5);
    riscplay_audio_set_volume(RP_TRIANGLE, 7);
    riscplay_audio_set_volume(RP_NOISE, 3);

    riscplay_audio_play_song(&bomberman_song);
}

void bomberman_audio_tick(void) {
    bomberman_audio_tick_ms(16u);
}

void bomberman_audio_tick_ms(uint32_t elapsed_ms) {
    while (elapsed_ms != 0)
    {
        uint32_t slice = elapsed_ms;

        if (explosion_sfx_remaining_ms != 0)
        {
            if (slice > explosion_sfx_remaining_ms)
                slice = explosion_sfx_remaining_ms;

            riscplay_audio_update_ms(slice);
            elapsed_ms -= slice;
            explosion_sfx_remaining_ms =
                (uint16_t)(explosion_sfx_remaining_ms - slice);

            if (explosion_sfx_remaining_ms == 0 &&
                pending_death_cue != 0)
            {
                const AudioCueTone *cue = pending_death_cue;
                uint8_t count = pending_death_cue_count;

                pending_death_cue = 0;
                pending_death_cue_count = 0;
                audio_playCue(cue, count);
            }

            continue;
        }

        if (active_cue == 0)
        {
            riscplay_audio_update_ms(elapsed_ms);
            return;
        }

        if (slice > active_cue_remaining_ms)
            slice = active_cue_remaining_ms;

        riscplay_audio_update_ms(slice);
        elapsed_ms -= slice;
        active_cue_remaining_ms =
            (uint16_t)(active_cue_remaining_ms - slice);

        if (active_cue_remaining_ms == 0)
        {
            active_cue_index++;
            audio_startCueStep();
        }
    }

    if (elapsed_ms != 0)
        riscplay_audio_update_ms(elapsed_ms);
}

void bomberman_audio_stage_start(void) {
    if (!riscplay_audio_is_playing())
        riscplay_audio_play_song(&bomberman_song);

    audio_playCue(stage_start_cue, ARRAY_LEN(stage_start_cue));
}

void bomberman_audio_game_over(void) {
    audio_clearCue();
    explosion_sfx_remaining_ms = 0;
    pending_death_cue = 0;
    pending_death_cue_count = 0;
    riscplay_audio_stop();
    audio_playCue(game_over_cue, ARRAY_LEN(game_over_cue));
}

void bomberman_audio_victory(void) {
    audio_clearCue();
    explosion_sfx_remaining_ms = 0;
    pending_death_cue = 0;
    pending_death_cue_count = 0;
    riscplay_audio_stop();
    audio_playCue(victory_cue, ARRAY_LEN(victory_cue));
}

void bomberman_audio_player_death(void) {
    if (explosion_sfx_remaining_ms != 0)
    {
        pending_death_cue = player_death_cue;
        pending_death_cue_count = ARRAY_LEN(player_death_cue);
        return;
    }

    audio_playCue(player_death_cue, ARRAY_LEN(player_death_cue));
}

void bomberman_audio_enemy_death(void) {
    if (explosion_sfx_remaining_ms != 0)
    {
        pending_death_cue = enemy_death_cue;
        pending_death_cue_count = ARRAY_LEN(enemy_death_cue);
        return;
    }

    audio_playCue(enemy_death_cue, ARRAY_LEN(enemy_death_cue));
}

void bomberman_audio_walk(void) {
    if (active_cue != 0 || riscplay_audio_sfx_active())
        return;

    riscplay_audio_sfx_tone(110, 35, 3);
}

void bomberman_audio_place_bomb(void) {
    audio_playCue(bomb_placement_cue, ARRAY_LEN(bomb_placement_cue));
}

void bomberman_audio_bomb_tick(void) {
    if (riscplay_audio_sfx_active())
        return;

    explosion_sfx_remaining_ms = 0;
    pending_death_cue = 0;
    pending_death_cue_count = 0;
    audio_clearCue();
    riscplay_audio_sfx_tone(660, 35, 5);
}

void bomberman_audio_explode(void) {
    pending_death_cue = 0;
    pending_death_cue_count = 0;
    audio_clearCue();
    explosion_sfx_remaining_ms = 260;
    riscplay_audio_sfx_noise(1, 260, 10);
}

void bomberman_audio_powerup(void) {
    explosion_sfx_remaining_ms = 0;
    pending_death_cue = 0;
    pending_death_cue_count = 0;
    audio_clearCue();
    riscplay_audio_sfx_tone(880, 120, 8);
}