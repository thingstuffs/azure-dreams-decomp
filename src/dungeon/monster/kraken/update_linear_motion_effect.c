#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/object_flags.h"
#include "dungeon/monster/kraken.h"

/* Advance effect motion, update its data, and set expiry flags when its timer runs out. */
void update_linear_motion_effect(KrakenParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    advance_sprite_animation_and_textures(sprite);
    if (--effect->lifetime <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
