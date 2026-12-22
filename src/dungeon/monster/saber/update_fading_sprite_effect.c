#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/saber.h"


/* Updates effect motion and color fading, flagging completion near its target or at zero brightness. */
void update_fading_sprite_effect(FadingApproachEffectBody *effect, ObjectPosition *position) {
    s16 next_scale;

    position->x.v += effect->pos[0];
    position->y.v += effect->pos[1];
    position->z.v += effect->pos[2];
    effect->pos[0] += effect->vel[0];
    effect->pos[1] += effect->vel[1];
    effect->pos[2] += effect->vel[2];

    if (__builtin_abs(effect->x - position->x.w.i) < 0x10) {
        NODE_MARK_REMOVE(effect);
    }

    effect->out.c.r = effect->color[0] * effect->scale / 256;
    effect->out.c.g = effect->color[1] * effect->scale / 256;
    effect->out.c.b = effect->color[2] * effect->scale / 256;
    next_scale = (u16)effect->scale - 8;
    effect->scale = next_scale;
    effect->saved_out = effect->out.word;
    if (next_scale <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
