#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "engine/effect.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/effect/cd_cue_effect_triggers.h"

enum {
    STAGED_WAIT_ENTRY = 0,
    STAGED_ARC_IN = 1,
    STAGED_WAIT_EXIT = 2,
    STAGED_MOVE_OUT = 3
};

/* Signal entry or departure if the node still runs update_staged_motion_effect. */
void trigger_staged_motion_effect(ObjectNodeHeader *object) {
    if (object->update_callback == update_staged_motion_effect) {
        CdCueEffectBody *effect = NODE_BODY(object);

        effect->trigger = CUE_SIGNAL_SET;
    }
}

/* Moves a credits cue sprite in an arc and later off the screen, each on a signal, then tells the owner it is done. */
void update_staged_motion_effect(CdCueEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 *status_word;

    effect->timer++;
    advance_sprite_animation_and_textures(sprite);
    switch (effect->state) {
    case STAGED_ARC_IN:
        position->x.v = 0x01C00000 - (((rsin(effect->timer << 4) >> 4) * 3) << 14);
        position->y.v = ((rcos(effect->timer << 4) >> 4) << 13) + 0x900000;
        if (effect->timer < 64) {
            return;
        }
        position->x.v = WORLD_UNITS(256);
        position->y.v = WORLD_UNITS(144);
        position->z.v = WORLD_UNITS(112);
        effect->timer = 0;
        effect->state++;
        return;

    case STAGED_WAIT_ENTRY:
    case STAGED_WAIT_EXIT:
        if (effect->trigger == CUE_SIGNAL_CLEAR) {
            return;
        }
        effect->trigger = CUE_SIGNAL_CLEAR;
        effect->timer = 0;
        effect->state++;
        return;

    case STAGED_MOVE_OUT:
        position->x.v += WORLD_UNITS(-12);
        position->y.v += WORLD_UNITS(2);
        if (effect->timer < 64) {
            return;
        }
        break;

    default:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        break;
    }
    effect->owner->staged_motion_node = NULL;
    effect->owner->finished++;
    status_word = &NODE_HEADER(effect)->flags;
    *status_word |= NODE_REMOVE;
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
