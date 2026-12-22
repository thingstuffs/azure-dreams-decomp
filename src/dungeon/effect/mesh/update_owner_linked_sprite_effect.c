#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh.h"
#include "slus.h"

/*
 * Increments the linked object's counter and advances sprite animation; flags removal when the
 * sprite reports 0x6000.
 */
void update_owner_linked_sprite_effect(OwnerLinkedSpriteEffectBody *object_slot, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    PlacedEffectSpellBody *spell;

    spell = object_slot->owner;
    spell->line_activity += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(object_slot);
    }
}
