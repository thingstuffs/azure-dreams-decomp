#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "engine/effect.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "slus/data.h"

/* Advances staged object motion and marks completion. */
void update_staged_motion_effect(CdCueEffectBody *obj, ObjectPosition *position, SpriteFrameState *sprite)
{
    u16 *status_word;

    obj->timer++;
    advance_sprite_animation_and_textures(sprite);
    switch (obj->state) {
    case 1:
        position->x.v = 0x01C00000 - (((rsin(obj->timer << 4) >> 4) * 3) << 14);
        position->y.v = ((rcos(obj->timer << 4) >> 4) << 13) + 0x900000;
        if (obj->timer < 0x40) {
            return;
        }
        position->x.v = WORLD_UNITS(0x100);
        position->y.v = WORLD_UNITS(144);
        position->z.v = WORLD_UNITS(112);
        obj->timer = 0; obj->state++;
        return;

    case 0:
    case 2:
        if (obj->completion == 0) {
            return;
        }
        obj->completion = 0;
        obj->timer = 0; obj->state++;
        return;

    case 3:
        position->x.v += WORLD_UNITS(-12);
        position->y.v += WORLD_UNITS(2);
        if (obj->timer < 0x40) {
            return;
        }
        break;

    default:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        break;
    }
    obj->owner->child0 = 0;
    obj->owner->finished++;
    status_word = &NODE_HEADER(obj)->flags;
    *status_word |= NODE_REMOVE;
    D_800814A0_abs |= OBJECT_REMOVE_PENDING;
}
