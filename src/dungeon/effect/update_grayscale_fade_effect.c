#include "common.h"
#include "shared/object_flags.h"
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
    pulsing_orb_part_updated = ORB_PART_UPDATED;
    if (age < fade_ticks) {
        fade_scaled = age * 3;
    } else {
        frame_count = effect->ticks;
        frame_count -= age;
        fade_scaled = frame_count * 3;
    }
    intensity = (fade_scaled * 0x10) / fade_ticks;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    frame_count = effect->frame;
    effect->age++;
    switch (frame_count) {
    case ORB_CELL_TOP_LEFT:
    case ORB_CELL_TOP_INNER_LEFT:
    case ORB_CELL_TOP_INNER_RIGHT:
    case ORB_CELL_LOWER_LEFT:
    case ORB_CELL_LOWER_INNER_LEFT:
    case ORB_CELL_LOWER_INNER_RIGHT:
        effect->frame++;
        effect->parts[0].rect.u0 += 0x10;
        break;
    case ORB_CELL_TOP_RIGHT:
        effect->frame++;
        effect->parts[0].rect.u0 -= 0x30;
        effect->parts[0].rect.v0 += 0x20;
        break;
    case ORB_CELL_LOWER_RIGHT:
        effect->frame = ORB_CELL_TOP_LEFT;
        effect->parts[0].rect.u0 -= 0x30;
        effect->parts[0].rect.v0 -= 0x20;
        break;
    }
check_lifetime:
    if (effect->age < effect->ticks) {
        return;
    }
    NODE_MARK_REMOVE(effect);
}
