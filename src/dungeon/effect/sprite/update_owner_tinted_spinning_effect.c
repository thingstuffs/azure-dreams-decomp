#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"






/* Advance effect counters, motion, and rotation, and flag expiry when its timer exceeds the limit. */
void update_owner_tinted_spinning_effect(OwnerTintedEffectBody *effect, ObjectPosition *motion, SpriteFrameState *rotation)
{
    FacingTravelSpell *counter_state;

    counter_state = effect->owner;
    counter_state->active_child_count++;
    effect->elapsed_ticks = (s16)((u16)effect->elapsed_ticks + 1);
    rotation->angle_z += 0x300;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;

    if (effect->elapsed_ticks > effect->lifetime) {
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
