#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "slus.h"

/* Counts itself in its spell's line activity, animates the sprite and removes it when the animation loops or ends. */
void update_owner_linked_sprite_effect(OwnerLinkedSpriteEffectBody *body, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    PlacedEffectSpellBody *spell;

    spell = body->owner;
    spell->child_updates += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}
