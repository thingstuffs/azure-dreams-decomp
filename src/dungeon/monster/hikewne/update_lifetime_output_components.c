#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/hikewne/apply_countdown_scaled_effect_intensity.h"

/* Updates three output components from the remaining lifetime and flags expiry. */
void update_lifetime_output_components(HikewneCountdownBody *effect, ObjectPosition *unused, SpriteFrameState *output) {
    s16 ticks_left;
    s32 fade_level;

    fade_level = (effect->ticks_left << 7) / effect->duration;
    output->color.c.b = (s8) fade_level;
    output->color.c.g = (s8) fade_level;
    output->color.c.r = (s8) fade_level;
    advance_sprite_animation_and_textures(output);
    ticks_left = effect->ticks_left - 1;
    effect->ticks_left = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
