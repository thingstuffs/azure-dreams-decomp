#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/hikewne/apply_countdown_scaled_effect_intensity.h"

/* Scale the color by the remaining countdown, then decrement it and flag completion. */
void fade_countdown_color(HikewneCountdownBody *effect, ObjectPosition *unused, SpriteFrameState *color)
{
    s16 ticks_left;
    s32 intensity;

    intensity = (effect->ticks_left << 7) / effect->duration;
    color->color.c.b = (s8) intensity;
    color->color.c.g = (s8) intensity;
    color->color.c.r = (s8) intensity;
    advance_sprite_animation_and_textures(color);
    ticks_left = effect->ticks_left - 1;
    effect->ticks_left = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags =
            (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
