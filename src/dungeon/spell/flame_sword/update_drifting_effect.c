#include "dungeon/effect/attached_sprite_burst.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "slus/imports.h"

/* The selector-52 burst installs this callback and links each child to its action. */
void update_drifting_effect(DriftingEffect *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    effect->parent->flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        ObjectFlagBlock *status = &object_flag_block;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        status->flags |= OBJECT_REMOVE_PENDING;
    }
}
