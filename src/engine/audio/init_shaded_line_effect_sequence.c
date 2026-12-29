#include "engine/effect/cd_sequence.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/audio.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "slus/data.h"

/* Initializes the entity state and sub-object, creates up to 16 slots, and initializes the global table. */
void init_shaded_line_effect_sequence(ObjectNodeHeader *node, Controller *owner)
{
    CdCueSequenceBody *body;
    s32 slot_index;

    ObjectNodeHeader *slot;

    slot_index = 0;
    body = NODE_BODY(node);
    node->update_callback = play_timed_animation_sequence;
    body->owner = owner;
    body->state = 0;
    body->timer = 0;
    body->slot_index = 0;
    body->trigger = 0;
    body->frame = sixteen_sprite_sequence_source;

    do {
        slot = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &node->next);
        if (slot != 0) {
            init_shaded_line_effect(slot, slot_index);
            body->children[slot_index] = slot;
        }
        slot_index++;
    } while (slot_index < 0x10);

    init_shaded_line_sprite_templates();
}
