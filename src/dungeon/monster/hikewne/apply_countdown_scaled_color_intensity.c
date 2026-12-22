#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/hikewne/apply_countdown_scaled_effect_intensity.h"

/* Apply countdown-scaled intensity, decrement the timer, and flag completion at zero. */
void apply_countdown_scaled_color_intensity(HikewneCountdownBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 ticks_left;
    s32 intensity;

    intensity = (effect->ticks_left << 7) / effect->duration;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    advance_sprite_animation_and_textures(sprite);
    effect->ticks_left--;
    if ((s16)effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
