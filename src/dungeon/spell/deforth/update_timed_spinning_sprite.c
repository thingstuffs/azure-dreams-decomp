#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"

/* Advance effect counters, motion, and rotation, and flag expiry when its timer exceeds the limit. */
void update_timed_spinning_sprite(OwnerTintedEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    FacingTravelSpell *counter_state;

    counter_state = effect->owner;
    counter_state->child_updates++;
    effect->elapsed_ticks++;
    sprite->angle_z += 0x300;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    if (effect->elapsed_ticks > effect->lifetime) {
        NODE_MARK_REMOVE(effect);
    }
}
