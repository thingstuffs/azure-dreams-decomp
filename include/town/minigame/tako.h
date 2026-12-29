#ifndef TOWN_MINIGAME_TAKO_H
#define TOWN_MINIGAME_TAKO_H

#include "common.h"
#include "shared/sprite_source.h"
#include "town/scene/collision.h"
#include "town/minigame/tako_child_body.h"

/* Each of the two schedules has ten rounds. Each target selects one of
 * the three throws after the round starts. */
typedef struct TakoThrowTiming {
    s32 velocity_x;
    s32 acceleration_x;
    u16 timer;
    u16 pad_0A;
} TakoThrowTiming;

typedef struct TakoRoundTiming {
    u16 delay;
    u16 pad_02;
    TakoThrowTiming throws[TAKO_THROWS_PER_ROUND];
} TakoRoundTiming;

extern TakoRoundTiming tako_target_timing_table[2][TAKO_ROUND_COUNT];

extern u8 tako_shot_count_label[];
extern u8 tako_shot_count_text_buffer[];
extern u8 tako_score_text_buffer[];
extern u8 tako_counter_text_template[];
extern const u8 tako_empty_interaction_script[];
extern CollisionBounds tako_target_collision_bounds[];
extern SpriteSourceEntry tako_minigame_sprites[];
extern u8 tako_target_alternate_sprite_frames[16];

#endif
