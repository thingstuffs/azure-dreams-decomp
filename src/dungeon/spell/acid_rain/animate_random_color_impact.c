#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "dungeon/actor.h"
#include "dungeon/spell/acid_rain/rainfall_and_rust.h"

/* Animates a falling particle's impact in a new random color each update, keeps the spell marked alive and removes it
 * when done. */
void animate_random_color_impact(struct FallingParticleImpactBody *action, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    FallingParticleFieldSpellBody *owner = action->owner;
    owner->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    sprite->color.c.r = (rand() & 0x7F) + 0x20;
    sprite->color.c.g = (rand() & 0x7F) + 0x20;
    sprite->color.c.b = (rand() & 0x7F) + 0x20;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        ObjectFlagBlock *status = &object_flag_block;
        NODE_HEADER(action)->flags |= NODE_REMOVE;
        status->flags |= OBJECT_REMOVE_PENDING;
    }
}
