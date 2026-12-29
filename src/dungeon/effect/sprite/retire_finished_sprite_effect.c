#include "common.h"
#include "slus/imports.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion.h"

void retire_finished_sprite_effect(void *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
