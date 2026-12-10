#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/object_flags.h"
#include "dungeon/monster/kraken.h"

/* Advance effect motion, update its data, and set expiry flags when its timer runs out. */
void update_linear_motion_effect(KrakenParticleBody *effect, ObjectPosition *motion, SpriteFrameState *update_data) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    advance_sprite_animation_and_textures(update_data);
    if ((s16)--effect->lifetime <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
