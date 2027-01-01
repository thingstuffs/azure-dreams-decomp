#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/saber.h"

/* Updates the sprite's motion and color fade, and removes it when it is less than 16 X units from its target or the
 * fade is over. */
void update_fading_sprite_effect(FadingApproachEffectBody *effect, ObjectPosition *position) {
    s16 next_fade_level;

    position->x.v += effect->velocity[0];
    position->y.v += effect->velocity[1];
    position->z.v += effect->velocity[2];
    effect->velocity[0] += effect->acceleration[0];
    effect->velocity[1] += effect->acceleration[1];
    effect->velocity[2] += effect->acceleration[2];

    if (__builtin_abs(effect->x - position->x.w.i) < 0x10) {
        NODE_MARK_REMOVE(effect);
    }

    effect->out.c.r = effect->color[0] * effect->fade_level / 256;
    effect->out.c.g = effect->color[1] * effect->fade_level / 256;
    effect->out.c.b = effect->color[2] * effect->fade_level / 256;
    next_fade_level = effect->fade_level - 8;
    effect->fade_level = next_fade_level;
    effect->saved_out = effect->out.word;
    if (next_fade_level <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
