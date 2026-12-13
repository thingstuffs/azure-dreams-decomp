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
void update_owner_linked_sprite_effect(OwnerLinkedSpriteEffectBody *object_slot, ObjectPosition *unused, SpriteFrameState *state) {
    PlacedEffectSpellBody *spell;

    spell = object_slot->owner;
    spell->line_activity += 1;
    advance_sprite_animation_and_textures(state);
    if (state->flags & 0x6000) {
        NODE_HEADER(object_slot)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
