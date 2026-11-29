#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "dungeon/effect.h"
#include "dungeon/effect/rectangle_effect_updated_data.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"




/* Updates an effect's grayscale intensity and animation frame, marking it finished at the end of its lifetime. */
void update_grayscale_fade_effect(OrbChildEffect *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 age;
    s32 fade_ticks;
    s32 frame_count;
    s32 fade_scaled;
    s32 intensity;

    age = effect->age;
    fade_ticks = effect->interval;
    rectangle_effect_updated = 1;
    if (age < fade_ticks) {
        fade_scaled = age * 3;
    } else {
        frame_count = effect->ticks;
        frame_count -= age;
        fade_scaled = frame_count * 3;
    }
    intensity = (fade_scaled * 0x10) / fade_ticks;
    sprite->color.c.b = (s8) intensity;
    sprite->color.c.g = (s8) intensity;
    sprite->color.c.r = (s8) intensity;
    frame_count = effect->frame;
    effect->age = (s16) ((u16) effect->age + 1);
    switch (frame_count) {
    case 0:
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
        effect->frame = (s16) ((u16) effect->frame + 1);
        effect->parts[0].u0 = (u8) (effect->parts[0].u0 + 0x10);
        break;
    case 3:
        effect->frame = (s16) ((u16) effect->frame + 1);
        effect->parts[0].u0 = (u8) (effect->parts[0].u0 - 0x30);
        effect->parts[0].v0 = (u8) (effect->parts[0].v0 + 0x20);
        break;
    case 7:
        effect->frame = 0;
        effect->parts[0].u0 = (u8) (effect->parts[0].u0 - 0x30);
        effect->parts[0].v0 = (u8) (effect->parts[0].v0 - 0x20);
        break;
    }
check_lifetime:
    if (effect->age < effect->ticks) {
        return;
    }
    NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | 0x8000);
    object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    return;
}
