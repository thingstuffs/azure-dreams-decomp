#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "dungeon/actor.h"
#include "dungeon/effect/particle/update_random_particle_field.h"

/* Randomize color and mark the owner complete when the render flags request it. */
void randomize_color(struct FallingParticleImpactBody *action, ObjectPosition *unused, SpriteFrameState *render) {
    FallingParticleFieldSpellBody *owner = action->owner;
    owner->particle_flags |= 0x8000;
    advance_sprite_animation_and_textures(render);
    render->color.c.r = (rand() & 0x7F) + 0x20;
    render->color.c.g = (rand() & 0x7F) + 0x20;
    render->color.c.b = (rand() & 0x7F) + 0x20;
    if (render->flags & SPRITE_ANIM_DONE) {
        ObjectFlagBlock *status = &object_flag_block;
        NODE_HEADER(action)->flags |= NODE_REMOVE;
        status->flags |= OBJECT_REMOVE_PENDING;
    }
}
